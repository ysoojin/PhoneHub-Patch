#ifndef PHONEHUB_ROUTE_POLICY_H
#define PHONEHUB_ROUTE_POLICY_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef struct {
    bool outgoing;
    bool connected;
    bool ended;
} PHCallState;

// Never suppress an incoming, established, ended-only, or ambiguous multi-call situation.
static inline bool PHShouldGuard(const PHCallState *calls, size_t count) {
    if (!calls) return false;
    size_t active = 0;
    bool pending = false;
    for (size_t i = 0; i < count; ++i) {
        if (calls[i].ended) continue;
        ++active;
        pending = calls[i].outgoing && !calls[i].connected;
    }
    return active == 1 && pending;
}

// Called only on the serial observer queue. Repeated ended events never extend it.
static inline uint64_t PHNextPostCallDeadline(bool *hadActive, uint64_t prior,
    const PHCallState *calls, size_t count, uint64_t now) {
    bool active = false;
    for (size_t i = 0; i < count; ++i) if (!calls[i].ended) active = true;
    if (active) { *hadActive = true; return 0; }
    if (*hadActive) { *hadActive = false; return now + 5000; }
    return prior;
}
static inline bool PHPostCallGuard(uint64_t deadline, uint64_t now) {
    return deadline != 0 && now < deadline;
}

static const uint8_t PHUUIDArm64[16] = {
    0xe5, 0xab, 0x24, 0xe6, 0x9f, 0x1b, 0x30, 0xb9,
    0xbc, 0x7e, 0x93, 0x7f, 0x6b, 0x78, 0x71, 0x23
};
static const uint8_t PHUUIDArm64e[16] = {
    0x4b, 0xf4, 0x4a, 0x47, 0xa5, 0xfc, 0x36, 0x7c,
    0x86, 0x82, 0xd8, 0xbb, 0xb6, 0xa9, 0x81, 0x58
};

// Accept exact return PCs, or the immediately preceding instruction for unwinders
// that report call PCs rather than return PCs. No wildcard ranges.
static inline bool PHIsAutoRouteSite(const uint8_t uuid[16], uintptr_t offset) {
    if (!uuid) return false;
    if (memcmp(uuid, PHUUIDArm64e, 16) == 0) {
        return offset == 0x4fe60 || offset == 0x4fe5c ||
               offset == 0x59668 || offset == 0x59664;
    }
    if (memcmp(uuid, PHUUIDArm64, 16) == 0) {
        return offset == 0xf495c || offset == 0xf4958 ||
               offset == 0x10e660 || offset == 0x10e65c;
    }
    return false;
}
 // Only the periodic re-enable calls; never suppress disable/cleanup.
static inline bool PHIsProximityEnableSite(const uint8_t uuid[16], uintptr_t offset, bool device) {
    if (!uuid) return false;
    if (memcmp(uuid, PHUUIDArm64e, 16) == 0)
        return device ? (offset == 0x57340 || offset == 0x57344)
                      : (offset == 0x572d4 || offset == 0x572d8);
    if (memcmp(uuid, PHUUIDArm64, 16) == 0)
        return device ? (offset == 0x10ead4 || offset == 0x10ead8)
                      : (offset == 0x10ea68 || offset == 0x10ea6c);
    return false;
}
#endif
