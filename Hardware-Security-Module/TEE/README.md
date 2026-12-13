# TEE (Trusted Execution Environment)

> Status: notes to be added. This folder is a placeholder for the topic.

A TEE is an isolated area of the main processor where security-critical code and keys run, protected even if the normal operating system is compromised.

## Topics to cover

- [ ] Rich OS vs TEE: the normal world and the secure world
- [ ] Arm TrustZone: secure monitor, world switching, secure memory
- [ ] Other TEEs: Intel SGX/TDX, AMD SEV, RISC-V Keystone
- [ ] GlobalPlatform TEE Client API and Internal Core API
- [ ] Trusted applications (TAs): lifecycle and communication
- [ ] Secure boot chain and remote attestation
- [ ] Known attacks: side channels, fault injection, TA vulnerabilities

## Related in this repo

- [OP-TEE](../OP-TEE/) and [QTEE](../QTEE/): two TEE implementations
- [HSM](../HSM/): dedicated hardware alternative

## Where to start

- GlobalPlatform TEE specifications: https://globalplatform.org/specs-library/
