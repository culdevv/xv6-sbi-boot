"""T19: lệnh halt tắt QEMU với mã thoát 0.
T20: halt vẫn hoạt động khi một tiến trình đang chạy vòng lặp (CPUS=1).
T20b: halt vẫn hoạt động khi cả 4 hart đang chạy vòng lặp (CPUS=4).
"""
import time
from lib import Qemu, check


def run():
    q = Qemu(1, "halt")
    try:
        q.expect(r"\$ ", 60)
        q.send("halt\n")
        check("T19 halt powers off QEMU with exit code 0",
              q.wait_exit(20) == 0)
    finally:
        q.close()

    q = Qemu(1, "halt-busy")
    try:
        q.expect(r"\$ ", 60)
        q.send("spin &\n")
        q.expect(r"\$ ", 10)
        q.send("halt\n")
        check("T20 halt works while a process spins (CPUS=1)",
              q.wait_exit(30) == 0)
    finally:
        q.close() 
    
    q = Qemu(4, "halt-smp-busy")
    try:
        q.expect(r"\$ ", 60)
        for _ in range(4):
            q.send("spin &\n")
            time.sleep(0.2)
            q.expect(r"\$ ", 10)
        q.send("halt\n")
        check("T20b halt works under 4-hart spin load (CPUS=4)",
              q.wait_exit(30) == 0)
    finally:
        q.close()   
