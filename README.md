OPERATING SYSTEM HUST
PROJECT : XV6-SBI-BOOT

DATE START: 19-10-2026

MEMBERS:
VŨ ĐÌNH LỰC - 20233513
NGUYỄN HẢI NAM - 
TRƯƠNG ĐÌNH THANH - 



## Yêu cầu

Đã kiểm chứng trên Ubuntu 24.04.5 LTS (Docker `ubuntu:24.04` và máy Ubuntu thật).

Cài gói (chạy `apt-get update` trước, nếu không có thể gặp lỗi lệch phiên bản gói):

    sudo apt-get update
    sudo apt-get install -y git make gcc bc python3 \
        qemu-system-misc gcc-riscv64-unknown-elf opensbi

Lưu ý:
- Cần cả `gcc` của máy host (build công cụ `mkfs`) lẫn cross-compiler
  `gcc-riscv64-unknown-elf` (build kernel). Thiếu `gcc` host sẽ gặp lỗi
  `gcc: No such file or directory` ở bước tạo `fs.img`.
- `bc` được Makefile gọi khi `make qemu`. Thiếu `bc` thì in `bc: not found`
  (không chặn chạy nhưng gây nhiễu đầu ra).

Phiên bản đã kiểm chứng:

| Công cụ | Phiên bản |
|---|---|
| gcc (host) | 13.3.0 |
| riscv64-unknown-elf-gcc | 13.2.0 |
| QEMU | 8.2.2 |
| OpenSBI | v1.3 |
| Python | 3.12.3 |

## Chạy

    make qemu                      # mặc định CPUS=1, RAM 128M
    make qemu CPUS=4 MEM=256M      # đổi số hart và RAM
    # thoát: gõ `halt` trong xv6, hoặc Ctrl-A rồi X

## Thử trong môi trường sạch bằng Docker (tùy chọn)

    sudo docker run --rm -it ubuntu:24.04 bash
    apt-get update
    apt-get install -y git make gcc bc python3 qemu-system-misc gcc-riscv64-unknown-elf opensbi
    git clone https://github.com/culdevv/xv6-sbi-boot /xv6 && cd /xv6
    make kernel/kernel fs.img
    make test        # khoảng 9-10 phút trong container (557 s khi đo)

Kết quả kiểm tra gần nhất: xem `docs/clean-check.md`.
