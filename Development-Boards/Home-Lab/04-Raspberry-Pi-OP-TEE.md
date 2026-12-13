# 4 · Raspberry Pi: OP-TEE lab (Pi-3)

[← Home Lab](README.md) · Theory: [OP-TEE](../../Hardware-Security-Module/OP-TEE/), [TEE](../../Hardware-Security-Module/TEE/)

OP-TEE's developer builds support **Raspberry Pi 3 Model B and 3B+** (not Pi 4/5). The OP-TEE project states plainly that this port **is not secure**: the Pi 3 has TrustZone states but lacks the hardware to isolate secure memory. It is for **learning and prototyping**, which is exactly what this lab is for.

## Build (on a Linux PC, WSL2 Ubuntu, or Pi-2; needs ~20 GB and a few hours the first time)

```bash
# 1. prerequisites (Ubuntu): see the "Prerequisites" page of the OP-TEE docs for the full list
sudo apt install -y git repo python3 python3-pycryptodome python3-pyelftools build-essential \
     device-tree-compiler flex bison libssl-dev uuid-dev libgnutls28-dev cpio rsync unzip wget bc
# 2. get the sources
mkdir -p ~/optee-rpi3 && cd ~/optee-rpi3
repo init -u https://github.com/OP-TEE/manifest.git -m rpi3.xml
repo sync -j4 --no-clone-bundle
# 3. toolchains + build TF-A, OP-TEE OS, U-Boot, Linux, buildroot rootfs, xtest and examples
cd build
make -j2 toolchains
make -j$(nproc)
```

Then follow the "Raspberry Pi 3" page of the OP-TEE docs (for your OP-TEE version) to write the generated SD-card image or boot/root partitions to the microSD card.

## Boot and test

1. Connect the USB-UART to GPIO14/15 + GND, 115200 8N1. OP-TEE builds use the **UART console, not HDMI**.
2. Power on. Watch the boot chain on the console:
   ```
   TF-A BL1/BL2 (secure)  ->  BL31 (EL3 monitor)  ->  OP-TEE OS (S-EL1)  ->  U-Boot  ->  Linux (EL1 normal world)
   ```
3. Log in as `root` and check:
   ```bash
   ls -l /dev/tee0 /dev/teepriv0      # TEE driver present
   ps | grep tee-supplicant           # normal-world helper running
   dmesg | grep -i optee              # "optee: initialized driver"
   xtest -l 0                         # quick regression run (full xtest takes much longer)
   optee_example_hello_world          # calls a trusted application (TA) that increments a value
   ```

## Write your own trusted application

Start from `optee_examples/hello_world`:
1. Copy it to `my_ta`, generate a **new UUID** (`uuidgen`), and put it in `ta/include/my_ta.h` and `ta/user_ta_header_defines.h`.
2. In the TA (`ta/my_ta.c`), add a command `CMD_HMAC` that keeps a key in **secure storage** (`TEE_CreatePersistentObject`) and returns an HMAC of the input. The key never leaves the secure world.
3. In the host app (`host/main.c`), call it with `TEEC_InvokeCommand`.
4. Rebuild (`make -j$(nproc)` in `build/`), copy the TA (`<uuid>.ta`) to `/lib/optee_armtz/` and the host binary to `/usr/bin/`, and run it.

```
Normal world (Linux)                      Secure world (OP-TEE)
host app --TEEC_InvokeCommand--> tee driver --SMC--> OP-TEE OS --> your TA (keys in secure storage)
```

## No Pi 3? Use QEMU

```bash
repo init -u https://github.com/OP-TEE/manifest.git -m qemu_v8.xml && repo sync -j4
cd build && make -j2 toolchains && make -j$(nproc) run
```
Two terminals open (normal world and secure world consoles). Type `c` in QEMU to boot, then run the same `xtest` and examples.

## Results

| Check | Result |
|---|---|
| Boot log shows BL31 and OP-TEE OS start | |
| `/dev/tee0` present, `tee-supplicant` running | |
| `optee_example_hello_world` works | |
| Own TA built, key stored in secure storage | |
