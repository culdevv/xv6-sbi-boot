#include "kernel/types.h"
#include "kernel/kinfo.h"
#include "user/user.h"

int
main(void)
{
  int op;
  uint64 result;
  int failed = 0;

  printf("=== DTB parser selftest ===\n");

  for (op = 10; op <= 14; op++) {
    result = kinfo(KINFO_DTB_SELFTEST, op);
    printf("DTBTEST %d %d\n", op, (int)result);

    if (result != (op == 14 ? 0 : 1))
      failed = 1;
  }

  if (failed) {
    printf("DTBTEST_FAIL\n");
    exit(1);
  }

  printf("DTBTEST_DONE\n");
  exit(0);
}
