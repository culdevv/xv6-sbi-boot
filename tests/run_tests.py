#!/usr/bin/env python3
"""Chạy các bài kiểm thử tests/t_*.py (thêm f_*.py khi có --full).

  python3 tests/run_tests.py             # mọi t_*.py
  python3 tests/run_tests.py dtb leak    # chỉ module có tên chứa "dtb" hoặc "leak"
  python3 tests/run_tests.py --full f_regress

Mỗi module cần có hàm run() gọi lib.check(). Mã thoát 0 khi mọi check đều PASS.
Biến môi trường: CI (giảm số lần lặp), BOOT_REPEAT, STRESS50, USERTESTS_CPUS,
USERTESTS_REPEAT, USERTESTS_STALL, USERTESTS_TIMEOUT, GRIND_SECONDS, SKIP_USERTESTS, SKIP_GRIND.
"""
import glob
import importlib
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import lib  # noqa: E402


def main():
    full = "--full" in sys.argv
    patterns = ["t_*.py"] + (["f_*.py"] if full else [])
    mods = sorted(p for pat in patterns for p in glob.glob(os.path.join(HERE, pat)))
    # Chỉ chạy module có tên chứa một trong các tham số trên dòng lệnh (nếu có).
    wanted = [a for a in sys.argv[1:] if not a.startswith("-")]
    mods = [m for m in mods if not wanted or any(w in os.path.basename(m) for w in wanted)]
    start = time.time()
    for path in mods:
        name = os.path.basename(path)[:-3]
        t0 = time.time()
        print(f"--- {name}", flush=True)
        try:
            importlib.import_module(name).run()
        except Exception as e:
            lib.check(f"{name} crashed: {e}", False)
        print(f"--- {name}: {time.time() - t0:.0f}s", flush=True)
    passed = sum(lib.RESULTS)
    print(f"{passed}/{len(lib.RESULTS)} passed in {time.time() - start:.0f}s")
    sys.exit(0 if lib.RESULTS and all(lib.RESULTS) else 1)


if __name__ == "__main__":
    main()
