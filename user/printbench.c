// printbench: đo thông lượng printf, in 200 dòng 40 byte rồi in "PRINTBENCH_CPS <ký tự/giây>".
// bench/bench.py (chế độ printf) phân tích dòng này; dùng để so console SBI với UART.
#include "kernel/types.h"
#include "user/user.h"

#define TIMEBASE 10000000UL // timebase-frequency của QEMU virt (10 MHz)
#define LINES    200
#define LINE_LEN 40 // 39 ký tự + '\n' = 40 byte/dòng => tổng 8000 byte

int
main(void)
{
  uint64 t0 = gettime();
  for (int i = 0; i < LINES; i++) {
    printf("0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabc\n");
  }
  uint64 t1 = gettime();

  uint64 dt = t1 - t0;
  if (dt == 0)
    dt = 1;
  uint64 total_chars = (uint64)LINES * LINE_LEN;
  uint64 cps = (total_chars * TIMEBASE) / dt;

  printf("PRINTBENCH_CPS %lu\n", cps);
  exit(0);
}