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
    bool had = false;
    uint64_t until = PHNextPostCallDeadline(&had, 0, NULL, 0, 1000);
    assert(!until && !had);
    until = PHNextPostCallDeadline(&had, until, &connected, 1, 2000);
    assert(!until && had);
    until = PHNextPostCallDeadline(&had, until, &ended, 1, 3000);
    assert(until == 8000 && !had);
    assert(PHPostCallGuard(until, 7999) && !PHPostCallGuard(until, 8000));
    assert(PHNextPostCallDeadline(&had, until, NULL, 0, 4000) == until);
    assert(PHNextPostCallDeadline(&had, until, &incoming, 1, 5000) == 0 && had);
    assert(PHNextPostCallDeadline(&had, 0, mixed, 2, 6000) == 0 && had);
    assert(PHIsProximityEnableSite(PHUUIDArm64e, 0x572d8, false));
    assert(PHIsProximityEnableSite(PHUUIDArm64e, 0x57344, true));
    assert(PHIsProximityEnableSite(PHUUIDArm64, 0x10ea6c, false));
    assert(PHIsProximityEnableSite(PHUUIDArm64, 0x10ead8, true));
    assert(!PHIsProximityEnableSite(PHUUIDArm64e, 0xcfbc, true));
    assert(!PHIsProximityEnableSite(PHUUIDArm64e, 0x572d8, true));
    assert(!PHIsProximityEnableSite(unknown, 0x57344, true));
    puts("PhoneHub patch policy: all tests passed");
    return 0;
}
