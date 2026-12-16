"""T10: boot lặp lại BOOT_REPEAT lần cho mỗi cấu hình CPUS = 1, 2, 3, 4, 8 (mặc định 20 lần,
3 lần khi CI); phải tới shell, đủ hart, log sạch.
T24: chỉ chạy khi STRESS50=1, boot CPUS=8 lặp 50 lần để bắt race khi khởi động hart.
"""
import os
import re
import time

from lib import Qemu, check, quick

# Dấu hiệu lỗi trong log boot
BAD = re.compile(r"panic|unexpected|get_status error|sbi error")


def harts_started(q, cpus, timeout=20):
    end = time.time() + timeout
    while time.time() < end:
        if len(set(re.findall(r"hart (\d+) starting", q.transcript))) == cpus:
            return True
        time.sleep(0.5)
    return False


def boot_once(cpus, tag):
    q = Qemu(cpus, tag)
    try:
        prompt = bool(q.expect(r"\$ ", 60))
        full = prompt and harts_started(q, cpus)
        clean = BAD.search(q.transcript) is None
        return full, clean
    finally:
        q.close()


def run():
    n = int(os.environ.get("BOOT_REPEAT", "3" if quick() else "20"))
    bad = []
    for cpus in (1, 2, 3, 4, 8):
        full = clean = 0
        for _ in range(n):
            f, c = boot_once(cpus, f"stress{cpus}")
            full += 1 if f else 0
            clean += 1 if (f and c) else 0
        print(f"  CPUS={cpus}: boot+đủ hart {full}/{n}, log sạch {clean}/{n}", flush=True)
        if clean != n:
            bad.append(f"CPUS={cpus}: {clean}/{n}")
    check(f"T10 repeated boot x{n} per config (CPUS 1,2,3,4,8), clean log", not bad)
    if bad:
        print("  ", "; ".join(bad))
    if os.environ.get("STRESS50"):
        full = sum(1 for _ in range(50) if all(boot_once(8, "race")))
        check(f"T24 no start race: CPUS=8 x50 ({full}/50)", full == 50)
