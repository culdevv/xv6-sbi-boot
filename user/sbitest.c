#include "kernel/types.h"
#include "kernel/kinfo.h"
#include "user/user.h"

int
main(void)
{
  for (int op = 1; op <= 8; op++)
    printf("SBITEST %d %d\n", op, (int)kinfo(KINFO_SBITEST, op));
  printf("SBITEST_DONE\n");
  exit(0);
}
