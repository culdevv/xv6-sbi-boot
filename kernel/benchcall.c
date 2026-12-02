#include "types.h"
#include "param.h"
#include "riscv.h"
#include "defs.h"
#include "sbi.h"

uint64
bench_ecall(
  uint64 arg) // Đổi tên hàm này khớp 100% với tên weak trong kernel/kinfo.c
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