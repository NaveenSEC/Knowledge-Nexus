# HSM (Hardware Security Module)

> Status: notes to be added. This folder is a placeholder for the topic.

An HSM is dedicated, tamper-resistant hardware that generates, stores and uses cryptographic keys so they never leave it in plain form.

## Topics to cover

- [ ] Automotive HSMs: EVITA full / medium / light profiles, secure core inside the microcontroller
- [ ] Data-centre HSMs: network and PCIe HSMs, PKCS#11 interface
- [ ] Key lifecycle: generation, injection, storage, rotation, destruction
- [ ] Secure boot and secure flashing with an HSM
- [ ] Certification: FIPS 140-3 levels, Common Criteria
- [ ] SHE vs HSM: what each can and cannot do

## Related in this repo

- [SHE](../SHE/): the minimal automotive key store
- [Security Architecture](../../Security-Architecture/): UDS 0x29 authentication that relies on these keys
