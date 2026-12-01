import os, re, time
from lib import Qemu, check

IDS = {1: "T25", 4: "T26"}


def usertests():
    cpus_list = [int(x) for x in os.environ.get("USERTESTS_CPUS", "1,4").split(",")]
    reps = int(os.environ.get("USERTESTS_REPEAT", "1"))
    for cpus in cpus_list:
        for i in range(reps):
            q = Qemu(cpus, "usertests")
            try:
                q.expect(r"\$ ", 60)
                q.send("usertests\n")
                m = q.expect(r"ALL TESTS PASSED|SOME TESTS FAILED", 1800)
                for l in [l for l in q.transcript.splitlines() if "FAILED" in l][:10]:
                    print("  ", l)
                check(f"{IDS.get(cpus, 'T2x')} usertests pass (CPUS={cpus}, run {i + 1}/{reps})",
                      bool(m) and "PASSED" in m.group(0))
            finally:
                q.close()


def grind():
    secs = int(os.environ.get("GRIND_SECONDS", "300"))
    q = Qemu(4, "grind")
    try:
        q.expect(r"\$ ", 60)
        q.send("grind\n")
        time.sleep(secs)
        alive = q.p.poll() is None
        bad = re.search(r"panic|usertrap|unexpected scause|FAILED", q.transcript)
        check(f"T27 grind runs {secs}s without panic (CPUS=4)", alive and not bad)
    finally:
        q.close()


def run():
    usertests()
    grind()
