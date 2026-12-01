#!/usr/bin/env python3
import glob, importlib, os, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import lib

def main():
    full = "--full" in sys.argv
    patterns = ["t_*.py"] + (["f_*.py"] if full else [])
    mods = sorted(p for pat in patterns for p in glob.glob(os.path.join(HERE, pat)))   # giữ NGUYÊN dòng gốc của bạn
    # MỚI 1: lọc module theo tên gõ trên dòng lệnh
    wanted = [a for a in sys.argv[1:] if not a.startswith("-")]
    mods = [m for m in mods if not wanted or any(w in os.path.basename(m) for w in wanted)]
    start = time.time()
    for path in mods:
        name = os.path.basename(path)[:-3]
        t0 = time.time()                                   # MỚI 2: bấm giờ từng module
        print(f"--- {name}", flush=True)
        try:
            importlib.import_module(name).run()
        except Exception as e:
            lib.check(f"{name} crashed: {e}", False)
        print(f"--- {name}: {time.time() - t0:.0f}s", flush=True)   # MỚI 3: in thời gian
    passed = sum(lib.RESULTS)
    print(f"{passed}/{len(lib.RESULTS)} passed in {time.time() - start:.0f}s")
    sys.exit(0 if lib.RESULTS and all(lib.RESULTS) else 1)

if __name__ == "__main__":
    main()
