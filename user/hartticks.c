#include "kernel/types.h"
#include "kernel/kinfo.h"
#include "user/user.h"

int
main(void)
{
  pause(20);
  int n = (int)kinfo(KINFO_NCPU, 0);
  for (int i = 0; i < n; i++) {
    int t = (int)kinfo(KINFO_HARTTICKS, i);
    printf("HART %d TICKS %d\n", i, t);
  }
  printf("HT_DONE\n");
  exit(0);
}