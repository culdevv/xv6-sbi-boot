// dtbinfo: in thông tin DTB mà kernel đã đọc (qua kinfo). Dòng kết quả có dạng:
//   DTB valid=1 ram_mb=<MiB> ncpu=<số hart> uart=<hex> timebase=<Hz>
// tests/t_dtb.py (T09, T29) phân tích dòng này. Thoát mã 1 nếu DTB không hợp lệ.
#include "kernel/types.h"
#include "kernel/kinfo.h"
#include "user/user.h"

int
main(void)
{
  uint64 valid;
  uint64 ram_mb;
  uint64 ncpu;
  uint64 uart;
  uint64 timebase;

  valid = kinfo(KINFO_DTB, KINFO_DTB_VALID);
  ram_mb = kinfo(KINFO_DTB, KINFO_DTB_RAM_MB);
  ncpu = kinfo(KINFO_DTB, KINFO_DTB_NCPU);
  uart = kinfo(KINFO_DTB, KINFO_DTB_UART);
  timebase = kinfo(KINFO_DTB, KINFO_DTB_TIMEBASE);

  if (valid != 1 || ram_mb == ~0ULL || ncpu == ~0ULL || uart == ~0ULL ||
      timebase == ~0ULL) {
    printf("DTB valid=%d ram_mb=%d ncpu=%d uart=%d timebase=%d\n", (int)valid,
           (int)ram_mb, (int)ncpu, (int)uart, (int)timebase);
    exit(1);
  }

  printf("DTB valid=%d ram_mb=%d ncpu=%d uart=%x timebase=%d\n", (int)valid,
         (int)ram_mb, (int)ncpu, (uint)uart, (int)timebase);

  exit(0);
}
