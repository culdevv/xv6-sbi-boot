"""Kiểm thử SBI qua user/sbitest (kernel/sbitest.c):
T15 các extension TIME, HSM, SRST, console cũ đều có; T16 extension lạ trả -2;
T21 hart_start hartid không tồn tại trả -3; T22 trạng thái hart đang chạy là STARTED (0);
T23 hart_start lên hart đang chạy trả ALREADY_AVAILABLE (-6) hoặc ALREADY_STARTED (-7).
"""
import re
from lib import Qemu, check


def run():
    q = Qemu(2, "sbitest")
    try:
        q.expect(r"\$ ", 60)
        q.send("sbitest\n")
        done = q.expect(r"SBITEST_DONE", 30)
        r = {int(a): int(b) for a, b in re.findall(r"SBITEST (\d+) (-?\d+)", q.last)}
        check("T15 SBI probe: TIME, HSM, SRST, console present",
              len(r) == 8 and all(r.get(op, 0) > 0 for op in (1, 2, 3, 4)))
        check("T16 unknown SBI extension returns NOT_SUPPORTED (-2), kernel alive",
              r.get(5) == -2 and bool(done))
        check("T21 hart_start on nonexistent hart returns INVALID_PARAM (-3)",
              r.get(6) == -3)
        check("T22 status of the running hart is STARTED (0)", r.get(7) == 0)
        check("T23 hart_start on a running hart returns ALREADY_AVAILABLE",
              r.get(8) in (-6, -7))
    finally:
        q.close()
