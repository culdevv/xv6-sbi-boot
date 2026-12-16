"""Hồi quy dài (chạy khi có --full): T25 và T26 là usertests (CPUS=1 và CPUS=4),
T27 là grind 4 hart.

Biến môi trường: USERTESTS_CPUS (mặc định "1,4"), USERTESTS_REPEAT, USERTESTS_STALL (giây
không có output thì coi là đứng), USERTESTS_TIMEOUT, GRIND_SECONDS, SKIP_USERTESTS, SKIP_GRIND.
"""
import os
import re
import subprocess
import time

from lib import Qemu, check


def fresh_fs():
    # usertests/grind ghi vào fs.img và để lại file; mỗi lần chạy phải từ đĩa sạch
    subprocess.run("rm -f fs.img && make -s fs.img", shell=True, check=True)


IDS = {1: "T25", 4: "T26"}  # mã test theo số CPUS của usertests
# Dấu hiệu lỗi trong output của grind
ERR = r"panic|usertrap|unexpected scause|grind:|FAILED"


def wait_usertests(q, total, stall):
    """Đợi kết quả usertests, in tên test hiện tại mỗi 30 giây, phát hiện đứng im."""
    t0 = last_move = time.time()
    size = 0
    while time.time() - t0 < total:
        m = q.expect(r"ALL TESTS PASSED|SOME TESTS FAILED", 30)
        if m:
            return m.group(0)
        if len(q.transcript) != size:
            size, last_move = len(q.transcript), time.time()
        names = re.findall(r"test (\w+):", q.transcript)
        cur = names[-1] if names else "-"
        print(f"  [{int(time.time() - t0)}s] usertests, test hiện tại: {cur}", flush=True)
        if time.time() - last_move > stall:
            return f"STALLED in {cur}"
    return "TIMEOUT"


def usertests():
    cpus_list = [int(x) for x in os.environ.get("USERTESTS_CPUS", "1,4").split(",")]
    reps = int(os.environ.get("USERTESTS_REPEAT", "1"))
    stall = int(os.environ.get("USERTESTS_STALL", "1200"))
    tmo = int(os.environ.get("USERTESTS_TIMEOUT", "5400"))
    for cpus in cpus_list:
        for i in range(reps):
            fresh_fs()
            q = Qemu(cpus, "usertests")
            try:
                q.expect(r"\$ ", 60)
                q.send("usertests\n")
                res = wait_usertests(q, tmo, stall)
                lines = q.transcript.replace("\r", "").splitlines()
                for j, l in enumerate(lines):
                    if "FAILED" in l:
                        print("  ", " | ".join(lines[max(0, j - 2):j + 1]))
                        break
                if res != "ALL TESTS PASSED":
                    print("  result:", res)
                check(f"{IDS.get(cpus, 'T2x')} usertests pass (CPUS={cpus}, run {i + 1}/{reps})",
                      res == "ALL TESTS PASSED")
            finally:
                q.close()


def probe(q, n, timeout=60):
    # Gõ echo trong shell: chứng tỏ scheduler, exec và fs vẫn sống dưới tải grind.
    # Token xuất hiện 2 lần (dòng gõ vào + dòng echo in ra); không chứa chữ A/B.
    tok = f"LIVE{n}X"
    q.send(f"echo {tok}\n")
    end = time.time() + timeout
    while time.time() < end:
        if q.transcript.count(tok) >= 2:
            return True
        time.sleep(1)
    return False


def grind():
    secs = int(os.environ.get("GRIND_SECONDS", "300"))
    fresh_fs()
    q = Qemu(4, "grind")
    try:
        q.expect(r"\$ ", 60)
        q.send("grind &\n")
        q.expect(r"\$ ", 20)
        mark = len(q.transcript)
        end = time.time() + secs
        err, n = None, 0
        while time.time() < end and not err:
            time.sleep(min(30, max(1, end - time.time())))
            m = re.search(ERR, q.transcript[mark:])
            if m:
                err = m.group(0)
            elif q.p.poll() is not None:
                err = "qemu exited"
            else:
                n += 1
                if not probe(q, n):
                    err = f"shell unresponsive at probe {n}"
        letters = len(re.findall(r"[AB]", q.transcript[mark:]))
        print(f"  grind: {letters} letters in {secs}s, {n} liveness probes, error={err}")
        check(f"T27 grind runs {secs}s, shell stays responsive, no error (CPUS=4)",
              err is None and (secs < 300 or letters > 0))
    finally:
        q.close()


def run():
    if not os.environ.get("SKIP_USERTESTS"):
        usertests()
    if not os.environ.get("SKIP_GRIND"):
        grind()
