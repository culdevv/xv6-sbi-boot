#include "param.h"
#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "kinfo.h"
#include "dtb.h"

uint64 sbitest(uint64 op);
uint64 bench_ecall(uint64 arg);

// kinfo(what, arg)
// Returns the requested kernel information, or -1 on error.
// Mọi nhánh của switch đều return; không có nhánh nào rơi xuống nhánh kế tiếp.
uint64
sys_kinfo(void)
{
  int what;
  uint64 arg;

  argint(0, &what);
  argaddr(1, &arg);

  switch (what) {
  case KINFO_NCPU:
    // Số hart đã vào hoạt động lúc này (runtime). Khác KINFO_DTB_NCPU là số hart
    // khai báo trong DTB.
    return __atomic_load_n(&harts_online, __ATOMIC_RELAXED);

  case KINFO_HARTTICKS:
    if (arg >= NCPU)
      return -1;
    return __atomic_load_n(&hart_ticks[arg], __ATOMIC_RELAXED);

  case KINFO_FREEPAGES:
    return kfree_count();

  case KINFO_FREEINODES:
    return ifree_count(ROOTDEV);

  case KINFO_SBITEST:
    return sbitest((uint64)arg);

  case KINFO_DTB:
    // Đọc boot_dtb_* không cần khóa: chỉ được ghi trong dtb_apply() trước khi có
    // tiến trình người dùng, sau đó chỉ đọc.
    if (arg == KINFO_DTB_VALID)
      return boot_dtb_valid;

    if (!boot_dtb_valid)
      return -1;

    switch (arg) {
    case KINFO_DTB_RAM_MB:
      return boot_dtb_info.ram_size / (1024 * 1024);
    case KINFO_DTB_NCPU:
      return boot_dtb_info.hart_count;
    case KINFO_DTB_UART:
      return boot_dtb_info.uart_base;
    case KINFO_DTB_TIMEBASE:
      return boot_dtb_info.timebase_frequency;
    default:
      return -1;
    }

  case KINFO_BENCH_ECALL:
    return bench_ecall(arg);

  case KINFO_DTB_SELFTEST:
    // Trả về 1 nếu parser từ chối DTB bị làm hỏng, 0 nếu chấp nhận (xem dtb.c).
    return dtb_selftest((int)arg);

  default:
    return -1;
  }
}
