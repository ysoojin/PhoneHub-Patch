# Hardware validation

The original tester reports that the outgoing-call fix works on iOS 17.0 / RootHide Dopamine, but post-call freezing remains. The other checklist scenarios have not been independently verified.

Use a non-critical device with a normal test call to a consenting recipient. Never use emergency calls for testing. Keep a backup and the ability to disable the companion in the jailbreak tweak manager. Stop immediately if basic manual calls fail.

| Scenario | Expected result |
|---|---|
| Smart Loudspeaker off, manual speaker during dialing | Original behavior |
| Smart Loudspeaker on, outgoing dialing, proximity toggled | No identified PhoneHub automatic route request; manual speaker remains available |
| Outgoing call answered, phone away from ear | Existing Smart Loudspeaker reapplies speaker if appropriate |
| Outgoing call answered, phone at ear | Existing earpiece behavior |
| Repeated proximity changes after answer | Original behavior; audio remains audible |
| Incoming answered call | Original behavior |
| Cancel during dialing, next call | No stale guard; normal call |
| Bluetooth, FaceTime, multiple calls | Verify no regression; unsupported or ambiguous cases should pass through |
| End call and return home | Measure freeze separately; not fixed by this patch |

Run each outgoing scenario repeatedly. If the route guard misses early requests, changes manual controls, or fails after connection, remove the companion. CallKit delivery may lag; no recursive routes or forced recovery are attempted.

## Rollback

Remove `com.ysoojin.phonehubpatch` in the package manager, then respring/restart affected user-space processes using the jailbreak's supported method. The original PhoneHub package has not been modified. Leave Smart Loudspeaker disabled if audio loss persists.
