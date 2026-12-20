# Phiên bản Final: xv6-sbi-boot

- **Tag:** `final`
- **Commit Hash (full):** `4e787954f30f2daf31207f4a53f8ccca08fca289`
- **Ngày giờ chốt:** 2026-12-20 18:48 +07
- **Môi trường:**
  - OS: Ubuntu 24.04 LTS
  - GCC: `riscv64-linux-gnu-gcc (Ubuntu 13.3.0-6ubuntu2~24.04.1) 13.3.0`
  - QEMU: `QEMU emulator version 8.2.2 (Debian 1:8.2.2+ds-0ubuntu1.18)`
  - Python: `Python 3.12.3`

## Cách build, kiểm thử và demo
```bash
make clean && make kernel/kernel fs.img
make test
make qemu CPUS=8