#ifndef XV6_DTB_H
#define XV6_DTB_H

#include "types.h"

// Số hart tối đa dtb_parse() chấp nhận; DTB khai báo nhiều hơn sẽ bị từ chối.
#define DTB_MAX_HARTS 8

// Kích thước tối đa của bản sao DTB dùng cho kiểm thử (dtb_selftest).
#define DTB_SELFTEST_MAX_SIZE 65536

// Thông tin lấy từ DTB.
struct dtb_info {
  uint64 ram_base;
  uint64 ram_size;
  uint64 timebase_frequency; // Hz
  uint64 uart_base;

  uint32 hart_count;
  uint64 hart_ids[DTB_MAX_HARTS];

  uint32 address_cells; // #address-cells và #size-cells của node gốc
  uint32 size_cells;

  uint64 dtb_size; // totalsize trong header FDT, tính bằng byte
};

int dtb_parse(uint64 dtb_addr, struct dtb_info *info);
void dtb_selftest_init(uint64 dtb_addr);
int dtb_selftest(int op);

// Thông tin DTB phân tích lúc boot (ghi bởi dtb_apply(); người đọc xem main.c).
extern struct dtb_info boot_dtb_info;
extern int boot_dtb_valid;

#endif
