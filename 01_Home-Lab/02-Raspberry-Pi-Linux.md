# 2 · Raspberry Pi: Linux security lab (Pi-2)

[← Home Lab](README.md) · Theory: [Linux security](../05_Operating-System/Linux/)

## Install

1. On the laptop, open **Raspberry Pi Imager** → device: **Raspberry Pi 4** → OS: **Raspberry Pi OS Lite (64-bit)**.
2. In the settings (gear), set hostname `lin-pi`, user `pi`, **enable SSH with public-key authentication only**, paste your `id_ed25519.pub`, set locale/time zone (Asia/Kolkata).
3. Write the card, boot, and log in: `ssh lin-pi`. Update: `sudo apt update && sudo apt full-upgrade -y && sudo reboot`.

## Baseline: measure before you harden

```bash
sudo apt install -y lynis nmap auditd apparmor-utils libseccomp-dev build-essential cmake git
sudo lynis audit system --quick | tee ~/lynis-before.txt   # note the "Hardening index"
ss -tulpn                       # what is listening?
nmap -p- 10.10.0.12             # run from the laptop (Nmap for Windows) or Pi-1: what does an attacker see?
```

## Harden, then check each item

| # | Control | Do | Check |
|---|---|---|---|
| 1 | SSH | `/etc/ssh/sshd_config.d/lab.conf`: `PasswordAuthentication no`, `PermitRootLogin no`, `AllowUsers pi` → `sudo systemctl reload ssh` | `ssh -o PreferredAuthentications=password lin-pi` is refused |
| 2 | Firewall | `sudo apt install nftables`; allow only SSH (22) from 10.10.0.0/24; default drop | `sudo nft list ruleset`; nmap from the laptop shows only 22 |
| 3 | Updates | `sudo apt install unattended-upgrades` | `systemctl status unattended-upgrades` |
| 4 | Users and sudo | remove unused users, `sudo` needs password | `sudo -l`, `getent group sudo` |
| 5 | MAC (AppArmor) | add `apparmor=1 security=apparmor` to `/boot/firmware/cmdline.txt` if not enabled, reboot | `sudo aa-status` shows profiles loaded |
| 6 | Kernel settings | `/etc/sysctl.d/99-lab.conf`: `kernel.kptr_restrict=2`, `kernel.dmesg_restrict=1`, `net.ipv4.conf.all.rp_filter=1`, `kernel.unprivileged_bpf_disabled=1` | `sysctl -a \| grep -E 'kptr\|dmesg_restrict'` |
| 7 | Audit | `sudo systemctl enable --now auditd`; rule `-w /etc/passwd -p wa -k passwd` | edit a user → `sudo ausearch -k passwd` |
| 8 | Services | disable what you don't use: `bluetooth`, `avahi-daemon`, `triggerhappy` | `systemctl list-unit-files --state=enabled` |
| 9 | seccomp | build the sample below | the blocked syscall is killed |
| 10 | Logs off-box | Pi-2 runs rsyslog server; other boards forward to it | `logger test` on the Q6A appears on Pi-2 |

Re-run `sudo lynis audit system --quick` and compare the hardening index with `lynis-before.txt`.

### seccomp in 20 lines

```c
// seccomp_demo.c  -  gcc seccomp_demo.c -lseccomp -o seccomp_demo && ./seccomp_demo
#include <seccomp.h>
#include <stdio.h>
#include <unistd.h>
int main(void) {
    scmp_filter_ctx ctx = seccomp_init(SCMP_ACT_ALLOW);           // allow everything...
    seccomp_rule_add(ctx, SCMP_ACT_KILL_PROCESS, SCMP_SYS(execve), 0);  // ...except starting programs
    seccomp_load(ctx);
    puts("filter loaded, now trying execve (process will be killed)");
    fflush(stdout);
    execl("/bin/ls", "ls", (char *)NULL);
    puts("never printed");
    return 0;
}
```

## Run the C/C++ courses on the Pi

```bash
git clone https://github.com/naveenkumar-balasubramanian/Knowledge-Nexus.git && cd Knowledge-Nexus
cmake -S ProgramC -B build-c && cmake --build build-c && ./build-c/ProgramC all
cmake -S ProgramC++ -B build-cpp && cmake --build build-cpp -j4 && ./build-cpp/ProgramCpp all
```

Compare topic 02's output (sizes, `long` is 8 bytes on 64-bit Linux, 4 on Windows) and topic 17 (endianness).

## Optional, advanced

- **Raspberry Pi secure boot** (Pi 4): the boot EEPROM can be locked to your own signing key. ⛔ This programs OTP and **cannot be undone**; read the official `usbboot` secure-boot docs before trying, and only on a spare Pi.
- **dm-verity / read-only root** with an overlay filesystem: `sudo raspi-config` → Performance → Overlay File System.

## Results

| Check | Before | After |
|---|---|---|
| Lynis hardening index | | |
| Open TCP ports (nmap) | | |
| AppArmor profiles enforced | | |
| Password SSH login possible? | | |
