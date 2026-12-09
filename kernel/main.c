/* gốc
#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "defs.h"

volatile static int started = 0;

// start() jumps here in supervisor mode on all CPUs.
void
main()
{
  if (cpuid() == 0) {
    consoleinit();
    printkinit();
    printk("\n");
    printk("xv6 kernel is booting\n");
    printk("\n");
    kinit();            // physical page allocator
    kvminit();          // create kernel page table
    kvminithart();      // turn on paging
    procinit();         // process table
    trapinit();         // trap vectors
    trapinithart();     // install kernel trap vector
    plicinit();         // set up interrupt controller
    plicinithart();     // ask PLIC for device interrupts
    binit();            // buffer cache
    iinit();            // inode table
    fileinit();         // file table
    virtio_disk_init(); // emulated hard disk
    userinit();         // first user process

    __atomic_store_n(&started, 1, __ATOMIC_RELEASE);
  }

  else {
    while (__atomic_load_n(&started, __ATOMIC_ACQUIRE) == 0)
      ;

    printk("hart %d starting\n", cpuid());
    kvminithart();  // turn on paging
    trapinithart(); // install kernel trap vector
    plicinithart(); // ask PLIC for device interrupts
  }

  printk("[BOOT] Before scheduler, hart=%d\n", cpuid()); //test
  scheduler();
  printk("[BOOT] Scheduler returned, hart=%d\n", cpuid()); //test
}

*/

//test 14-11 lan 2 T4-B2
#include "types.h" // Khai báo kiểu uint64
#include "param.h" // Khai báo hằng số NCPU
#include "memlayout.h"
#include "riscv.h"
#include "defs.h"
#include "sbi.h" // Khai báo sbi_hart_start (phải nằm dưới types.h)
#include "dtb.h"

extern void _secondary_entry(void);

extern uint64 dtb_pa;
struct dtb_info boot_dtb_info;
int boot_dtb_valid;

// started chỉ được công bố sau khi khởi tạo tài nguyên chung hoàn tất.
// Các hart còn lại phải chờ started bằng acquire trước khi sử dụng tài nguyên chung.
static volatile int started = 0;

// Cờ bảo đảm chỉ một hart được chọn để khởi tạo hệ thống.
static volatile int boot_hart_done = 0;

// Số hart đã hoàn thành phần khởi tạo và đi vào hoạt động.
volatile int harts_online = 0;


// Khoi dong mot hart phu bang SBI HSM.
static void
start_one_hart(uint64 hartid, int boot_id)
{
  if (hartid >= NCPU) {
    printk("hart %lu skipped: no kernel stack\n", hartid);
    return;
  }

  if (hartid == (uint64)boot_id)
    return;

  struct sbiret status = sbi_hart_get_status(hartid);

  if (status.error != SBI_SUCCESS) {
    printk("hart %lu: get_status error %d\n",
           hartid, (int)status.error);
    return;
  }

  if (status.value == SBI_HSM_STATE_STARTED) {
    printk("hart %lu is already started\n", hartid);
    return;
  }

  if (status.value != SBI_HSM_STATE_STOPPED) {
    printk("hart %lu is not stopped, state=%d\n",
           hartid, (int)status.value);
    return;
  }

  __sync_synchronize();
  struct sbiret ret =
      sbi_hart_start(hartid, (uint64)_secondary_entry, 0);

  if (ret.error == SBI_SUCCESS) {
    printk("hart %lu start request succeeded\n", hartid);
  } else if (ret.error == SBI_ERR_ALREADY_AVAILABLE ||
             ret.error == SBI_ERR_ALREADY_STARTED) {
    printk("hart %lu already available or started\n", hartid);
  } else {
    printk("hart %lu start failed, error=%d\n",
           hartid, (int)ret.error);
  }
}
// Khoi dong cac hart phu bang SBI HSM.
// Khoi dong cac hart phu theo danh sach DTB, fallback neu DTB loi.
static void
start_secondary_harts(void)
{
  int boot_id = cpuid();

  if (!sbi_probe_extension(SBI_EXT_HSM)) {
    printk("HSM extension is not supported\n");
    return;
  }

  if (boot_dtb_valid && boot_dtb_info.hart_count > 0) {
    printk("[HSM] Starting harts from DTB list\n");

    for (uint32 k = 0; k < boot_dtb_info.hart_count; k++) {
      uint64 hartid = boot_dtb_info.hart_ids[k];
      start_one_hart(hartid, boot_id);
    }
  } else {
    printk("[HSM] DTB unavailable, using fallback hart list\n");

    for (uint64 hartid = 0; hartid < NCPU; hartid++) {
      start_one_hart(hartid, boot_id);
    }
  }
}

// Boot hart: khoi tao tai nguyen dung chung va danh thuc cac hart phu.

void
main()
{
  // Phép trao đổi nguyên tử bảo đảm chỉ một hart nhận quyền khởi tạo tài nguyên chung.
  if (__sync_lock_test_and_set(&boot_hart_done, 1) == 0) {
    consoleinit();
    printkinit();
    dtb_selftest_init(dtb_pa);


    if (boot_dtb_valid) {
      printk("[DTB] RAM base=0x%lx size=0x%lx\n", boot_dtb_info.ram_base,
             boot_dtb_info.ram_size);
      printk("[DTB] timebase-frequency=%lu Hz\n",
             boot_dtb_info.timebase_frequency);
      printk("[DTB] UART base=0x%lx\n", boot_dtb_info.uart_base);
      printk("[DTB] root address-cells=%u size-cells=%u\n",
             boot_dtb_info.address_cells, boot_dtb_info.size_cells);

      printk("[DTB] hart count=%u IDs:", boot_dtb_info.hart_count);
      for (uint32 i = 0; i < boot_dtb_info.hart_count; i++)
        printk(" %lu", boot_dtb_info.hart_ids[i]);
      printk("\n");
    } else {
      printk("[DTB] parse failed, dtb_pa=0x%lx\n", dtb_pa);
    }

    printk("\n");
    printk("xv6 kernel is booting\n");
    printk("\n");

    // Khoi tao tai nguyen dung chung.
    kinit();
    kvminit();
    kvminithart();
    procinit();
    trapinit();
    trapinithart();
    plicinit();
    plicinithart();
    binit();
    iinit();
    fileinit();
    virtio_disk_init();
    userinit();
    __atomic_add_fetch(&harts_online, 1, __ATOMIC_RELAXED);

    // Release công bố kết quả khởi tạo để các hart khác nhìn thấy
    // đầy đủ tài nguyên chung thông qua thao tác acquire tương ứng.
    __atomic_store_n(&started, 1, __ATOMIC_RELEASE);

    printk("boot hart %d initialized\n", cpuid());
    printk("hart %d starting\n", cpuid());

    // Khoi dong cac hart phu.
    start_secondary_harts();
  } else {
    // Acquire bảo đảm hart này chỉ tiếp tục sau khi thấy khởi tạo chung hoàn tất.
    while (__atomic_load_n(&started, __ATOMIC_ACQUIRE) == 0)
      ;

    printk("hart %d starting\n", cpuid());

    // Khoi tao rieng cho hart nay.
    kvminithart();
    trapinithart();
    plicinithart();
    __atomic_add_fetch(&harts_online, 1, __ATOMIC_RELAXED);
  }

  scheduler();
}

void
secondary_start(uint64 hartid)
{
  w_tp(hartid);

  // Chờ boot hart công bố hoàn tất khởi tạo trước khi sử dụng tài nguyên chung.
  // Acquire bảo đảm các thao tác khởi tạo trước release được nhìn thấy tại đây.
  while (__atomic_load_n(&started, __ATOMIC_ACQUIRE) == 0)
    ;

  kvminithart();
  trapinithart();
  plicinithart();
  __atomic_add_fetch(&harts_online, 1, __ATOMIC_RELAXED);

  printk("hart %d starting\n", cpuid());

  scheduler();
}
