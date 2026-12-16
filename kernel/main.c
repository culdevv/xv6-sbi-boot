// main.c: đường boot sau khi OpenSBI chuyển điều khiển sang S-mode.
// Luồng: entry.S -> start() (start.c) -> main() trên boot hart
//        -> start_secondary_harts() -> (entry.S) -> secondary_start() -> scheduler().
// Boot hart do OpenSBI chọn nên không cố định là hart 0 (thực tế đã gặp boot hart = 3).
#include "types.h"     // Khai báo kiểu uint64
#include "param.h"     // Khai báo hằng số NCPU
#include "memlayout.h"
#include "riscv.h"
#include "defs.h"
#include "sbi.h"       // Khai báo sbi_hart_start (phải nằm dưới types.h)
#include "dtb.h"

// Điểm vào của hart phụ (entry.S), được truyền cho SBI HSM làm địa chỉ bắt đầu.
extern void _secondary_entry(void);

// Địa chỉ vật lý của DTB, định nghĩa và ghi trong start.c.
extern uint64 dtb_pa;

// Kết quả phân tích DTB, dùng để in thông tin boot, lấy danh sách hart và loại
// các trang chứa DTB khỏi bộ cấp phát.
// Ghi: dtb_apply() (dtb.c), gọi từ start() trên boot hart, một lần, trước main().
// Đọc: main(), start_secondary_harts(), dtb_selftest_init(), kinit() (kalloc.c)
//      và sys_kinfo() (kinfo.c).
// Đồng bộ: không cần khóa vì chỉ ghi một lần trước khi có hart phụ hay tiến trình
// người dùng; sau đó chỉ đọc.
struct dtb_info boot_dtb_info;
int boot_dtb_valid;

// started chỉ được công bố sau khi khởi tạo tài nguyên chung hoàn tất.
// Các hart còn lại phải chờ started bằng acquire trước khi sử dụng tài nguyên chung.
static volatile int started = 0;

// Cờ bảo đảm chỉ một hart được chọn để khởi tạo hệ thống.
// Ghi: __sync_lock_test_and_set trong main(); hart đầu tiên thắng, các hart khác (nếu có) thua.
static volatile int boot_hart_done = 0;

// Số hart đã hoàn thành phần khởi tạo và đi vào hoạt động.
// Ghi: __atomic_add_fetch (relaxed) trong main() và secondary_start(), mỗi hart một lần.
// Đọc: kinfo() để thống kê, nên relaxed là đủ, không cần khóa.
volatile int harts_online = 0;

// Khởi động một hart phụ bằng SBI HSM.
// Bất biến: chỉ boot hart gọi hàm này, và chỉ sau khi `started` đã được công bố,
// nên hart phụ khi chạy secondary_start() luôn thấy tài nguyên chung đã sẵn sàng.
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
    printk("hart %lu: get_status error %d\n", hartid, (int)status.error);
    return;
  }

  if (status.value == SBI_HSM_STATE_STARTED) {
    printk("hart %lu is already started\n", hartid);
    return;
  }

  if (status.value != SBI_HSM_STATE_STOPPED) {
    printk("hart %lu is not stopped, state=%d\n", hartid, (int)status.value);
    return;
  }

  // Mọi thao tác ghi trước đó phải hiển thị với hart được đánh thức.
  __sync_synchronize();
  struct sbiret ret = sbi_hart_start(hartid, (uint64)_secondary_entry, 0);

  if (ret.error == SBI_SUCCESS) {
    printk("hart %lu start request succeeded\n", hartid);
  } else if (ret.error == SBI_ERR_ALREADY_AVAILABLE ||
             ret.error == SBI_ERR_ALREADY_STARTED) {
    printk("hart %lu already available or started\n", hartid);
  } else {
    printk("hart %lu start failed, error=%d\n", hartid, (int)ret.error);
  }
}

// Khởi động các hart phụ bằng SBI HSM, ưu tiên danh sách hart lấy từ DTB.
// DTB lỗi thì quét hartid từ 0 đến NCPU-1 (fallback).
// Bất biến: boot hart có thể là bất kỳ hart nào, nên start_one_hart() bỏ qua boot_id.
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

// Boot hart: khởi tạo tài nguyên dùng chung, công bố `started`, rồi đánh thức các hart phụ.
// Bất biến: __sync_lock_test_and_set(&boot_hart_done) chỉ cho đúng một hart vào nhánh
// khởi tạo. Hart khác (nếu có) chờ `started` bằng acquire rồi chỉ khởi tạo phần riêng
// của hart (phòng thủ; thông thường hart phụ vào qua secondary_start()).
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

    // Khởi tạo tài nguyên dùng chung.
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

    // Khởi động các hart phụ.
    start_secondary_harts();
  } else {
    // Acquire bảo đảm hart này chỉ tiếp tục sau khi thấy khởi tạo chung hoàn tất.
    while (__atomic_load_n(&started, __ATOMIC_ACQUIRE) == 0)
      ;

    printk("hart %d starting\n", cpuid());

    // Khởi tạo riêng cho hart này.
    kvminithart();
    trapinithart();
    plicinithart();
    __atomic_add_fetch(&harts_online, 1, __ATOMIC_RELAXED);
  }

  scheduler();
}

// Điểm vào C của hart phụ (được gọi từ entry.S); hartid do SBI HSM truyền vào.
// Bất biến: phải đặt tp = hartid trước mọi lời gọi cpuid(), và phải chờ `started`
// (acquire) trước khi dùng tài nguyên chung.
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
