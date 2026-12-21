# Static analysis notes

Source package: PhoneHub 1.1.4 supplied by the tester (not distributed here). The original and pkgmirror dylibs carry identical code layouts and UUIDs for both slices, although full file hashes differ.

| Slice | Mach-O UUID | Known automatic route request call PCs (image-relative) |
|---|---|---|
| arm64 | e5ab24e6-9f1b-30b9-bc7e-937f6b787123 | 0xf4958 (performSelector:withObject:), 0x10e65c (pickRoute:) |
| arm64e | 4bf44a47-a5fc-367c-8682-d8bbb6a98158 | 0x4fe5c (performSelector:withObject:), 0x59664 (pickRoute:) |

Both paths compare the selected route with the target before requesting a change. No full control-flow reconstruction or on-device attribution has been performed. The call-site interpretation should be validated against actual device traces. The SpringBoard telephony handler also has a separate receiver route command around arm64e 0x1e578; this is not intercepted because the surrounding branch checks a different call-state condition and is not established as a pre-connection auto-route path.

The companion intentionally does not patch arbitrary offsets, the proximity state machine, system route restoration, or license logic. It checks the image UUID and explicitly identified sites at runtime. It only suppresses when the public CallKit observer reports exactly one active outgoing unconnected call. This also means early/unknown/ambiguous state is fail-open. No claim that this covers all original route mechanisms is made.
