#!/usr/bin/env python3
"""Headless QEMU boot & self-test runner for DiyOS.

Boots DiyOS with serial console attached to stdout, verifies all kernel tests
pass, and measures real wall-clock elapsed time around the sleep test to confirm
8253 PIT timing accuracy.
"""

import argparse
import os
import re
import select
import subprocess
import sys
import time


REQUIRED_MARKERS = [
    "[1]TEST FILE SUCCESS!!",
    "[2]TEST DIRECTORY SUCCESS!!",
    "[3]TEST FORK/EXIT SUCCESS!!",
    "[4]TEST MULTI-FORK SUCCESS!!",
    "[5]TEST SLEEP SUCCESS!!",
    "[6]TEST SHELL/SYS SUCCESS!!",
    "DiyOS powering off...",
]

SLEEP_BEGIN_MARKER = "[SLEEP_TEST_BEGIN]"
SLEEP_END_MARKER = "[SLEEP_TEST_END]"


def main() -> int:
    parser = argparse.ArgumentParser(description="Run DiyOS automated QEMU tests")
    parser.add_argument("--qemu", default="qemu-system-i386")
    parser.add_argument("--floppy", default="a.img")
    parser.add_argument("--disk", default="80m.img")
    parser.add_argument("--timeout", type=float, default=30.0)
    args = parser.parse_args()

    cmd = [
        args.qemu,
        "-m", "32",
        "-drive", f"file={args.floppy},format=raw,if=floppy,index=0",
        "-drive", f"file={args.disk},format=raw,if=ide,index=0,media=disk",
        "-boot", "a",
        "-display", "none",
        "-serial", "stdio",
        "-monitor", "none",
        "-no-reboot",
    ]

    print(f"[test] launching: {' '.join(cmd)}")
    proc = subprocess.Popen(
        cmd,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        bufsize=0,
    )

    output = ""
    sleep_t0 = None
    sleep_t1 = None
    deadline = time.monotonic() + args.timeout

    try:
        assert proc.stdout is not None
        fd = proc.stdout.fileno()
        while time.monotonic() < deadline:
            remaining = max(0.05, min(0.25, deadline - time.monotonic()))
            ready, _, _ = select.select([fd], [], [], remaining)
            if not ready:
                if proc.poll() is not None:
                    break
                continue
            chunk = os.read(fd, 512)
            if not chunk:
                break
            text = chunk.decode("ascii", errors="replace")
            sys.stdout.write(text)
            sys.stdout.flush()
            output += text

            if sleep_t0 is None and SLEEP_BEGIN_MARKER in output:
                sleep_t0 = time.monotonic()
            if sleep_t1 is None and SLEEP_END_MARKER in output:
                sleep_t1 = time.monotonic()

            if "!! panic!!" in output or "assert(" in output or "System Error" in output:
                print("\n[test] FAIL: kernel panic/assertion/exception detected!")
                return 1

            if all(m in output for m in REQUIRED_MARKERS):
                # Wait briefly for QEMU to self-exit via ACPI poweroff
                try:
                    proc.wait(timeout=3)
                except subprocess.TimeoutExpired:
                    pass
                break
    finally:
        clean_poweroff = proc.poll() == 0
        if proc.poll() is None:
            proc.terminate()
            try:
                proc.wait(timeout=3)
            except subprocess.TimeoutExpired:
                proc.kill()

    print("\n--- Test Summary ---")
    missing = [m for m in REQUIRED_MARKERS if m not in output]
    if missing:
        print(f"[test] FAIL: missing markers: {missing}")
        return 1
    if not clean_poweroff:
        print(f"[test] FAIL: QEMU did not cleanly poweroff (rc={proc.returncode})")
        return 1
    print("[test] ACPI poweroff verified: QEMU exited cleanly with rc=0")

    if sleep_t0 is not None and sleep_t1 is not None:
        elapsed = sleep_t1 - sleep_t0
        # Expecting sleep(1000) + sleep(2000) = 3.0s
        m = re.search(r"\[SLEEP_TICKS:(\d+)\]", output)
        guest_ms = int(m.group(1)) if m else None
        print(f"[test] sleep wall-clock elapsed: {elapsed:.2f}s (expected ~3.0s, guest_ticks_ms={guest_ms})")
        if not (2.3 <= elapsed <= 4.5):
            print(f"[test] FAIL: wall-clock sleep duration {elapsed:.2f}s outside expected [2.3s, 4.5s]")
            return 1

    print("[test] ALL KERNEL TESTS PASSED!")
    return 0


if __name__ == "__main__":
    sys.exit(main())
