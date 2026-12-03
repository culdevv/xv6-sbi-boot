from lib import Qemu, check


def test_dtbinfo(cpus):
    q = Qemu(cpus, "dtb")
    try:
        ready = bool(q.expect(r"\$ ", 60))
        if ready:
            q.send("dtbinfo\n")
            output = q.expect(
                r"DTB valid=(\d+) ram_mb=(\d+) ncpu=(\d+) "
                r"uart=([0-9a-fA-F]+) timebase=(\d+)\r?\n",
                15,
            )
        else:
            output = None

        if output:
            valid, ram_mb, ncpu, uart, timebase = output.groups()
            ok = (
                int(valid) == 1
                and int(ram_mb) == 128
                and int(ncpu) == cpus
                and int(uart, 16) == 0x10000000
                and int(timebase) == 10000000
            )
        else:
            ok = False

        check(f"T29 DTBINFO fields (CPUS={cpus})", ok)
    finally:
        q.close()


def run():
    for cpus in (1, 2, 3, 4, 8):
        test_dtbinfo(cpus)
