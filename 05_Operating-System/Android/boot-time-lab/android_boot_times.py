#!/usr/bin/env python3
"""android_boot_times.py - measure Android boot stages on a Raspberry Pi 4 over adb.

For each run: adb reboot -> wait until sys.boot_completed=1 -> collect
  * boot_progress_* events from the event log (ms since boot), e.g.
    boot_progress_start (zygote), boot_progress_system_run (system_server),
    boot_progress_pms_ready, boot_progress_ams_ready, boot_progress_enable_screen
  * ro.boottime.<service> properties: when init started each service (ns since boot)
  * the host's wall time from 'adb reboot' to sys.boot_completed=1

  python android_boot_times.py --connect 10.10.0.11:5555 --label tablet --runs 5
  python android_boot_times.py --compare
  python android_boot_times.py --selftest          # no device needed

Needs adb (Android platform-tools) on the laptop and adb enabled on the Pi.
"""
import argparse
import csv
import os
import re
import statistics
import subprocess
import time

EVENT_RE = re.compile(r"(boot_progress_[a-z_]+).*\D(\d+)\s*$")
PROP_RE = re.compile(r"^\[ro\.boottime\.([A-Za-z0-9_\-@]+)\]: \[(\d+)\]$")
CSV_FIELDS = ["label", "run", "stage", "ms"]


class Adb:
    def __init__(self, serial=None, connect=None):
        self.connect = connect
        self.serial = serial or connect

    def run(self, *args, timeout=60):
        cmd = ["adb"] + (["-s", self.serial] if self.serial else []) + list(args)
        r = subprocess.run(cmd, capture_output=True, text=True, timeout=timeout)
        return r.stdout

    def reconnect(self):
        if self.connect:
            subprocess.run(["adb", "connect", self.connect], capture_output=True, text=True, timeout=10)


def parse_events(text):
    out = {}
    for line in text.splitlines():
        m = EVENT_RE.search(line.strip())
        if m and m.group(1) not in out:
            out[m.group(1)] = float(m.group(2))
    return out


def parse_boottime_props(text):
    """ro.boottime.<service> = ns since boot when init started it (names with no further dot)."""
    out = {}
    for line in text.splitlines():
        m = PROP_RE.match(line.strip())
        if m:
            out["svc_" + m.group(1)] = int(m.group(2)) / 1e6
    return out


def measure_once(adb, boot_timeout=300.0, clock=time.monotonic, sleep=time.sleep):
    adb.run("reboot", timeout=30)
    t0 = clock()
    sleep(5)                                         # let the device go down first
    while clock() - t0 < boot_timeout:
        adb.reconnect()
        if adb.run("shell", "getprop", "sys.boot_completed", timeout=10).strip() == "1":
            break
        sleep(1)
    else:
        raise TimeoutError("sys.boot_completed never became 1")
    stages = {"host_reboot_to_boot_completed": (clock() - t0) * 1000.0}
    stages.update(parse_events(adb.run("logcat", "-d", "-b", "events", "-v", "brief")))
    stages.update(parse_boottime_props(adb.run("shell", "getprop")))
    return stages


def append_csv(path, label, run, stages):
    new = not os.path.exists(path)
    with open(path, "a", newline="") as f:
        w = csv.DictWriter(f, fieldnames=CSV_FIELDS)
        if new:
            w.writeheader()
        for k, v in stages.items():
            w.writerow({"label": label, "run": run, "stage": k, "ms": f"{v:.1f}"})


def summarize(path, only_progress=False):
    data = {}
    with open(path, newline="") as f:
        for row in csv.DictReader(f):
            data.setdefault(row["label"], {}).setdefault(row["stage"], []).append(float(row["ms"]))
    labels = list(data)
    stages = {s for l in labels for s in data[l]}
    if only_progress:
        stages = {s for s in stages if not s.startswith("svc_")}
    stages = sorted(stages, key=lambda s: statistics.median([v for l in labels for v in data[l].get(s, [])]))
    out = ["Android boot stages, ms since kernel boot (host_* = laptop wall time): median [min-max]", ""]
    out.append(f"{'stage':<36}" + "".join(f"{l:>24}" for l in labels))
    for s in stages:
        cells = []
        for l in labels:
            v = data[l].get(s)
            cells.append(f"{statistics.median(v):7.0f} [{min(v):.0f}-{max(v):.0f}]" if v else "-")
        out.append(f"{s:<36}" + "".join(f"{c:>24}" for c in cells))
    return "\n".join(out)


# ----------------------------------------------------------------------------- selftest
class _FakeAdb:
    def __init__(self, scale):
        self.scale, self.calls, self.connect = scale, 0, None

    def reconnect(self):
        pass

    def run(self, *args, timeout=60):
        s = self.scale
        if args[:3] == ("shell", "getprop", "sys.boot_completed"):
            self.calls += 1
            return "1\n" if self.calls >= 3 else "\n"
        if args[0] == "logcat":
            return (f"I/boot_progress_start(  312): {int(9000 * s)}\n"
                    f"I/boot_progress_preload_start(  312): {int(9300 * s)}\n"
                    f"I/boot_progress_system_run(  640): {int(12500 * s)}\n"
                    f"I/boot_progress_ams_ready(  640): {int(19000 * s)}\n"
                    f"I/boot_progress_enable_screen(  640): {int(22000 * s)}\n")
        if args[:2] == ("shell", "getprop"):
            return (f"[ro.boottime.init]: [{int(2.1e9 * s)}]\n[ro.boottime.init.selinux]: [12345]\n"
                    f"[ro.boottime.zygote]: [{int(8.8e9 * s)}]\n[ro.serialno]: [abc]\n")
        return ""


def selftest():
    import tempfile
    path = os.path.join(tempfile.mkdtemp(), "android.csv")
    for label, scale in (("tablet", 1.0), ("car", 1.2)):
        for run in (1, 2):
            t = [0.0]
            st = measure_once(_FakeAdb(scale), clock=lambda: t[0], sleep=lambda d: t.__setitem__(0, t[0] + d))
            assert st["boot_progress_start"] == 9000 * scale, st
            assert abs(st["svc_zygote"] - 8800 * scale) < 1, st
            assert "svc_init.selinux" not in st and "svc_init" in st, st
            append_csv(path, label, run, st)
    text = summarize(path)
    print(text)
    assert "boot_progress_enable_screen" in text and "car" in text
    print("\nselftest PASSED")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--serial", help="adb device serial (adb devices)")
    ap.add_argument("--connect", help="ip:port for adb over the network, e.g. 10.10.0.11:5555")
    ap.add_argument("--label", default="run")
    ap.add_argument("--runs", type=int, default=5)
    ap.add_argument("--out", default="android_results.csv")
    ap.add_argument("--compare", action="store_true")
    ap.add_argument("--progress-only", action="store_true", help="hide ro.boottime.* service rows")
    ap.add_argument("--selftest", action="store_true")
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    if a.compare:
        return print(summarize(a.out, a.progress_only))
    adb = Adb(a.serial, a.connect)
    adb.reconnect()
    for run in range(1, a.runs + 1):
        print(f"[{a.label} {run}/{a.runs}] rebooting ...")
        st = measure_once(adb)
        append_csv(a.out, a.label, run, st)
        print(f"  boot_completed after {st['host_reboot_to_boot_completed'] / 1000:.1f} s (host clock)")
    print()
    print(summarize(a.out, a.progress_only))


if __name__ == "__main__":
    main()
