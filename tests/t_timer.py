"""T11: ticks tăng đúng 20 đến 22 khi sleep(20).  T12: tần số timer trong 5% của 10 Hz.
T13: mỗi hart đang chạy đều nhận ngắt timer (CPUS=4).  T14: timer preempt khi cả 4 hart
đang chạy spin.
"""
import re
import time
from lib import Qemu, check


def per_hart_ticks():
    q = Qemu(4, "hartticks")
    try:
        q.expect(r"\$ ", 60)
        q.send("hartticks\n")
        done = q.expect(r"HT_DONE", 40)
        got = {
            int(h): int(t)
            for h, t in re.findall(r"HART (\d+) TICKS (\d+)", q.last)
        }
        ok = bool(done) and len(got) == 4 and all(got.get(i, 0) > 0 for i in range(4))
        check("T13 every online hart receives timer ticks (CPUS=4)", ok)
    finally:
        q.close()


def preempt():
    q = Qemu(4, "preempt")
    try:
        q.expect(r"\$ ", 60)
        for _ in range(4):
            q.send("spin &\n")
            time.sleep(0.2)
        q.expect(r"\$ ", 15)
        q.send("ticks\n")
        m = q.expect(r"TICKS (\d+) (\d+)\r?\n", 40)
        ok = bool(m) and (int(m.group(2)) - int(m.group(1)) >= 20)
        check("T14 timer preempts when all 4 harts run spin", ok)
    finally:
        q.close()


def run():
    q = Qemu(2, "timer")
    try:
        q.expect(r"\$ ", 60)
        q.send("ticks\n")
        m = q.expect(r"TICKS (\d+) (\d+)\r?\n", 30)
        ok = bool(m) and 20 <= int(m.group(2)) - int(m.group(1)) <= 22
        check("T11 ticks advance by sleep(20)", ok)

        q.expect(r"\$ ", 10)
        q.send("tickrate\n")
        m = q.expect(r"TICKRATE_MILLIHZ (-?\d+) ticks=(\d+)\r?\n", 40)
        rate = int(m.group(1)) if m else 0
        if m:
            print(f"  measured rate = {rate / 1000:.3f} Hz (nominal 10)")
        check("T12 timer rate within 5% of 10 Hz", abs(rate - 10000) <= 500)
    finally:
        q.close()

    per_hart_ticks()
    preempt()