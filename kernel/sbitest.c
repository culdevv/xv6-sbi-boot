// sbitest.c: các phép thử SBI chạy trong kernel, gọi từ user qua
// kinfo(KINFO_SBITEST, op); user/sbitest.c in kết quả. Các phép thử không làm đổi
// trạng thái hart (op 6 và 8 chỉ kiểm tra mã lỗi trả về).
#include "types.h"
#include "param.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"
#include "sbi.h"

extern void _secondary_entry(void);

// op 1..4: probe TIME, HSM, SRST, console cũ (EID 1)
// op 5: EID không tồn tại -> mã lỗi
// op 6: hart_start hartid không tồn tại -> mã lỗi
// op 7: trạng thái của hart đang chạy (0 = STARTED)
// op 8: hart_start chính hart đang chạy -> mã lỗi
uint64
sbitest(uint64 op)
{
  struct sbiret r;
  int me;

  // Đọc hartid khi tắt ngắt để tiến trình không bị chuyển sang hart khác.
  push_off();
  me = cpuid();
  pop_off();

  switch (op) {
  case 1:
    return sbi_probe_extension(SBI_EXT_TIME);
  case 2:
    return sbi_probe_extension(SBI_EXT_HSM);
  case 3:
    return sbi_probe_extension(SBI_EXT_SRST);
  case 4:
    return sbi_probe_extension(1);
  case 5:
    r = sbi_ecall(0x0A000000, 0, 0, 0, 0, 0, 0, 0);
    return r.error;
  case 6:
    r = sbi_hart_start(99, (uint64)_secondary_entry, 0);
    return r.error;
  case 7:
    r = sbi_hart_get_status(me);
    return r.value;
  case 8:
    r = sbi_hart_start(me, (uint64)_secondary_entry, 0);
    return r.error;
  }
  // op không hợp lệ.
  return (uint64)-100;
}
