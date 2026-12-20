# Phiên bản Final: xv6-sbi-boot

- **Tag:** `final`
- **Commit Hash (full):** `4e787954f30f2daf31207f4a53f8ccca08fca289`
- **Ngày chốt:** 2026-12-20
- **Môi trường kiểm chứng:**
  - **Docker Clean-check (`ubuntu:24.04` / Ubuntu 24.04.5 LTS):**
    - GCC (host, build `mkfs`): `13.3.0`
    - Cross-compiler: `riscv64-unknown-elf-gcc 13.2.0`
    - QEMU: `qemu-system-riscv64 8.2.2`
    - OpenSBI: `v1.3`
    - Python: `3.12.3`
  - **Máy phát triển / nghiệm thu (Ubuntu 26.04.1 LTS):**
    - GCC (host): `15.2.0`
    - Cross-compiler: `riscv64-unknown-elf-gcc 14.2.0`
    - QEMU: `qemu-system-riscv64 10.2.1`
    - OpenSBI: `1.8.1-1` (`v1.8`)
    - Python: `3.14.4`

## Cách build, kiểm thử và demo

```bash
make clean && make kernel/kernel fs.img
make test
make qemu CPUS=8
```

Chi tiết kiểm tra từ repo sạch (Docker `ubuntu:24.04`): xem `docs/WEEK8/NAM/check-clean.md`.
