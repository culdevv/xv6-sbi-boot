"""Công cụ gỡ lỗi: lặp `usertests sharedfd` N lần (mặc định 15) ở CPUS=1 để tái hiện lỗi đứng.

Chạy: python3 tests/repro_sharedfd.py [N]. Khi một lần hỏng hoặc đứng thì gửi Ctrl-P để in
danh sách tiến trình của xv6, rồi dừng.
"""
"""KHÔNG NẰM TRONG MAKE TEST, KHÔNG NẰM TRONG FINAL CODE"""

import sys
import time

from lib import Qemu

N = int(sys.argv[1]) if len(sys.argv) > 1 else 15
q = Qemu(1, "sharedfd")
try:
    assert q.expect(r"\$ ", 60), "boot không tới dấu $"
    for i in range(1, N + 1):
        t = time.time()
        q.send("usertests sharedfd\n")
        m = q.expect(r"ALL TESTS PASSED|FAILED|panic", 600)
        dt = time.time() - t
        good = bool(m) and "PASSED" in m.group(0)
        print(f"lần {i}: {'OK' if good else 'LỖI/TREO'} ({dt:.1f}s)", flush=True)
        if not good:
            print("--- gửi Ctrl-P để xem trạng thái tiến trình ---", flush=True)
            q.send("\x10")
            q.expect(r"NEVER_MATCHES", 5)
            print(q.buf[-3000:], flush=True)
            break
        q.expect(r"\$ ", 30)
finally:
    q.close()
