# PhoneHub-Patch

Unofficial, independently written companion tweak for **PhoneHub 1.1.4**, targeting iOS 17.0 / RootHide Dopamine. It does not contain or modify PhoneHub's proprietary binary, bypass its license, or replace its settings.

## Goal

Suppress only identified PhoneHub automatic receiver/speaker route requests while a single outgoing call is waiting for an answer. Allow the original behavior after connection, incoming calls, and ordinary manual speaker toggles. For ambiguous/multiple-call situations or unsupported PhoneHub builds, pass through unchanged.

Version 0.1.0 was reported working for the outgoing-call issue on iOS 17.0 / RootHide Dopamine. Version 0.1.1 removes the Experimental label; the route guard is unchanged. Version 0.1.2 adds a narrowly scoped five-second post-call guard; whether it resolves the Home Screen freeze remains unverified. Broader device validation is incomplete. Do not rely on it for important or emergency calls. If it causes any trouble, disable or remove the companion and disable Smart Loudspeaker. The original PhoneHub remains intact.

## Build

### GitHub Actions

Open the repository's [Actions tab](https://github.com/ysoojin/PhoneHub-Patch/actions), select **RootHide package build**, and choose **Run workflow** if no push run has started. Once the policy and macOS build jobs both succeed, download the `PhoneHubPatch-roothide` artifact from that run. A successful build does not validate on-device behavior. For Safari, use the standalone .deb asset under [Releases](https://github.com/ysoojin/PhoneHub-Patch/releases) rather than the ZIP-wrapped Actions artifact.

### Local build

Install [RootHide Theos](https://github.com/RootHide/Developer) with a compatible iOS SDK and ARM64e-capable toolchain. From a clean checkout:

```sh
make clean package THEOS_PACKAGE_SCHEME=roothide FINALPACKAGE=1
```

Build output (if successful): `packages/`. Install only on a non-critical test device with the original PhoneHub 1.1.4 installed. Remove the separately named companion package to revert. Standard CallKit provides observed call state; the private route method is guarded by runtime signature checks.

## Design and limitations

- Call state is observed asynchronously with `CXCallObserver`; no synchronous call-state queries are performed inside the route hook.
- Match the supplied PhoneHub binary's Mach-O UUID and known call-site offsets on the stack before suppressing an automatic route request. Unknown builds pass through.
- The hook does not request a new route, initiate proximity monitoring, replay blocked requests, or touch other PhoneHub features.
- CallKit state delivery, unwind behavior, private methods and hook ordering must be validated on the target device. Very early requests may precede the observer update. If attribution cannot be confirmed, requests are not suppressed. The original tweak may also update internal state when a request is suppressed.
- After a live-to-ended transition, v0.1.2 limits known automatic route requests and two specifically identified periodic proximity re-enable call sites for five seconds. Sensor disable/cleanup and unrelated callers pass through; any new call clears the guard. This is a targeted mitigation, not a proven diagnosis or fix.

## Validation

Host policy tests: `make -f HostTests.mk test`.

Hardware checklist: `TESTING.md`. Host policy tests and the [first ARM64/ARM64e RootHide DEB build](https://github.com/ysoojin/PhoneHub-Patch/actions/runs/50739182692) passed. Download the ZIP artifact from that run. The tester reported that the outgoing-call fix worked; post-call freezing remains.

## 한국어

상대방이 받기 전 발신 대기 중에만 PhoneHub의 확인된 자동 오디오 전환 요청을 제한하는 보조 트윅입니다. 통화 연결 후, 수신, 일반 수동 전환은 기존 동작을 유지하는 것이 목표입니다. 원본 PhoneHub 설치 파일은 수정하지 않습니다. v0.1.2는 통화 종료 뒤 5초 동안 확인된 자동 오디오 전환 및 주기적 근접 센서 재활성화 호출만 제한합니다. 실제 프리징 해결 여부는 기기 테스트가 필요합니다.
