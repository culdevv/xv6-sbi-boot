import re
from lib import Qemu, check

CPUS_LIST = [1, 2, 3, 4, 8]
MEM_LIST = ["64M", "128M", "256M"]


def check_pair(cpus, mem):
    tag = f"matrix-c{cpus}-m{mem}"
    timeout = 60 if cpus == 8 else 40
    q = Qemu(cpus, tag=tag, mem=mem)
    try:
        # 1. Boot đến dấu nhắc shell $
        if not q.expect(r"\$ ", timeout):
            return False, f"boot timeout (CPUS={cpus}, MEM={mem})"

        # 2. Gửi ls, kiểm tra thấy README và đợi xong dấu nhắc $
        q.send("ls\n")
        if not q.expect(r"\$ ", 20) or "README" not in q.last:
            return False, f"ls missing README (CPUS={cpus}, MEM={mem})"

        # 3. Gửi ticks (BẮT BUỘC có \r?\n để lấy trọn số thứ 2)
        q.send("ticks\n")
        m_ticks = q.expect(r"TICKS (\d+) (\d+)\r?\n", 30)
        if not m_ticks:
            return False, f"ticks timeout (CPUS={cpus}, MEM={mem})"
        dt = int(m_ticks.group(2)) - int(m_ticks.group(1))
        if not (20 <= dt <= 22):
            return False, f"ticks delta={dt} out of [20..22] (CPUS={cpus}, MEM={mem})"
        if not q.expect(r"\$ ", 10):
            return False, f"ticks prompt timeout (CPUS={cpus}, MEM={mem})"

        # 4. Gửi hartticks (giống hệt T13 trong tests/t_timer.py)
        q.send("hartticks\n")
        if not q.expect(r"HT_DONE", 40):
            return False, f"hartticks timeout (CPUS={cpus}, MEM={mem})"
        got = {
            int(h): int(t)
            for h, t in re.findall(r"HART (\d+) TICKS (\d+)", q.last)
        }
        if len(got) != cpus or not all(got.get(i, 0) > 0 for i in range(cpus)):
            return False, f"harts online={len(got)}/{cpus} got={got} (CPUS={cpus}, MEM={mem})"
        if not q.expect(r"\$ ", 10):
            return False, f"hartticks prompt timeout (CPUS={cpus}, MEM={mem})"

        # 5. Gửi halt, kiểm tra QEMU tắt với mã thoát 0
        q.send("halt\n")
        rc = q.wait_exit(20)
        if rc != 0:
            return False, f"halt exit code={rc} != 0 (CPUS={cpus}, MEM={mem})"

        return True, f"CPUS={cpus}, MEM={mem} (dt={dt}, harts={cpus}/{cpus}, halt=0)"
    finally:
        q.close()


def run():
    passed = 0
    failed = 0

    for cpus in CPUS_LIST:
        for mem in MEM_LIST:
            ok, detail = check_pair(cpus, mem)
            check(f"T31 matrix {detail}", ok)

            if ok:
                passed += 1
            else:
                failed += 1

    print(f"T31 MATRIX: {passed}/15 passed, {failed} failed")

    if failed:
        raise SystemExit(1)


if __name__ == "__main__":
    run()