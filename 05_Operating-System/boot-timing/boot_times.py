#!/usr/bin/env python3
"""boot_times.py - measure boot markers (QNX, Linux, AUTOSAR on Linux) from the Pi's serial console.

Runs on the laptop (Windows or Linux) with the USB-UART of the Pi (cable C10).
For each run you power-cycle the Pi; the script takes the FIRST byte it
receives as T0 and records when each MARK_* line arrives.

  pip install pyserial
  python boot_times.py --port COM5 --label single --runs 10
  python boot_times.py --port /dev/ttyUSB0 --label split --runs 10
  python boot_times.py --compare                 # table of all labels
  python boot_times.py --selftest                # no hardware needed

For T0 to be close to power-on, add  uart_2ndstage=1  to config.txt so the
Pi firmware already prints on the UART. Keep config.txt identical between
variants: the extra log output costs time too, but the same for every run.
"""
import argparse
import csv
import os
import re
import statistics
import sys
import time

MARKERS = ["SCRIPT_START", "CRITICAL_READY", "IFS2_MOUNTED", "FULL_READY"]   # selftest only; any MARK_<NAME> is recorded
MARK_RE = re.compile(r"MARK_([A-Z0-9_]+)(?:\s+t=(\d+)\s*ms)?")
CSV_FIELDS = ["label", "run", "marker", "host_ms", "pi_ms"]


def read_run(port, end_marker="FULL_READY", first_byte_timeout=60.0, run_timeout=90.0,
             clock=time.monotonic, echo=True):
    """Read one boot. Returns {marker: (host_ms_since_T0, pi_ms or None)}."""
    port.timeout = 0.05
    start_wait = clock()
    buf = b""
    while not buf:                                   # wait for T0
        buf = port.read(1)
        if not buf and clock() - start_wait > first_byte_timeout:
            raise TimeoutError("no data from the Pi: check cable C10, baud rate, power")
    t0 = clock()
    line, found = buf, {}
    while clock() - t0 < run_timeout:
        chunk = port.read(256)
        if not chunk:
            continue
        now_ms = (clock() - t0) * 1000.0
        line += chunk
        while b"\n" in line:
            raw, line = line.split(b"\n", 1)
            text = raw.decode("utf-8", "replace").rstrip("\r")
            if echo:
                print(f"[{now_ms:9.1f} ms] {text}")
            m = MARK_RE.search(text)
            if m and m.group(1) not in found:
                found[m.group(1)] = (now_ms, int(m.group(2)) if m.group(2) else None)
                if m.group(1) == end_marker:
                    return found
    print(f"warning: {end_marker} not seen within {run_timeout:.0f} s", file=sys.stderr)
    return found


def append_csv(path, label, run, found):
    new = not os.path.exists(path)
    with open(path, "a", newline="") as f:
        w = csv.DictWriter(f, fieldnames=CSV_FIELDS)
        if new:
            w.writeheader()
        for marker, (host_ms, pi_ms) in found.items():
            w.writerow({"label": label, "run": run, "marker": marker,
                        "host_ms": f"{host_ms:.1f}", "pi_ms": "" if pi_ms is None else pi_ms})


def summarize(path):
    """Median / min / max of host_ms per label and marker, as text."""
    data = {}
    with open(path, newline="") as f:
        for row in csv.DictReader(f):
            data.setdefault(row["label"], {}).setdefault(row["marker"], []).append(float(row["host_ms"]))
    labels = list(data)
    every = {m for l in labels for m in data[l]}
    # order markers by when they happen (median over all labels)
    markers = sorted(every, key=lambda m: statistics.median(
        [v for l in labels for v in data[l].get(m, [])]))
    out = ["Time from first console byte (T0), milliseconds: median [min-max] (n)", ""]
    out.append(f"{'marker':<16}" + "".join(f"{l:>28}" for l in labels))
    for m in markers:
        cells = []
        for l in labels:
            v = data[l].get(m)
            cells.append(f"{statistics.median(v):8.0f} [{min(v):.0f}-{max(v):.0f}] ({len(v)})" if v else "-")
        out.append(f"{m:<16}" + "".join(f"{c:>28}" for c in cells))
    return "\n".join(out)


# ----------------------------------------------------------------------------- selftest
class _FakeClock:
    def __init__(self):
        self.t = 0.0

    def __call__(self):
        return self.t


class _FakePort:
    """Replays (seconds, text) lines; advances the fake clock on each read."""
    def __init__(self, script, clock):
        self.script, self.clock, self.timeout, self.pending = list(script), clock, None, b""

    def read(self, n):
        if not self.pending:
            if not self.script:
                self.clock.t += 1.0
                return b""
            t, text = self.script[0]
            if self.clock.t < t:          # nothing due yet: time passes
                self.clock.t = t
                return b""
            self.script.pop(0)
            self.pending = text.encode() + b"\r\n"
        data, self.pending = self.pending[:n], self.pending[n:]
        return data


def selftest():
    import tempfile
    path = os.path.join(tempfile.mkdtemp(), "results.csv")
    for label, crit in (("single", 2.9), ("split", 1.6)):
        for run in range(1, 4):
            clock = _FakeClock()
            j = run * 0.01
            script = [(0.0, "firmware: boot start"), (0.8 + j, "MARK_SCRIPT_START"),
                      (crit + j, f"MARK_CRITICAL_READY t={int((crit - 0.5) * 1000)} ms"),
                      (3.4 + j, "MARK_IFS2_MOUNTED t=2900 ms"), (3.6 + j, "MARK_FULL_READY t=3100 ms")]
            found = read_run(_FakePort(script, clock), clock=clock, echo=False)
            assert set(found) == set(MARKERS), found
            assert abs(found["CRITICAL_READY"][0] - (crit + j) * 1000) < 1, found
            append_csv(path, label, run, found)
    text = summarize(path)
    print(text)
    assert "single" in text and "split" in text and "CRITICAL_READY" in text
    print("\nselftest PASSED")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--port", help="COM5 (Windows) or /dev/ttyUSB0 (Linux)")
    ap.add_argument("--baud", type=int, default=115200)
    ap.add_argument("--label", default="run", help="variant name, e.g. single, split, split-compress")
    ap.add_argument("--runs", type=int, default=10)
    ap.add_argument("--out", default="results.csv")
    ap.add_argument("--end", default="FULL_READY", help="marker that ends a run")
    ap.add_argument("--quiet", action="store_true", help="don't echo console lines")
    ap.add_argument("--compare", action="store_true", help="only print the summary of --out")
    ap.add_argument("--selftest", action="store_true")
    a = ap.parse_args()

    if a.selftest:
        return selftest()
    if a.compare:
        return print(summarize(a.out))
    if not a.port:
        ap.error("--port is required")
    import serial                                    # pyserial
    with serial.Serial(a.port, a.baud) as port:
        for run in range(1, a.runs + 1):
            port.reset_input_buffer()
            input(f"\n[{a.label} {run}/{a.runs}] Power OFF the Pi, press Enter, then power it ON ...")
            port.reset_input_buffer()
            found = read_run(port, end_marker=a.end, echo=not a.quiet)
            append_csv(a.out, a.label, run, found)
            print("  " + ", ".join(f"{k}={v[0]:.0f} ms" for k, v in found.items()))
    print()
    print(summarize(a.out))


if __name__ == "__main__":
    main()
