#include <assert.h>
#include <stdio.h>
#include "../RoutePolicy.h"

int main(void) {
    PHCallState pending = {true, false, false};
    PHCallState incoming = {false, false, false};
    PHCallState connected = {true, true, false};
    PHCallState ended = {true, true, true};
    PHCallState mixed[] = {pending, connected};
    PHCallState endedPlusPending[] = {ended, pending};
    assert(!PHShouldGuard(NULL, 0));
    assert(!PHShouldGuard(&pending, 0));
    assert(PHShouldGuard(&pending, 1));
    assert(!PHShouldGuard(&incoming, 1));
    assert(!PHShouldGuard(&connected, 1));
    assert(!PHShouldGuard(&ended, 1));
    assert(!PHShouldGuard(mixed, 2));
    assert(PHShouldGuard(endedPlusPending, 2));
    assert(PHIsAutoRouteSite(PHUUIDArm64e, 0x4fe60));
    assert(PHIsAutoRouteSite(PHUUIDArm64e, 0x59664));
    assert(!PHIsAutoRouteSite(PHUUIDArm64e, 0x5966c));
    assert(PHIsAutoRouteSite(PHUUIDArm64, 0xf495c));
    assert(PHIsAutoRouteSite(PHUUIDArm64, 0x10e660));
    assert(!PHIsAutoRouteSite(PHUUIDArm64, 0x4fe60));
    uint8_t unknown[16] = {0};
    assert(!PHIsAutoRouteSite(unknown, 0x59668));
    assert(!PHIsAutoRouteSite(NULL, 0x59668));
    puts("PhoneHub patch policy: all tests passed");
    return 0;
}
