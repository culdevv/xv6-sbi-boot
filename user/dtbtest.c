// dtbtest: kiểm thử parser DTB bằng cách nhờ kernel làm hỏng bản sao DTB
// (kinfo KINFO_DTB_SELFTEST). Kernel trả về 1 nếu parser TỪ CHỐI, 0 nếu CHẤP NHẬN.
//   op 10 đến 13: DTB bị hỏng, phải bị từ chối (kết quả 1).
//   op 14: DTB nguyên vẹn, phải được chấp nhận (kết quả 0).
// In "DTBTEST <op> <kết quả>" cho từng op, rồi DTBTEST_DONE nếu đạt hoặc DTBTEST_FAIL.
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

    // Giá trị mong đợi: 0 cho op 14, 1 cho op 10 đến 13.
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
