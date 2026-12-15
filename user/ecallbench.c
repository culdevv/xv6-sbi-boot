// ecallbench [n]: đo chi phí lời gọi SBI, n lần mỗi loại (mặc định 1000).
//   kind=0: sbi_get_spec_version (lời gọi rỗng); kind=1: sbi_set_timer.
// In "ECALLBENCH kind=<k> n=<n> ticks=<tick>" rồi EB_DONE; bench/bench.py (chế độ ecall)
// phân tích các dòng này, 1 tick = 100 ns ở 10 MHz.
#include "kernel/types.h"
#include "kernel/kinfo.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  int n = 1000;
  if (argc > 1)
    n = atoi(argv[1]);

  // kind nằm ở 32 bit cao của arg (xem kernel/benchcall.c).
  uint64 t_ver = kinfo(KINFO_BENCH_ECALL, (uint64)n | (0ULL << 32));
  uint64 t_tmr = kinfo(KINFO_BENCH_ECALL, (uint64)n | (1ULL << 32));

  printf("ECALLBENCH kind=0 n=%d ticks=%lu\n", n, t_ver);
  printf("ECALLBENCH kind=1 n=%d ticks=%lu\n", n, t_tmr);
  printf("EB_DONE\n");
  exit(0);
}