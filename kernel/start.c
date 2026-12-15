#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "defs.h"

void main();

// entry.S cần một ngăn xếp 4096 byte cho mỗi hart.
__attribute__((aligned(16))) char stack0[4096 * NCPU];

// Địa chỉ vật lý của DTB do OpenSBI truyền qua a1.
// Ghi: start() trên boot hart, một lần, trước main().
// Đọc: main() (dtb_selftest_init, thông báo lỗi) và kinit() (kalloc.c, loại các trang DTB).
// Đồng bộ: không cần khóa vì chỉ ghi khi chưa có hart phụ nào chạy.
uint64 dtb_pa;

// OpenSBI vào S-mode với a0 = hartid, a1 = địa chỉ DTB (entry.S chuyển thành tham số).
// Bất biến: dtb_apply() phải chạy trước main(), tức trước kinit() và kvminit(),
// vì nó đặt phystop, uart0_base và boot_dtb_info mà bộ cấp phát trang, bảng trang nhân
// và kinit() sẽ dùng.
void
start(uint64 hartid, uint64 dtb)
{
  w_tp(hartid);
  dtb_pa = dtb;

  // Áp dụng cấu hình RAM và UART từ DTB trước khi main() khởi động.
  dtb_apply(dtb);

  main();
}
