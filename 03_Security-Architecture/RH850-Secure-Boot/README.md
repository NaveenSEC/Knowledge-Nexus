# RH850 secure boot

On Renesas RH850 microcontrollers with an HSM core (for example the ICU-M on RH850/U2x devices), the HSM starts first and checks the bootloader and application before the application cores are allowed to run.

> Written from public, high-level information. Add your project's details in your own words, and keep vendor NDA material out of this public repository.

![RH850 secure boot flow](RH850_Secure_Boot_Flow.png)

## Key concepts

- **Root of trust:** HSM firmware and reference values (MACs or public key) stored in protected HSM flash
- **Verification method:** CMAC with a secret key (fast, symmetric) or a signature check with a public key
- **Boot order:** HSM first, application cores held in reset until verification passes
- **Staged / background checks:** verify the bootloader at start-up and large application blocks afterwards, to meet start-up time
- **On failure:** keep the host in reset, start only a recovery bootloader, and block keys bound to secure boot
- **Updating references:** only after an authenticated reflash (UDS 0x29 + signed image) may the HSM store new reference values

## To add

- [ ] Device-specific boot sequence for your RH850 part (U2A, U2B, P1x…), in your own words
- [ ] Option bytes / configuration that enable secure boot and lock debug
- [ ] Start-up time budget: how long verification takes for each block
- [ ] Secure flashing flow and how the bootloader cooperates with the HSM
- [ ] Test cases: tampered bootloader, tampered application, rollback attempt

## Related

- [HSM concept](../HSM-Concept/)
- [Diagnostic sessions (0x27/0x29)](../Diagnostic-Sessions/)
- [AUTOSAR](../../05_Operating-System/AUTOSAR/)

Diagram source: [diagram-sources](diagram-sources/)
