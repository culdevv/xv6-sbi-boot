#!/usr/bin/env python3
"""Đo hiệu năng xv6 trên QEMU, ghi CSV vào bench/results/.

Cách dùng (chạy từ thư mục gốc repo):
  python3 bench/bench.py timer  --series new   --cpus 1,3,8 --reps 5
  python3 bench/bench.py boot   --series stock --cpus 1,3,8 --reps 5 --cwd ../xv6-stock
  python3 bench/bench.py ecall  --series new   --reps 5
  python3 bench/bench.py printf --series uart  --reps 5 --cwd ../xv6-uart
Vẽ đồ thị: python3 bench/plot.py

Lưu ý: printf.csv được ghi nối (mọi series chung một file), nên xóa file này trước khi đo lại.
"""
import argparse
import csv
import math
import os
import re
import subprocess
import time


def stats(vals):
    m = sum(vals) / len(vals)
    sd = math.sqrt(sum((x - m) ** 2 for x in vals) / (len(vals) - 1)) if len(vals) > 1 else 0.0
    return m, sd


def run_qemu(workdir, cpus, cmd=None, timeout=60):
    """Chạy `make qemu`; trả về (thời gian boot tới dấu `$` tính bằng giây, toàn bộ output).

    Nếu cmd khác None thì gõ lệnh đó ở dấu nhắc rồi chờ dòng kết quả.
    """
    t0 = time.perf_counter()
    p = subprocess.Popen(
        ["make", "qemu", f"CPUS={cpus}"],
        cwd=workdir,
        stdin=subprocess.PIPE,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
        bufsize=1,
    )
    out = ""
    boot_t = None
    try:
        while True:
            ch = p.stdout.read(1)
            if not ch:
                break
            out += ch
            if boot_t is None and out.endswith("$ "):
                boot_t = time.perf_counter() - t0
                if cmd is None:
                    break
                p.stdin.write(cmd + "\n")
                p.stdin.flush()
            # Dừng khi lệnh đã in dòng kết quả và quay lại dấu nhắc.
            if cmd and ("DONE" in out or "TICKRATE_MILLIHZ" in out or "PRINTBENCH_CPS" in out) and out.endswith("$ "):
                break
            if time.perf_counter() - t0 > timeout:
                break
    finally:
        try:
            p.stdin.write("\x01x")
            p.stdin.flush()
        except Exception:
            pass
        p.terminate()
        p.wait(timeout=5)
    return boot_t, out


def main():
    ap = argparse.ArgumentParser()
    # mode chọn phép đo; --cwd chỉ thư mục xv6 cần đo (mặc định: repo này hoặc ../xv6-stock).
    ap.add_argument("mode", choices=["timer", "boot", "ecall", "printf"])
    ap.add_argument("--series", default="new")
    ap.add_argument("--reps", type=int, default=5)
    ap.add_argument("--cpus", default="1,3,8")
    ap.add_argument("--cwd", default=None)
    args = ap.parse_args()

    # Ưu tiên --cwd; printf ghi chung một file printf.csv cho mọi series.
    workdir = args.cwd if args.cwd else ("." if args.series == "new" else "../xv6-stock")
    os.makedirs("bench/results", exist_ok=True)
    out_csv = "bench/results/printf.csv" if args.mode == "printf" else f"bench/results/{args.mode}_{args.series}.csv"
    rows = []

    if args.mode == "boot":
        for c in [int(x) for x in args.cpus.split(",")]:
            vals = []
            for r in range(1, args.reps + 1):
                bt, _ = run_qemu(workdir, c, cmd=None)
                vals.append(bt * 1000.0)  # ms
                rows.append([args.series, f"cpus={c}", r, f"{bt*1000.0:.3f}"])
            m, sd = stats(vals)
            print(f"[boot {args.series} cpus={c}] mean={m:.2f} ms, std={sd:.2f} ms")

    elif args.mode == "timer":
        for c in [int(x) for x in args.cpus.split(",")]:
            vals = []
            for r in range(1, args.reps + 1):
                _, out = run_qemu(workdir, c, cmd="tickrate")
                m_obj = re.search(r"TICKRATE_MILLIHZ\s+(\d+)", out)
                val = int(m_obj.group(1))
                vals.append(val)
                rows.append([args.series, f"cpus={c}", r, val])
            m, sd = stats(vals)
            print(f"[timer {args.series} cpus={c}] mean={m:.2f} mHz, std={sd:.2f} mHz")

    elif args.mode == "ecall":
        for kind in [0, 1]:
            vals = []
            for r in range(1, args.reps + 1):
                _, out = run_qemu(workdir, 1, cmd="ecallbench 1000")
                m_obj = re.search(rf"ECALLBENCH kind={kind} n=1000 ticks=(\d+)", out)
                ticks = int(m_obj.group(1))
                ns_per_call = (ticks * 100.0) / 1000.0  # 10MHz => 1 tick = 100ns
                vals.append(ns_per_call)
                rows.append([args.series, f"kind={kind}", r, f"{ns_per_call:.2f}"])
            m, sd = stats(vals)
            print(f"[ecall {args.series} kind={kind}] mean={m:.2f} ns/call, std={sd:.2f} ns/call")

    # Đo thông lượng printf (ký tự/giây) trên CPUS=1.
    elif args.mode == "printf":
        vals = []
        for r in range(1, args.reps + 1):
            _, out = run_qemu(workdir, 1, cmd="printbench")
            m_obj = re.search(r"PRINTBENCH_CPS\s+(\d+)", out)
            val = int(m_obj.group(1))
            vals.append(val)
            rows.append([args.series, "cpus=1", r, val])
        m, sd = stats(vals)
        print(f"[printf {args.series} cpus=1] mean={m:.2f} chars/s, std={sd:.2f} chars/s")

    # printf.csv đã tồn tại thì ghi nối tiếp; các file khác ghi đè.
    is_append = (args.mode == "printf" and os.path.exists(out_csv))
    with open(out_csv, "a" if is_append else "w", newline="") as f:
        w = csv.writer(f)
        if not is_append:
            w.writerow(["series", "config", "rep", "value"])
        w.writerows(rows)
    print(f"Saved -> {out_csv}")


if __name__ == "__main__":
    main()