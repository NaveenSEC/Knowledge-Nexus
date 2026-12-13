#!/usr/bin/env bash
# verify_security.sh - READ-ONLY security state report for the Radxa Dragon Q6A (QCS6490).
# It never writes fuses, RPMB, EFI variables or partitions. Run on the board:
#   sudo bash verify_security.sh | tee security_report_$(date +%F).txt
# Some checks need the Qualcomm Linux (Yocto) image; on Radxa OS / Ubuntu they show INFO or MISS.

G='\033[32m'; Y='\033[33m'; R='\033[31m'; N='\033[0m'
pass(){ printf "${G}[PASS]${N} %-28s %s\n" "$1" "$2"; }
warn(){ printf "${Y}[WARN]${N} %-28s %s\n" "$1" "$2"; }
miss(){ printf "${R}[MISS]${N} %-28s %s\n" "$1" "$2"; }
info(){ printf "[INFO] %-28s %s\n" "$1" "$2"; }
have(){ command -v "$1" >/dev/null 2>&1; }
kcfg(){ # print value of a kernel config option, if config is readable
  local f; for f in /proc/config.gz "/boot/config-$(uname -r)"; do
    [ -r "$f" ] || continue
    if [[ $f == *.gz ]]; then zcat "$f"; else cat "$f"; fi | grep -E "^$1=" | cut -d= -f2; return
  done; }

echo "== Dragon Q6A security report: $(date) =="
echo "Kernel: $(uname -r)   OS: $(. /etc/os-release 2>/dev/null; echo "$PRETTY_NAME")"
echo

echo "-- 1. Identity --"
info "SoC" "$(cat /sys/devices/soc0/machine 2>/dev/null || echo '?') family=$(cat /sys/devices/soc0/family 2>/dev/null || echo '?')"
info "SoC id / revision" "$(cat /sys/devices/soc0/soc_id 2>/dev/null || echo '?') / $(cat /sys/devices/soc0/revision 2>/dev/null || echo '?')"
if [ -r /sys/devices/soc0/serial_number ]; then
  s=$(cat /sys/devices/soc0/serial_number)
  info "Chip serial (masked)" "****${s: -4}   (full value is what APDP binds to; don't publish it)"
fi

echo; echo "-- 2. Boot chain --"
if dmesg 2>/dev/null | grep -qi "secure boot"; then
  info "Kernel log mentions" "$(dmesg | grep -i 'secure boot' | head -1)"
fi
info "XBL 'Secure Boot: On/Off'" "read it on the debug UART at power-on (see Feature-Verification.md)"
if [ -d /sys/firmware/efi ]; then
  pass "UEFI boot" "system booted through UEFI"
  sb=$(od -An -t u1 -j4 -N1 /sys/firmware/efi/efivars/SecureBoot-8be4df61-93ca-11d2-aa0d-00e098032b8c 2>/dev/null | tr -d ' ')
  case "$sb" in 1) pass "UEFI Secure Boot" "enabled";; 0) warn "UEFI Secure Boot" "disabled (default on Qualcomm Linux / Radxa OS)";; *) info "UEFI Secure Boot" "SecureBoot variable not readable";; esac
  sm=$(od -An -t u1 -j4 -N1 /sys/firmware/efi/efivars/SetupMode-8be4df61-93ca-11d2-aa0d-00e098032b8c 2>/dev/null | tr -d ' ')
  [ "$sm" = 1 ] && warn "UEFI Setup Mode" "on: no Platform Key enrolled"
else
  info "UEFI boot" "/sys/firmware/efi not present"
fi
[ -r /sys/kernel/security/lockdown ] && info "Kernel lockdown" "$(cat /sys/kernel/security/lockdown)"

echo; echo "-- 3. Trusted execution (QTEE) --"
if [ -e /dev/tee0 ]; then pass "QCOMTEE driver" "/dev/tee0 present"; else miss "QCOMTEE driver" "/dev/tee0 missing (expected on Qualcomm Linux image)"; fi
ls /usr/lib/libmink* >/dev/null 2>&1 && pass "Mink / GP libraries" "$(ls /usr/lib/libmink* | xargs -n1 basename | tr '\n' ' ')" || miss "Mink / GP libraries" "libmink* not in /usr/lib"
if have systemctl && systemctl list-unit-files 2>/dev/null | grep -q qteesupplicant; then
  st=$(systemctl is-active qteesupplicant.service 2>/dev/null)
  [ "$st" = active ] && pass "QTEE supplicant" "active" || warn "QTEE supplicant" "$st"
else miss "QTEE supplicant" "qteesupplicant.service not installed"; fi
have rpmb_client && info "RPMB" "run 'rpmb_client -p' option 2 by hand (read-only status). NEVER provision on an unfused board" || info "RPMB tool" "rpmb_client not installed"

echo; echo "-- 4. Subsystems (secure PIL) --"
for r in /sys/class/remoteproc/remoteproc*; do
  [ -d "$r" ] || continue
  info "$(basename "$r")" "$(cat "$r"/name 2>/dev/null) state=$(cat "$r"/state 2>/dev/null) fw=$(cat "$r"/firmware 2>/dev/null)"
done
dmesg 2>/dev/null | grep -iE "smmu|iommu" | head -2 | while read -r l; do info "SMMU / IOMMU" "${l:0:90}"; done

echo; echo "-- 5. Crypto, RNG, storage --"
grep -qiE "qce|qcom" /proc/crypto 2>/dev/null && pass "HW crypto (qcrypto/QCE)" "$(grep -iE '^driver.*(qce|qcom)' /proc/crypto | sort -u | head -3 | awk '{print $3}' | tr '\n' ' ')" || warn "HW crypto (qcrypto/QCE)" "no Qualcomm driver in /proc/crypto"
if [ -r /sys/class/misc/hw_random/rng_current ]; then info "Hardware RNG" "$(cat /sys/class/misc/hw_random/rng_current) (available: $(cat /sys/class/misc/hw_random/rng_available))"; else warn "Hardware RNG" "no hwrng device"; fi
found=0; for q in /sys/block/*/queue/crypto; do
  [ -d "$q" ] || continue; found=1
  pass "Inline crypto (ICE)" "$(echo "$q" | cut -d/ -f4): modes=$(ls "$q"/modes 2>/dev/null | tr '\n' ' ')"
done; [ $found = 0 ] && info "Inline crypto (ICE)" "no blk-crypto device (ICE is on UFS/eMMC; not on SD/NVMe)"
have fscrypt && info "fscrypt" "$(fscrypt status 2>/dev/null | head -1)" || info "fscrypt" "tool not installed"
grep -q "wrappedkey" /proc/cmdline && pass "Hardware-wrapped keys" "enabled on kernel cmdline" || info "Hardware-wrapped keys" "not on kernel cmdline"
mount | grep -q " on / .*[(,]ro[,)]" && pass "Read-only rootfs" "/ mounted ro" || warn "Read-only rootfs" "/ is read-write"
if have dmsetup && dmsetup table 2>/dev/null | grep -q verity; then pass "dm-verity" "verity target active"; else info "dm-verity" "no verity target"; fi

echo; echo "-- 6. OS hardening --"
if have getenforce; then m=$(getenforce); [ "$m" = Enforcing ] && pass "SELinux" "$m" || warn "SELinux" "$m"
else miss "SELinux" "getenforce not found (config: $(kcfg CONFIG_SECURITY_SELINUX))"; fi
v=$(cat /proc/sys/kernel/randomize_va_space 2>/dev/null); [ "$v" = 2 ] && pass "ASLR" "randomize_va_space=2" || warn "ASLR" "randomize_va_space=$v"
grep -q nokaslr /proc/cmdline && warn "KASLR" "disabled by nokaslr" || pass "KASLR" "not disabled on cmdline"
v=$(cat /proc/sys/kernel/kptr_restrict 2>/dev/null); [ "${v:-0}" -ge 1 ] && pass "kptr_restrict" "$v" || warn "kptr_restrict" "$v (kernel pointers visible)"
v=$(cat /proc/sys/kernel/dmesg_restrict 2>/dev/null); [ "$v" = 1 ] && pass "dmesg_restrict" "1" || warn "dmesg_restrict" "$v"
for o in CONFIG_STACKPROTECTOR_STRONG CONFIG_FORTIFY_SOURCE CONFIG_STRICT_KERNEL_RWX CONFIG_ARM64_PTR_AUTH CONFIG_ARM64_BTI CONFIG_MODULE_SIG; do
  val=$(kcfg $o); [ "$val" = y ] && pass "$o" "y" || info "$o" "${val:-not set / config not readable}"
done

echo; echo "-- 7. Debug exposure --"
[ -e /dev/tpm0 ] && pass "TPM" "/dev/tpm0 present" || info "TPM" "no TPM (dTPM is an add-on on select platforms)"
ls /sys/bus/platform/drivers 2>/dev/null | grep -qi eud && warn "EUD driver" "loaded: USB debug can be turned on from Linux" || info "EUD driver" "not loaded"
[ -d /sys/kernel/debug/tracing ] && warn "debugfs" "mounted (fine for dev, remove for production)"
have sshd && info "sshd" "$(systemctl is-active ssh 2>/dev/null || systemctl is-active sshd 2>/dev/null)"
echo; echo "Done. Nothing was changed on this device."
exit 0
