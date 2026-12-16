// benchcall.c: đo chi phí lời gọi SBI, dùng cho kinfo(KINFO_BENCH_ECALL, arg).
#include "types.h"
#include "param.h"
#include "riscv.h"
#include "defs.h"
#include "sbi.h"

// arg: 32 bit thấp = n (số lần gọi, 1..100000);
//      32 bit cao  = kind (0: sbi_get_spec_version, khác 0: sbi_set_timer).
// Trả về tổng số tick của r_time() cho n lần gọi, hoặc ~0 nếu n không hợp lệ.
// Bất biến: push_off() giữ vòng đo trên một hart và tắt ngắt, để ngắt timer hoặc việc
// đổi hart không làm sai số đo. Với kind khác 0, mỗi lần gọi đặt lại hẹn giờ của hart này.
uint64
bench_ecall(uint64 arg)
{
  int n = (int)(arg & 0xffffffffULL);
  int kind = (int)(arg >> 32);
  if (n <= 0 || n > 100000)
    return ~0ULL;

  push_off();
  uint64 t0 = r_time();
  for (int i = 0; i < n; i++) {
    if (kind == 0)
      sbi_get_spec_version();
    else
      sbi_set_timer(r_time() + 1000000ULL);
  }
  uint64 t1 = r_time();
  pop_off();

  return t1 - t0;
}