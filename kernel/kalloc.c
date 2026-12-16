// Physical memory allocator, for user processes,
// kernel stacks, page-table pages,
// and pipe buffers. Allocates whole 4096-byte pages.

#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"
#include "dtb.h"

extern uint64 dtb_pa; // địa chỉ DTB, định nghĩa trong start.c
void freerange(void *pa_start, void *pa_end);

extern char end[]; // first address after kernel.
                   // defined by kernel.ld.

struct run {
  struct run *next;
};

// kmem.lock bảo vệ mọi thao tác truy cập danh sách trang nhớ còn trống (freelist).
// Mọi thao tác thêm hoặc lấy trang khỏi freelist phải giữ khóa này.
struct {
  struct spinlock lock;
  struct run *freelist;
} kmem;

// Khởi tạo bộ cấp phát: đưa vào freelist mọi trang RAM từ cuối kernel (end) đến
// phystop, trừ các trang chứa DTB.
// Bất biến: chạy một lần trên boot hart, sau dtb_apply() (đã đặt phystop và
// boot_dtb_*) và trước khi các hart phụ chạy.
void
kinit()
{
  uint64 lo;
  uint64 hi;
  uint64 dtb_start;
  uint64 dtb_end;

  initlock(&kmem.lock, "kmem");

  lo = PGROUNDUP((uint64)end);
  hi = phystop;

  if (lo >= hi)
    panic("kinit: invalid memory range");

  // Các trang chứa DTB được dành riêng, không được đưa vào freelist.
  // Chỉ giải phóng các vùng RAM nằm trước và sau vùng DTB.
  if (boot_dtb_valid && boot_dtb_info.dtb_size > 0) {
    dtb_start = PGROUNDDOWN(dtb_pa);
    dtb_end = PGROUNDUP(dtb_pa + boot_dtb_info.dtb_size);

    if (dtb_start < hi && dtb_end > lo) {
      if (dtb_start > lo)
        freerange((void *)lo, (void *)dtb_start);

      if (dtb_end < hi)
        freerange((void *)dtb_end, (void *)hi);

      return;
    }
  }

  // DTB không hợp lệ hoặc không giao với vùng cấp phát.
  freerange((void *)lo, (void *)hi);
}

void
freerange(void *pa_start, void *pa_end)
{
  char *p;
  p = (char *)PGROUNDUP((uint64)pa_start);
  for (; p + PGSIZE <= (char *)pa_end; p += PGSIZE)
    kfree(p);
}

// Free the page of physical memory pointed at by pa,
// which normally should have been returned by a
// call to kalloc().  (The exception is when
// initializing the allocator; see kinit above.)
void
kfree(void *pa)
{
  struct run *r;

  if (((uint64)pa % PGSIZE) != 0 || (char *)pa < end || (uint64)pa >= phystop)
    panic("kfree");

  // Fill with junk to catch dangling refs.
  memset(pa, 1, PGSIZE);

  r = (struct run *)pa;
  // Giữ khóa khi đưa trang trở lại freelist.
  acquire(&kmem.lock);
  r->next = kmem.freelist;
  kmem.freelist = r;
  release(&kmem.lock);
}

// Allocate one 4096-byte page of physical memory.
// Returns a pointer that the kernel can use.
// Returns 0 if the memory cannot be allocated.
void *
kalloc(void)
{
  struct run *r;
  // Giữ khóa khi lấy trang khỏi freelist để tránh cấp phát trùng trang.
  acquire(&kmem.lock);
  r = kmem.freelist;
  if (r)
    kmem.freelist = r->next;
  release(&kmem.lock);

  if (r)
    memset((char *)r, 5, PGSIZE); // fill with junk
  return (void *)r;
}

// Return the number of free physical memory pages (kinfo KINFO_FREEPAGES).
// Giữ kmem.lock nên số đếm nhất quán, nhưng chỉ đúng tại thời điểm gọi.
int
kfree_count(void)
{
  int count = 0;
  struct run *r;

  acquire(&kmem.lock);

  for (r = kmem.freelist; r; r = r->next)
    count++;

  release(&kmem.lock);

  return count;
}
