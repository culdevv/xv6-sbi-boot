# Kiểm tra từ repo sạch (clean check)

- Ngày: 2026-12-18
- Người thực hiện: Nam
- Môi trường: Docker container `ubuntu:24.04` (Ubuntu 24.04.5 LTS), chạy trên máy Ubuntu khác môi trường phát triển
- Repo: https://github.com/culdevv/xv6-sbi-boot
- Nhánh kiểm tra: `main`
- Commit: `5d4f170` (trùng tag `wip-w7`; Merge pull request #80 từ `feat/T7-A4-cleanup-boot-test`)

## Công cụ trong container
| Công cụ | Phiên bản |
|---|---|
| gcc (host, dùng build `mkfs`) | 13.3.0 (Ubuntu 13.3.0-6ubuntu2~24.04.2) |
| riscv64-unknown-elf-gcc | 13.2.0 (13.2.0-11ubuntu1+12) |
| QEMU | 8.2.2 (Debian 1:8.2.2+ds-0ubuntu1.20) |
| OpenSBI (banner lúc boot) | v1.3 |
| Python | 3.12.3 |

## Các bước và kết quả
| Bước | Lệnh | Kết quả |
|---|---|---|
| Cài gói | `apt-get update && apt-get install -y git make gcc bc python3 qemu-system-misc gcc-riscv64-unknown-elf opensbi` | OK |
| Clone | `git clone https://github.com/culdevv/xv6-sbi-boot /xv6` | OK |
| Build | `make clean && make kernel/kernel fs.img` | OK; thời gian 8,552 s (real); **0 cảnh báo** (`grep -ci warning build.log` = 0) |
| Test | `make test` | **39/39 PASS trong 557 s** (đếm `grep -c "^PASS"` = 39) |
| Chạy thủ công | `make qemu`, `ls`, `usertests`, `halt` | OK: boot qua OpenSBI v1.3 (`-m 128M -smp 1`), `usertests` ra **ALL TESTS PASSED**, `halt` in "halting system" và QEMU thoát, `make` không báo lỗi (mã thoát 0) |

## Kết quả `make test` (trích)
- T07: điểm vào kernel `0x80200000` PASS; T08: không còn mã M-mode PASS.
- T10: boot lặp 20 lần mỗi cấu hình CPUS = 1, 2, 3, 4, 8, đều đủ hart và log sạch (20/20 mỗi cấu hình), PASS.
- T11: `ticks` tăng đúng khi `sleep(20)` PASS.
- T12: tần số timer đo được 9,963 Hz (danh nghĩa 10 Hz), trong ±5%, PASS.
- T13: mọi hart online nhận tick (CPUS=4) PASS.
- T14: timer chia thời gian khi cả 4 hart chạy `spin` PASS.
- Thời gian: `t_static` 0 s, `t_stress` 68 s, `t_timer` 12 s, tổng 557 s.

## Lỗi gặp khi clone sạch và cách xử lý
1. **Docker: `permission denied ... /var/run/docker.sock`.** Docker cài bằng snap, user chưa có quyền. Xử lý: chạy bằng `sudo` hoặc thêm user vào nhóm `docker`. Chỉ ảnh hưởng máy chạy kiểm tra, không ảnh hưởng repo.
2. **Build lỗi `gcc: No such file or directory`, `make: *** [Makefile:151: mkfs/mkfs] Error 127`.** `mkfs` được build bằng gcc của máy host (không phải cross-compiler RISC-V), nhưng README chưa yêu cầu cài. Xử lý: thêm `gcc` vào README.
3. **`apt-get install gcc` báo `held broken packages` (lệch phiên bản `gcc-14-base`).** Danh sách gói trong container cũ. Xử lý: chạy `apt-get update` trước khi cài. Đã ghi vào README.
4. **`make qemu` in `bc: not found` và `[: Illegal number:`.** Makefile gọi `bc` nhưng container sạch chưa cài. Không chặn boot (QEMU vẫn chạy bình thường). Xử lý: thêm `bc` vào README.

## Kết luận
Từ repo sạch trên môi trường khác: clone, build (0 cảnh báo), `make test` (39/39 PASS), `make qemu`, `usertests` (ALL TESTS PASSED) và `halt` đều thành công. Sau khi README được bổ sung `gcc`, `bc` và bước `apt-get update`, người lạ làm theo README sẽ build và chạy được.

## Ghi chú
- `make test` mất 557 s trong container (không có KVM, QEMU mô phỏng thuần). Trên máy thật có thể nhanh hơn. Không rút ngắn test để tiết kiệm thời gian.
- `make qemu` không tham số chạy `-smp 1` (CPUS mặc định là 1).
- Kết quả ứng với commit `5d4f170`. Nếu `main` thay đổi mã sau đó thì kiểm tra lại trước khi gắn tag `final`.
