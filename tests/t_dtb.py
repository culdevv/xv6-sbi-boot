import re
from lib import Qemu, check


def run():
    for cpus in (1, 2, 3, 4, 8):
        q = Qemu(cpus, "dtb")
        try:
            q.expect(r"\$ ", 60)
            q.send("dtbinfo\n")
            m = q.expect(r"DTB valid=(\d+) ram_mb=(\d+) ncpu=(\d+) .*\r?\n", 15)
            ok = bool(m) and m.group(1) == "1" and int(m.group(2)) == 128 \
                and int(m.group(3)) == cpus
            check(f"T29 DTB reports ncpu={cpus} and 128 MB RAM", ok)
        finally:
            q.close()
