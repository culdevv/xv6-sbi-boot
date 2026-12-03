#include "kernel/types.h"
#include "kernel/kinfo.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  int n = 1000;
  if (argc > 1)
    n = atoi(argv[1]);

  uint64 t_ver = kinfo(KINFO_BENCH_ECALL, (uint64)n | (0ULL << 32));
  uint64 t_tmr = kinfo(KINFO_BENCH_ECALL, (uint64)n | (1ULL << 32));

  printf("ECALLBENCH kind=0 n=%d ticks=%lu\n", n, t_ver);
  printf("ECALLBENCH kind=1 n=%d ticks=%lu\n", n, t_tmr);
  printf("EB_DONE\n");
  exit(0);
}