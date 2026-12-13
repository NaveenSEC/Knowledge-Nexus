# Qualcomm SA8255 secure JTAG

Debug access (JTAG) must be open during development and closed in production, without losing the ability to analyse field returns. On Snapdragon SoCs this is done with debug-disable fuses plus a signed debug policy that re-opens debug for specific devices only.

> Written from public, high-level information. Add your project's details in your own words, and keep vendor NDA material out of this public repository.

![SA8255 secure JTAG lifecycle](SA8255_Secure_JTAG.png)

## Key concepts

- **Lifecycle:** development (open) → production (locked by fuses) → field return (re-opened per device)
- **Signed debug policy:** an OEM-signed image listing which debug features to open and the serial numbers of allowed devices
- **Debug domains:** non-secure OS, secure world (QTEE) and subsystems can be opened separately
- **Key protection:** opening debug changes the boot state, so keys sealed to the production state stay unavailable
- **Process:** debug requests are approved and logged; signing keys stay in an HSM
- **Threats addressed:** reading memory and keys over JTAG, bypassing secure boot, extracting firmware

## To add

- [ ] Your organisation's debug-unlock process: request, approval, signing, logging
- [ ] Which debug features are allowed in each lifecycle state
- [ ] How field-return devices are tracked and re-locked
- [ ] Test cases: debug blocked in production, unlock only for listed serial numbers

## Related

- [Concept page and comparison with other Qualcomm chips](../Security-Concepts/Secure-JTAG.md)
- [SA8255 secure boot](../Qualcomm-SA8255-Secure-Boot/)
- [TEE](../../Hardware-Security-Module/TEE/)
- [Ethical Hacking Lab](../../Others/Ethical-Hacking-Lab/) (hardware debug attacks)

Diagram source: [diagram-sources](diagram-sources/)
