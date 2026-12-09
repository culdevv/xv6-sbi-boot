#ifndef XV6_DTB_H
#define XV6_DTB_H

#include "types.h"

#define DTB_MAX_HARTS 8
#define DTB_SELFTEST_MAX_SIZE 16384

struct dtb_info {
  uint64 ram_base;
  uint64 ram_size;
  uint64 timebase_frequency;
  uint64 uart_base;

  uint32 hart_count;
  uint64 hart_ids[DTB_MAX_HARTS];

  uint32 address_cells;
  uint32 size_cells;

  uint64 dtb_size;
};

int dtb_parse(uint64 dtb_addr, struct dtb_info *info);
void dtb_selftest_init(uint64 dtb_addr);
int dtb_selftest(int op);
/* DTB information parsed during boot. */
extern struct dtb_info boot_dtb_info;
extern int boot_dtb_valid;

#endif
