#include "param.h"
#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "kinfo.h"

// kinfo(what, arg)
// Returns the requested kernel information, or -1 on error.
uint64
sys_kinfo(void)
{
  int what;
  int arg;

  argint(0, &what);
  argint(1, &arg);

  switch (what) {
  case KINFO_NCPU:
    return __atomic_load_n(&harts_online, __ATOMIC_RELAXED);

  case KINFO_HARTTICKS:
    if (arg < 0 || arg >= NCPU)
      return -1;
    return __atomic_load_n(&hart_ticks[arg], __ATOMIC_RELAXED);

  case KINFO_FREEPAGES:
    return kfree_count();

  default:
    return -1;
  }
}
