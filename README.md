# xv6 chạy ở S-mode trên OpenSBI

[![test](https://github.com/culdevv/xv6-sbi-boot/actions/workflows/test.yml/badge.svg)](https://github.com/culdevv/xv6-sbi-boot/actions)

**Học phần:** Hệ điều hành (20261) — Đại học Bách khoa Hà Nội (HUST) · **Mã dự án:** `26101` (`xv6-sbi-boot`) · **Ngày bắt đầu:** `19/10/2026`  
**Thành viên:** Nguyễn Hải Nam (`20233546`) · Vũ Đình Lực (`20233513`) · Trương Đình Thanh (`20233642`)

xv6-riscv được sửa để khởi động qua OpenSBI (kernel nạp tại 0x80200000, chạy ở S-mode),
hỗ trợ nhiều hart, timer và console qua SBI, `halt` qua SBI SRST, đọc cấu hình phần cứng từ DTB.

- Báo cáo: `docs/report/REPORT.md`
- Bản nộp: tag `final` (hash và thông tin kiểm chứng ở `docs/FINAL.md`)

## Yêu cầu

Đã kiểm chứng trên ba môi trường:

| Công cụ | Docker `ubuntu:24.04` | Máy phát triển (Ubuntu 26.04.1 LTS) | CI (GitHub Actions) |
|---|---|---|---|
| gcc (host, build `mkfs`) | 13.3.0 | 15.2.0 | có sẵn trên runner |
| riscv64-unknown-elf-gcc | 13.2.0 | 14.2.0 | gói apt của ubuntu-24.04 |
| QEMU (`qemu-system-riscv64`) | 8.2.2 | 10.2.1 | gói apt của ubuntu-24.04 |
| OpenSBI | v1.3 (banner lúc boot) | v1.8 (gói `opensbi 1.8.1-1`) | gói apt `opensbi` |
| Python | 3.12.3 | 3.14.4 | gói apt của ubuntu-24.04 |

### Ubuntu / WSL2

    sudo apt-get update
    sudo apt-get install -y git make gcc bc python3 \
        qemu-system-misc gcc-riscv64-unknown-elf opensbi

- Cần cả `gcc` host lẫn cross-compiler RISC-V. Thiếu `gcc` host sẽ lỗi
  `gcc: No such file or directory` ở bước tạo `fs.img`.
- Thiếu `bc` thì `make qemu` in `bc: not found` (không chặn chạy).
- Luôn `apt-get update` trước khi cài, kẻo gặp lỗi lệch phiên bản gói.
- WSL2: Chưa kiểm chứng trên WSL2, dự kiến giống Ubuntu.

### macOS

Chưa kiểm chứng.

## Build và chạy

    make kernel/kernel fs.img

    make qemu                      # mặc định CPUS=1, RAM 128M
    make qemu CPUS=4 MEM=256M      # đổi số hart và RAM

Thoát: gõ `halt` trong xv6, hoặc nhấn `Ctrl-A` rồi `X`.

## Test

    make test         # bộ test nhanh: 40 test sau PR #87 (39 test, 557 s khi đo trong Docker ở 5d4f170)
    make test-full    # thêm usertests CPUS=1,4, grind, kiểm tra rò rỉ (lâu, chưa đo chính thức)

Mỗi lần chạy, `make test` xóa và tạo lại `fs.img` rồi chạy `tests/run_tests.py`.
Test chạy QEMU thật, tự kiểm kết quả, in PASS/FAIL, thoát khác 0 nếu có FAIL.
Log ở `test-results/`.

CI (`.github/workflows/test.yml`, runner `ubuntu-24.04`, timeout 30 phút) chạy
build và `make test` mỗi lần push và pull request, rồi đẩy `test-results/` lên làm artifact.

## Đo lường

    python3 bench/bench.py timer  --series new --cpus 1,3,8 --reps 5
    python3 bench/bench.py boot   --series new --cpus 1,3,8 --reps 5
    python3 bench/bench.py ecall  --series new --reps 5
    python3 bench/bench.py printf --series new --reps 5
    python3 bench/plot.py          # cần matplotlib

Kết quả: `bench/results/`. Môi trường đo: `bench/ENV.md`.

## Cấu trúc thư mục

    kernel/       mã kernel
    user/         chương trình người dùng
    mkfs/         công cụ tạo fs.img
    tests/        bộ test tự động (t_*.py: make test; f_*.py: make test-full)
    bench/        công cụ và kết quả đo lường
    experiments/  thí nghiệm ban đầu
    docs/         báo cáo (report/), FIGMA/, nhật ký từng tuần (WEEK1..WEEK8), logs/
    README        README gốc của xv6 (đóng gói vào fs.img, không sửa)

## Thử trong môi trường sạch bằng Docker (tùy chọn)

    sudo docker run --rm -it ubuntu:24.04 bash
    apt-get update
    apt-get install -y git make gcc bc python3 qemu-system-misc gcc-riscv64-unknown-elf opensbi
    git clone https://github.com/culdevv/xv6-sbi-boot /xv6 && cd /xv6
    make kernel/kernel fs.img && make test

Kết quả kiểm tra gần nhất: `docs/WEEK8/NAM/check-clean.md`.

## Bản nộp

Tag `final`; hash và thông tin kiểm chứng ở `docs/FINAL.md`.
Sau tag `final` không đẩy thêm commit lên `main` trừ khi cả nhóm đồng ý.
