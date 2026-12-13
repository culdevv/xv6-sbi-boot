import sys, time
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
