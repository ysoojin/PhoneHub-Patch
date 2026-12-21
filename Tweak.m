#import <Foundation/Foundation.h>
#import <CallKit/CallKit.h>
#import <objc/runtime.h>
#import <substrate.h>
#import <dlfcn.h>
#import <execinfo.h>
#import <mach-o/loader.h>
#import <stdatomic.h>
#import <stdlib.h>
#import <dispatch/dispatch.h>
#if __has_feature(ptrauth_calls)
#import <ptrauth.h>
#endif
#import "RoutePolicy.h"

static atomic_bool gGuard = ATOMIC_VAR_INIT(false);
static CXCallObserver *gObserver;
static dispatch_queue_t gObserverQueue;

@interface PHObserverDelegate : NSObject <CXCallObserverDelegate>
@end
static PHObserverDelegate *gDelegate;

static void PHUpdateCallState(CXCallObserver *observer) {
    NSArray<CXCall *> *calls = observer.calls;
    // A conservative upper bound avoids allocations and leaves ambiguous states alone.
    PHCallState states[16];
    if (calls.count > 16) {
        atomic_store_explicit(&gGuard, false, memory_order_release);
        return;
    }
    size_t n = 0;
    for (CXCall *call in calls) {
        if (n >= 16) {
            atomic_store_explicit(&gGuard, false, memory_order_release);
            return;
        }
        states[n++] = (PHCallState){ call.isOutgoing, call.hasConnected, call.hasEnded };
    }
    atomic_store_explicit(&gGuard, PHShouldGuard(states, n), memory_order_release);
}

@implementation PHObserverDelegate
- (void)callObserver:(CXCallObserver *)observer callChanged:(CXCall *)call {
    (void)call;
    PHUpdateCallState(observer);
}
@end

static bool PHReadUUID(const struct mach_header_64 *header, uint8_t uuid[16]) {
    if (!header || header->magic != MH_MAGIC_64 || header->sizeofcmds > 1024 * 1024)
        return false;
    const uint8_t *cursor = (const uint8_t *)(header + 1);
    size_t remain = header->sizeofcmds;
    for (uint32_t i = 0; i < header->ncmds; ++i) {
        if (remain < sizeof(struct load_command)) return false;
        const struct load_command *cmd = (const struct load_command *)cursor;
        if (cmd->cmdsize < sizeof(*cmd) || cmd->cmdsize > remain) return false;
        if (cmd->cmd == LC_UUID && cmd->cmdsize >= sizeof(struct uuid_command)) {
            memcpy(uuid, ((const struct uuid_command *)cmd)->uuid, 16);
            return true;
        }
        cursor += cmd->cmdsize;
        remain -= cmd->cmdsize;
    }
    return false;
}

static bool PHFromKnownPhoneHubSite(void) {
    void *frames[32];
    int n = backtrace(frames, 32);
    for (int i = 0; i < n; ++i) {
        void *pc = frames[i];
#if __has_feature(ptrauth_calls)
        pc = ptrauth_strip(pc, ptrauth_key_return_address);
#endif
        Dl_info image = {0};
        if (!dladdr(pc, &image) || !image.dli_fname || !image.dli_fbase) continue;
        const char *name = strrchr(image.dli_fname, '/');
        name = name ? name + 1 : image.dli_fname;
        if (strcmp(name, "PhoneHub.dylib") != 0) continue;
        uint8_t uuid[16];
        if (!PHReadUUID((const struct mach_header_64 *)image.dli_fbase, uuid)) continue;
        uintptr_t address = (uintptr_t)pc;
        uintptr_t base = (uintptr_t)image.dli_fbase;
        if (address >= base && PHIsAutoRouteSite(uuid, address - base)) return true;
    }
    return false;
}

static void (*PHOriginalPickRoute)(id, SEL, id);

static void PHHookPickRoute(id self, SEL cmd, id route) {
    if (atomic_load_explicit(&gGuard, memory_order_acquire) &&
        PHFromKnownPhoneHubSite() &&
        atomic_load_explicit(&gGuard, memory_order_acquire)) {
        // No replay: preserve PhoneHub's own connected-call reevaluation.
        return;
    }
    PHOriginalPickRoute(self, cmd, route);
}

// Invoked on main queue; finite retries without loading private frameworks ourselves.
static void PHInstall(unsigned retries) {
    Class cls = objc_getClass("TURouteController");
    SEL selector = sel_registerName("pickRoute:");
    Method method = cls ? class_getInstanceMethod(cls, selector) : NULL;
    if (!method) {
        if (retries) dispatch_after(dispatch_time(DISPATCH_TIME_NOW, NSEC_PER_SEC),
            dispatch_get_main_queue(), ^{ PHInstall(retries - 1); });
        return;
    }
    char *ret = method_copyReturnType(method);
    char *arg = method_copyArgumentType(method, 2);
    bool compatible = method_getNumberOfArguments(method) == 3 &&
        ret && strcmp(ret, "v") == 0 && arg && arg[0] == '@';
    free(ret);
    free(arg);
    if (!compatible) return;
    MSHookMessageEx(cls, selector, (IMP)PHHookPickRoute, (IMP *)&PHOriginalPickRoute);
}

__attribute__((constructor)) static void PHStart(void) {
    @autoreleasepool {
        gObserverQueue = dispatch_queue_create("com.ysoojin.phonehubpatch.callstate", DISPATCH_QUEUE_SERIAL);
        dispatch_async(gObserverQueue, ^{
            @autoreleasepool {
                gDelegate = [PHObserverDelegate new];
                gObserver = [CXCallObserver new];
                [gObserver setDelegate:gDelegate queue:gObserverQueue];
                PHUpdateCallState(gObserver);
            }
        });
        dispatch_async(dispatch_get_main_queue(), ^{ PHInstall(20); });
    }
}
