// hartticks: in số ngắt timer đã nhận của từng hart đang chạy, dạng
// "HART <i> TICKS <t>", rồi HT_DONE. tests/t_timer.py (T13) phân tích các dòng này.
#include "kernel/types.h"
#include "kernel/kinfo.h"
#include "user/user.h"

int
main(void)
{
  pause(20); // ngủ 20 tick để mỗi hart kịp nhận ngắt timer
  int n = (int)kinfo(KINFO_NCPU, 0);
  for (int i = 0; i < n; i++) {
    int t = (int)kinfo(KINFO_HARTTICKS, i);
    printf("HART %d TICKS %d\n", i, t);
  }
  printf("HT_DONE\n");
  exit(0);
}