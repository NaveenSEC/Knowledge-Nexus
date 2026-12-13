# 3 · Raspberry Pi 4: QNX 8.0 lab (Pi-1)

[← Home Lab](README.md) · Theory: [QNX](../05_Operating-System/QNX/)

QNX offers a **free non-commercial licence** for QNX SDP 8.0 ("QNX Everywhere"), with a ready-made **Quick Start Target Image (QSTI)** for the Raspberry Pi 4 and Pi 5. QNX recommends a model with **8 GB RAM** and a good **32 GB+ microSD** card. The QNX Hypervisor 8.0 is included in the same free licence.

## Install

Want to **build the image yourself** instead of using the ready-made one? Follow [Build a QNX image from scratch for Raspberry Pi 4](../05_Operating-System/QNX/Build-QNX-Image-Raspberry-Pi-4.md).

1. Create a myQNX account and request the **non-commercial licence** at qnx.com/getqnx (it can take up to an hour to appear).
2. Install the **QNX Software Center** on the laptop, deploy the licence, and install **QNX SDP 8.0** (`com.qnx.qnx800`).
3. In the Software Center, install the image package for your Pi:
   - **Pi 4: `com.qnx.qnx800.quickstart.rpi4`** (your boards)

   The `.img` lands in `C:\Users\<you>\qnx800\images` (or `qnx80x`, depending on version).
4. **Raspberry Pi Imager** → device: **Raspberry Pi 4** → OS: **Use custom** → pick the `qnx_sdp8.0_rpi*_quickstart_*.img` → write.
5. Boot Pi-1 with Ethernet, a **micro-HDMI** cable (use the port next to the USB-C power) and a **USB** keyboard (Bluetooth keyboards aren't supported). Note the IP shown on screen, then reserve it as `10.10.0.11` on the lab router.
6. Log in over SSH with the user/password given in the QSTI guide for your image version.

## Explore the microkernel (and check what you see)

| Command | What it shows | QNX concept |
|---|---|---|
| `uname -a` | QNX 8.0 on aarch64 | — |
| `pidin info` | CPUs, RAM, boot time | |
| `pidin` | every process and thread with its state (`RECEIVE`, `REPLY`, `SEND`...) | Threads blocked in **message passing** |
| `pidin -p io-sock` / `pidin -p devc-ser*` | drivers are **ordinary processes** | Drivers live in user space, not in the kernel |
| `ls /proc/mount` and `ls /dev` | resource managers that registered a path | **Resource managers** own parts of the path space |
| `slay devc-...` then watch the device disappear and restart it | killing a driver doesn't crash the OS | Fault isolation of the microkernel |
| `slog2info` | system log | |
| `use <program>` | built-in usage text | |

## Build and run your own program

On the laptop, open the **QNX SDP command prompt** (`qnxsdp-env.bat`), then:

```bat
qcc -Vgcc_ntoaarch64le -o hello hello.c
scp hello qnxuser@10.10.0.11:/tmp/
ssh qnxuser@10.10.0.11 /tmp/hello
```

The whole [ProgramC](../08_ProgramC/) course is portable C17. Build it for QNX with
`qcc -Vgcc_ntoaarch64le -std=c17 -IProgramC/include 08_ProgramC/src/*.c -o learnc` and run `./learnc all` on the Pi.

## Message passing: the heart of QNX

`server.c`:
```c
#include <stdio.h>
#include <string.h>
#include <sys/neutrino.h>
#include <process.h>

int main(void) {
    int chid = ChannelCreate(0);                       /* 1. create a channel */
    printf("server pid %d chid %d\n", getpid(), chid);
    for (;;) {
        char msg[64], reply[64];
        int rcvid = MsgReceive(chid, msg, sizeof msg, NULL);   /* 2. block until a client sends */
        snprintf(reply, sizeof reply, "ACK: %s", msg);
        MsgReply(rcvid, 0, reply, strlen(reply) + 1);  /* 3. unblock the client with a reply */
    }
}
```
`client.c`:
```c
#include <stdio.h>
#include <stdlib.h>
#include <sys/neutrino.h>

int main(int argc, char **argv) {                      /* usage: client <server-pid> <chid> */
    int coid = ConnectAttach(0, atoi(argv[1]), atoi(argv[2]), _NTO_SIDE_CHANNEL, 0);
    char reply[64];
    MsgSend(coid, "brake=1", 8, reply, sizeof reply);  /* blocks: SEND -> REPLY -> ready */
    printf("%s\n", reply);
    return 0;
}
```
Run the server in one SSH session and the client in another. Then run `pidin` while the client waits, and watch the states change from `SEND` to `REPLY`.

**Synchronous message passing:**
```
client  --MsgSend()-->  [SEND blocked]  server MsgReceive() gets it   [REPLY blocked]
client  <--MsgReply()-- server                                      client READY again
```

## Security features to study on the Pi

| Feature | Where to look | Exercise |
|---|---|---|
| Security policies (`secpol`) | QNX docs: "Security policies"; `secpolcompile` | Give the server a type and allow only that type to attach to its channel |
| Abilities (`procmgr_ability`) | `use procnto`, docs | Drop all abilities in the server after start-up, then show a privileged call failing |
| Path-space permissions | `ls -l /dev`, resource manager `iofunc` checks | Make your resource manager reject non-root opens |
| Hypervisor | QNX Hypervisor 8.0 (free licence) | Build the Pi 4 image with a QNX guest and a Linux guest; ping between them |

**Swap roles any time:** keep one SD card with QNX and one with Raspberry Pi OS. Either Pi 4 can be the QNX board.

## Results

| Check | Result |
|---|---|
| QNX boots, `uname -a` shows QNX 8.0 | |
| Driver killed with `slay` and restarted, OS still running | |
| Message-passing server/client works, states seen in `pidin` | |
| ProgramC built with `qcc`: checks passed | |
