"""Vẽ đồ thị từ bench/results/*.csv (do bench/bench.py tạo) thành bench/results/<phép đo>.png.

Chạy từ thư mục gốc repo: python3 bench/plot.py
Nhãn "n=5" trong chú thích là số lần đo mặc định (--reps 5).
"""
import csv
import glob
import statistics

import matplotlib

matplotlib.use("Agg")  # vẽ ra file, không cần màn hình
import matplotlib.pyplot as plt  # noqa: E402

# (tiền tố file CSV, tiêu đề đồ thị, nhãn trục y)
SPECS = [
    ("timer", "Tần số ngắt định thời (Timer Interrupt)", "mHz (danh nghĩa 10000)"),
    ("boot", "Thời gian khởi động đến dấu nhắc Shell", "ms"),
    ("ecall", "Chi phí một lời gọi SBI (ecall)", "ns / lời gọi"),
    ("printf", "Thông lượng xuất Console (printf)", "ký tự / giây"),
]


def load_metric(prefix):
    """Đọc mọi CSV có tên bắt đầu bằng prefix; trả về {(series, config): [giá trị]}."""
    data = {}
    paths = sorted(glob.glob(f"bench/results/{prefix}*.csv"))
    for path in paths:
        with open(path, newline="") as f:
            for row in csv.DictReader(f):
                s = row["series"].strip()
                c = row["config"].strip()
                v = float(row["value"])
                data.setdefault((s, c), []).append(v)
    return data


def plot_metric(prefix, title, ylabel):
    """Vẽ cột (trung bình) kèm thanh lỗi (độ lệch chuẩn) cho từng series và cấu hình."""
    data = load_metric(prefix)
    if not data:
        print(f"[SKIP] Không tìm thấy dữ liệu cho '{prefix}'")
        return

    series_order = ["stock", "uart", "new"]
    found_series = {s for s, _ in data}
    series = [s for s in series_order if s in found_series] + sorted(
        found_series - set(series_order)
    )
    configs = sorted({c for _, c in data})

    width = 0.72 / max(len(series), 1)
    fig, ax = plt.subplots(figsize=(6.5, 4.2))

    for i, s in enumerate(series):
        means, errs = [], []
        for c in configs:
            vals = data.get((s, c), [])
            means.append(statistics.mean(vals) if vals else 0.0)
            errs.append(statistics.stdev(vals) if len(vals) > 1 else 0.0)

        xs = [j + i * width for j in range(len(configs))]
        bars = ax.bar(xs, means, width, yerr=errs, capsize=4, label=f"{s} (n=5)")
        for bar, m in zip(bars, means):
            if m > 0:
                ax.annotate(
                    f"{m:.1f}",
                    xy=(bar.get_x() + bar.get_width() / 2, m),
                    xytext=(0, 4),
                    textcoords="offset points",
                    ha="center",
                    va="bottom",
                    fontsize=8,
                )

    ax.set_xticks([j + width * (len(series) - 1) / 2 for j in range(len(configs))])
    ax.set_xticklabels(configs)
    ax.set_ylabel(ylabel)
    ax.set_title(title)
    ax.grid(axis="y", linestyle="--", alpha=0.4)
    ax.legend()
    fig.tight_layout()

    out_png = f"bench/results/{prefix}.png"
    fig.savefig(out_png, dpi=200)
    plt.close(fig)
    print(f"Saved -> {out_png}")


if __name__ == "__main__":
    for spec in SPECS:
        plot_metric(*spec)
