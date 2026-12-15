// kinfotest: kiểm tra syscall kinfo. Hai dòng "harts_online = N" và "free_pages = N"
// được tests/ phân tích (T28 đọc free_pages); đổi định dạng thì phải sửa tests/t_leak.py.
#include "kernel/types.h"
#include "kernel/param.h"
#include "kernel/kinfo.h"
#include "user/user.h"

int
main(void)
{
  uint64 ncpu;
  uint64 freepages;
  uint64 ticks;
  int i;

  printf("=== kinfo syscall test ===\n");

  ncpu = kinfo(KINFO_NCPU, 0);
  printf("harts_online = %d\n", (int)ncpu);

  if (ncpu < 1 || ncpu > NCPU) {
    printf("FAIL: invalid harts_online\n");
    exit(1);
  }

  for (i = 0; i < (int)ncpu; i++) {
    ticks = kinfo(KINFO_HARTTICKS, i);
    printf("hart_ticks[%d] = %d\n", i, (int)ticks);
  }

  freepages = kinfo(KINFO_FREEPAGES, 0);
  printf("free_pages = %d\n", (int)freepages);

  // Chỉ số hart ngoài phạm vi phải bị từ chối.
  if (kinfo(KINFO_HARTTICKS, NCPU) != ~0ULL) {
    printf("FAIL: invalid hart index was accepted\n");
    exit(1);
  }

  // Query không tồn tại phải bị từ chối.
  if (kinfo(99, 0) != ~0ULL) {
    printf("FAIL: invalid query was accepted\n");
    exit(1);
  }

  printf("PASS: kinfo syscall test\n");
  exit(0);
}
