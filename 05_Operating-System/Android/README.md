# Android security (and Android Automotive OS)

Android runs phones, tablets and, as **Android Automotive OS (AAOS)**, the infotainment head unit of many cars. Its security model is a stack of independent layers. An attacker has to beat several of them, not one.

![Android security architecture](Android_Security_Architecture.png)

## The layers

| Layer | Mechanism | What it stops |
|---|---|---|
| **App sandbox** | Each app gets its own Linux UID, process and private data directory | One app reading another's data |
| **Permissions** | Install-time (normal), runtime (dangerous, user-granted), signature and privileged permissions | Silent access to camera, location, contacts, car data |
| **SELinux (enforcing)** | Every process has a domain; policy allows only listed interactions; `untrusted_app` is very restricted | Exploited apps or daemons reaching other services |
| **seccomp** | Syscall filter on all apps (Zygote) and media processes | Kernel attack surface reduced |
| **Binder** | IPC with kernel-verified caller UID/PID | Spoofed callers |
| **Treble / AIDL HALs** | Vendor code runs in separate processes behind stable interfaces | Vendor bugs reaching the framework |
| **Verified Boot (AVB 2.0)** | `vbmeta` signs boot/system/vendor; dm-verity checks blocks on read; rollback index blocks downgrades; boot state shown to the user (green/yellow/orange) | Persistent rootkits, downgrade attacks |
| **File-Based Encryption** | Per-user, per-boot-state keys; inline crypto engine; keys bound to the TEE | Data theft from a lost device |
| **Keystore / KeyMint** | Keys generated and used inside the TEE (or a **StrongBox** secure element); key attestation | Key extraction even with root |
| **Gatekeeper / Weaver** | PIN/password checks with throttling in the TEE | Brute-forcing the lock screen |
| **Memory safety** | Hardened allocator (Scudo), CFI, shadow call stack, Rust for new code, MTE on Armv9 | Exploit reliability |
| **Updates** | Monthly security bulletins, A/B seamless updates, Mainline (APEX) modules | Long exposure windows |

## Android Automotive OS specifics

| Component | Role | Security point |
|---|---|---|
| **Car service** | Framework service exposing vehicle data and controls | Access gated by `android.car.permission.*` |
| **Vehicle HAL (VHAL)** | Maps vehicle properties (speed, HVAC, gear) to the vehicle network | The trust boundary between the head unit and the car: validate and rate-limit |
| Vehicle network service / gateway | Often on a separate MCU or QNX/Linux domain | The head unit must not send arbitrary CAN frames |
| Multi-user, driver distraction | User profiles, UX restrictions while driving | Safety and privacy |

```
App ──(car permission)──► CarService ──► VHAL ──(IPC / SOME/IP / SPI)──► gateway MCU ──► CAN
     sandbox + SELinux        framework       vendor process            filter + SecOC
```

## Checks you can run (adb)

```bash
adb shell getenforce                                   # Enforcing
adb shell getprop ro.boot.verifiedbootstate            # green = locked, verified with OEM key
adb shell getprop ro.boot.vbmeta.device_state          # locked / unlocked
adb shell getprop ro.crypto.type                       # file (FBE)
adb shell ps -A -Z | head                              # SELinux domains of processes
adb shell dumpsys package <app> | grep -i permission   # what an app was granted
adb shell getprop ro.build.version.security_patch      # patch level
```

## Hands-on

- **[Build Android (AOSP) for Raspberry Pi 4](Build-Android-Image-Raspberry-Pi-4.md)**: Raspberry Vanilla tablet/TV/car build, boot flow (init stages, zygote, system_server), boot-stage timing over adb.
- **[Home Lab guide 6, part C](../../01_Home-Lab/06-Dragon-Q6A.md#part-c-android)**: Android on the Dragon Q6A.
- [QTEE](../../04_Hardware-Security-Module/QTEE/): the TEE that backs Keystore/KeyMint on Snapdragon.
- [AI-Agents](../../11_AI-Agents/) mobile and agent security topics.

## References

- Android security overview: https://source.android.com/docs/security
- Android Verified Boot: https://source.android.com/docs/security/features/verifiedboot
- Android Automotive: https://source.android.com/docs/automotive
- Android Security Bulletins: https://source.android.com/docs/security/bulletin
