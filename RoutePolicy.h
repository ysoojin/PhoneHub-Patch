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
#endif
