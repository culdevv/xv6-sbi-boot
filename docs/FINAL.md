# Phiên bản Final: xv6-sbi-boot

- **Tag:** `final`
- **Commit Hash (full):** `4e787954f30f2daf31207f4a53f8ccca08fca289`
- **Ngày chốt:** 2026-12-20
- **Môi trường:**
  - OS: Ubuntu 24.04 LTS
  - GCC: `riscv64-linux-gnu-gcc ...`
  - QEMU: `qemu-system-riscv64 ...`
  - Python: `python3 ...`

## Cách build, kiểm thử và demo
```bash
make clean && make kernel/kernel fs.img
make test
make qemu CPUS=8