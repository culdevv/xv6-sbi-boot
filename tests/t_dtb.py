"""T09: boot và DTB báo đúng RAM với -m 64M, 128M, 256M.
T29: số hart trong DTB bằng -smp, với CPUS = 1..8.
T30: user/dtbtest, parser từ chối các bản sao DTB bị làm hỏng (op 10..13), chấp nhận bản
nguyên vẹn (op 14).
"""
import re
from lib import Qemu, check


def dtbinfo(q):
    """Gõ dtbinfo; trả về (valid, ram_mb, ncpu) hoặc None nếu không đọc được."""
    q.send("dtbinfo\n")
    m = q.expect(r"DTB valid=(\d+) ram_mb=(\d+) ncpu=(\d+)", 15)
    return (int(m.group(1)), int(m.group(2)), int(m.group(3))) if m else None


def run():
    for mem in ("64M", "128M", "256M"):
        q = Qemu(2, "mem", mem=mem)
        try:
            ok = bool(q.expect(r"\$ ", 60))
            if ok:
                q.send("ls\n")
                ok = bool(q.expect(r"README", 15))
            info = dtbinfo(q) if ok else None
            ok = ok and info is not None and info[0] == 1 and info[1] == int(mem[:-1])
            check(f"T09 boot and DTB agree with -m {mem}", ok)
        finally:
            q.close()

    for cpus in range(1, 9):
        q = Qemu(cpus, "smp")
        try:
            q.expect(r"\$ ", 60)
            info = dtbinfo(q)
            check(f"T29 DTB ncpu == -smp {cpus}",
                  info is not None and info[0] == 1 and info[2] == cpus)
        finally:
            q.close()


    for cpus in (2, 8):
       q = Qemu(cpus, f"dtbtest-c{cpus}")
       try:
           q.expect(r"\$ ", 60)
           q.send("dtbtest\n")
           done = q.expect(r"DTBTEST_DONE", 30)
           r = {int(a): int(b) for a, b in re.findall(r"DTBTEST (\d+) (-?\d+)", q.last)}
           ok = bool(done) and all(r.get(op) == 1 for op in (10, 11, 12, 13)) and r.get(14) == 0
           check(f"T30 corrupted DTB copies rejected, intact copy accepted, no crash (CPUS={cpus})", ok)
       finally:
           q.close()
