# HSM concept

A hardware security module (HSM) is a separate secure core inside the microcontroller. It owns the keys and the cryptography; the application cores can only send it requests.

![HSM concept](HSM_Concept.png)

## Key concepts

- **Isolation:** the HSM has its own CPU, memory and flash; a firewall stops the host from reading HSM memory or debugging it
- **Keys never leave:** the host refers to keys by ID and only receives results (MACs, signatures, verify OK/NOK)
- **Crypto engines:** AES, CMAC, SHA, ECC/RSA accelerators and a true random number generator (TRNG)
- **Services:** secure boot, secure flashing, SecOC message MACs, key update, UDS 0x27/0x29, secure debug
- **AUTOSAR view:** application → Csm → CryIf → Crypto Driver → HSM firmware
- **SHE vs HSM:** SHE is a fixed-function AES-128 key store with a fixed key-update protocol; an HSM is programmable and adds asymmetric crypto
- **EVITA profiles:** light (≈ SHE), medium and full HSM capability levels

## To add

- [ ] Host ↔ HSM communication (mailbox, job queue, synchronous vs asynchronous jobs)
- [ ] Key lifecycle: injection at the factory, update in the field, revocation
- [ ] HSM firmware update and its own secure boot
- [ ] Performance: CMAC and signature-verify times for typical image sizes
- [ ] Comparison of HSM implementations on common automotive MCUs

## Related

- [SHE implementation](../../04_Hardware-Security-Module/SHE/)
- [HSM topic page](../../04_Hardware-Security-Module/HSM/)
- [RH850 secure boot](../RH850-Secure-Boot/)
- [Diagnostic sessions (0x27/0x29)](../Diagnostic-Sessions/)

Diagram source: [diagram-sources](diagram-sources/)
