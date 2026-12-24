#include "types.h"
#include "riscv.h"
#include "dtb.h"
#include "defs.h"
#include "memlayout.h"
#include "spinlock.h"

// dtb.c: đọc và kiểm tra Device Tree Blob (DTB) do OpenSBI truyền vào.
//  - dtb_parse():          phân tích DTB, kiểm tra biên và trả về struct dtb_info.
//  - dtb_apply():          gọi từ start() trước main(); đặt phystop, uart0_base và
//                          boot_dtb_info/boot_dtb_valid.
//  - dtb_selftest_init():  sao chép DTB gốc để kiểm thử (gọi từ main() trên boot hart).
//  - dtb_selftest():       cố ý làm hỏng bản sao rồi kiểm tra parser từ chối (xem kinfo.c).

// FDT structure tokens.
#define FDT_MAGIC      0xd00dfeed
#define FDT_BEGIN_NODE 1
#define FDT_END_NODE   2
#define FDT_PROP       3
#define FDT_NOP        4
#define FDT_END        9

#define DTB_MAX_DEPTH 16

// Giới hạn RAM mà kernel chấp nhận từ DTB.
#define RAM_MAX (512UL * 1024 * 1024)
#define RAM_MIN (16UL * 1024 * 1024)

// Khóa bảo vệ bản sao DTB dùng chung trong quá trình kiểm thử.
// Mọi thao tác đọc, sửa tạm và khôi phục dữ liệu dtb_saved
// trong dtb_selftest() đều phải được thực hiện khi đang giữ khóa.
static struct spinlock dtblock;

// Bản sao DTB gốc, dùng để kiểm thử khả năng phát hiện dữ liệu không hợp lệ.
static uchar dtb_saved[DTB_SELFTEST_MAX_SIZE];

// Kích thước thực tế của bản sao DTB.
static uint32 dtb_saved_size;

// Chỉ bằng 1 khi bản sao DTB đã được khởi tạo và có thể sử dụng.
static int dtb_saved_valid;

enum node_kind {
  NODE_OTHER,
  NODE_ROOT,
  NODE_MEMORY,
  NODE_CPUS,
  NODE_CPU,
  NODE_SOC,
  NODE_SERIAL,
};

struct node_context {
  enum node_kind kind;

  // Cell counts declared by this node.
  uint32 address_cells;
  uint32 size_cells;

  // Cell counts inherited from the parent, used for reg.
  uint32 reg_address_cells;
  uint32 reg_size_cells;
};

// Đọc và ghi số 32 bit big-endian (định dạng của FDT), từng byte nên không cần căn lề.
static uint32
read_be32(const uchar *p)
{
  return ((uint32)p[0] << 24) | ((uint32)p[1] << 16) | ((uint32)p[2] << 8) |
         (uint32)p[3];
}

static void
write_be32(uchar *p, uint32 value)
{
  p[0] = (uchar)(value >> 24);
  p[1] = (uchar)(value >> 16);
  p[2] = (uchar)(value >> 8);
  p[3] = (uchar)value;
}

static int
align4(uint32 value, uint32 *result)
{
  if (value > 0xfffffffcU)
    return -1;

  *result = (value + 3) & ~3U;
  return 0;
}

static int
name_equal(const uchar *name, uint32 len, const char *expected)
{
  uint32 i = 0;

  while (expected[i] != '\0') {
    if (i >= len || name[i] != (uchar)expected[i])
      return 0;
    i++;
  }

  return i == len;
}

static int
name_starts_with(const uchar *name, uint32 len, const char *prefix)
{
  uint32 i = 0;

  while (prefix[i] != '\0') {
    if (i >= len || name[i] != (uchar)prefix[i])
      return 0;
    i++;
  }

  return 1;
}

static int
read_cells(const uchar *data, uint32 count, uint64 *value)
{
  uint64 result = 0;

  if (count == 0 || count > 2)
    return -1;

  for (uint32 i = 0; i < count; i++)
    result = (result << 32) | read_be32(data + i * 4);

  *value = result;
  return 0;
}

static int
find_string(const uchar *strings, uint32 strings_size, uint32 nameoff,
            const uchar **name, uint32 *name_len)
{
  uint32 i;

  if (nameoff >= strings_size)
    return -1;

  for (i = nameoff; i < strings_size; i++) {
    if (strings[i] == '\0')
      break;
  }

  if (i == strings_size)
    return -1;

  *name = strings + nameoff;
  *name_len = i - nameoff;
  return 0;
}

// Phân tích DTB tại địa chỉ dtb_addr, ghi kết quả vào *info.
// Trả về 0 nếu hợp lệ và có đủ RAM, timebase, UART, ít nhất một hart; trả về -1
// nếu DTB sai định dạng hoặc thiếu thông tin. Mọi offset và độ dài đều được kiểm tra
// biên trước khi đọc, nên có thể dùng cho cả bản sao đã bị cố ý làm hỏng.
int
dtb_parse(uint64 dtb_addr, struct dtb_info *info)
{
  const uchar *base = (const uchar *)dtb_addr;
  const uchar *structure;
  const uchar *strings;
  uint32 total_size;
  uint32 struct_offset;
  uint32 strings_offset;
  uint32 struct_size;
  uint32 strings_size;
  uint32 pos = 0;
  int depth = 0;
  int saw_root = 0;
  int saw_end = 0;
  int have_memory = 0;
  int have_timebase = 0;
  int have_uart = 0;

  struct node_context stack[DTB_MAX_DEPTH];

  if (dtb_addr == 0 || info == 0)
    return -1;

  // Validate FDT header.
  if (read_be32(base) != FDT_MAGIC)
    return -1;

  total_size = read_be32(base + 4);
  struct_offset = read_be32(base + 8);
  strings_offset = read_be32(base + 12);
  strings_size = read_be32(base + 32);
  struct_size = read_be32(base + 36);

  if (total_size < 40)
    return -1;

  if (struct_offset > total_size || struct_size > total_size - struct_offset)
    return -1;

  if (strings_offset > total_size || strings_size > total_size - strings_offset)
    return -1;

  if ((struct_offset & 3) != 0)
    return -1;

  structure = base + struct_offset;
  strings = base + strings_offset;

  // Clear output.
  memset(info, 0, sizeof(*info));
  info->dtb_size = total_size;

  // Parse structure block.
  while (pos <= struct_size && struct_size - pos >= 4) {
    uint32 token = read_be32(structure + pos);
    pos += 4;

    if (token == FDT_BEGIN_NODE) {
      uint32 name_start = pos;
      uint32 name_len;
      const uchar *name;
      struct node_context node;

      while (pos < struct_size && structure[pos] != '\0')
        pos++;

      if (pos >= struct_size)
        return -1;

      name = structure + name_start;
      name_len = pos - name_start;

      pos++;
      if (align4(pos, &pos) < 0)
        return -1;
      if (pos > struct_size)
        return -1;

      if (depth >= DTB_MAX_DEPTH)
        return -1;

      node.kind = NODE_OTHER;
      node.address_cells = 2;
      node.size_cells = 1;
      node.reg_address_cells = 2;
      node.reg_size_cells = 1;

      if (depth == 0) {
        if (saw_root || name_len != 0)
          return -1;

        node.kind = NODE_ROOT;
        saw_root = 1;
      } else {
        struct node_context *parent = &stack[depth - 1];

        node.address_cells = parent->address_cells;
        node.size_cells = parent->size_cells;
        node.reg_address_cells = parent->address_cells;
        node.reg_size_cells = parent->size_cells;

        if (parent->kind == NODE_ROOT) {
          if (name_starts_with(name, name_len, "memory@"))
            node.kind = NODE_MEMORY;
          else if (name_equal(name, name_len, "cpus"))
            node.kind = NODE_CPUS;
          else if (name_equal(name, name_len, "soc"))
            node.kind = NODE_SOC;
        } else if (parent->kind == NODE_CPUS) {
          if (name_starts_with(name, name_len, "cpu@"))
            node.kind = NODE_CPU;
        } else if (parent->kind == NODE_SOC) {
          if (name_starts_with(name, name_len, "serial@"))
            node.kind = NODE_SERIAL;
        }
      }

      stack[depth++] = node;
    } else if (token == FDT_END_NODE) {
      if (depth <= 0)
        return -1;

      depth--;
    } else if (token == FDT_PROP) {
      uint32 len;
      uint32 nameoff;
      uint32 data_pos;
      uint32 next_pos;
      const uchar *prop_name;
      uint32 prop_name_len;
      const uchar *data;
      struct node_context *node;

      if (depth <= 0 || struct_size - pos < 8)
        return -1;

      len = read_be32(structure + pos);
      nameoff = read_be32(structure + pos + 4);
      pos += 8;

      data_pos = pos;

      if (len > struct_size - data_pos)
        return -1;

      if (data_pos > 0xfffffffcU || len > 0xfffffffcU - data_pos)
        return -1;

      if (align4(data_pos + len, &next_pos) < 0 ||
          next_pos > struct_size)
        return -1;

      if (find_string(strings, strings_size, nameoff, &prop_name,
                      &prop_name_len) < 0)
        return -1;

      data = structure + data_pos;
      node = &stack[depth - 1];

      if (name_equal(prop_name, prop_name_len, "#address-cells")) {
        if (len != 4)
          return -1;

        // Lưu số cell của node; giới hạn 64 bit chỉ áp dụng
        // khi thực sự đọc reg của RAM, CPU hoặc UART.
        node->address_cells = read_be32(data);
      } else if (name_equal(prop_name, prop_name_len, "#size-cells")) {
        if (len != 4)
          return -1;

        node->size_cells = read_be32(data);
        if (node->size_cells > 2)
          return -1;
      } else if (node->kind == NODE_MEMORY &&
                 name_equal(prop_name, prop_name_len, "reg")) {
        uint32 cells = node->reg_address_cells + node->reg_size_cells;
        uint64 base_addr;
        uint64 size;

        if (cells == 0 || len < cells * 4)
          return -1;

        if (read_cells(data, node->reg_address_cells, &base_addr) < 0 ||
            read_cells(data + node->reg_address_cells * 4, node->reg_size_cells,
                       &size) < 0)
          return -1;

        info->ram_base = base_addr;
        info->ram_size = size;
        have_memory = 1;
      } else if (node->kind == NODE_CPUS &&
                 name_equal(prop_name, prop_name_len, "timebase-frequency")) {
        if (len != 4)
          return -1;

        info->timebase_frequency = read_be32(data);
        have_timebase = 1;
      } else if (node->kind == NODE_CPU &&
                 name_equal(prop_name, prop_name_len, "reg")) {
        uint64 hartid;

        if (node->reg_address_cells == 0 || len < node->reg_address_cells * 4)
          return -1;

        if (read_cells(data, node->reg_address_cells, &hartid) < 0)
          return -1;

        if (info->hart_count >= DTB_MAX_HARTS)
          return -1;

        info->hart_ids[info->hart_count++] = hartid;
      } else if (node->kind == NODE_SERIAL &&
                 name_equal(prop_name, prop_name_len, "reg")) {
        uint64 uart;

        if (node->reg_address_cells == 0 || len < node->reg_address_cells * 4)
          return -1;

        if (read_cells(data, node->reg_address_cells, &uart) < 0)
          return -1;

        info->uart_base = uart;
        have_uart = 1;
      }

      pos = next_pos;
    } else if (token == FDT_NOP) {
      continue;
    } else if (token == FDT_END) {
      if (depth != 0)
        return -1;

      saw_end = 1;
      break;
    } else {
      return -1;
    }
  }

  if (!saw_root || !saw_end || !have_memory || !have_timebase || !have_uart ||
      info->hart_count == 0)
    return -1;

  // Save root cell configuration.
  info->address_cells = stack[0].address_cells;
  info->size_cells = stack[0].size_cells;

  return 0;
}

// Khởi tạo khóa và tạo bản sao DTB phục vụ kiểm thử.
// Hàm này được gọi trong quá trình khởi tạo của boot hart,
// trước khi các hart phụ được phép tiếp tục chạy.
void
dtb_selftest_init(uint64 dtb_addr)
{
  initlock(&dtblock, "dtblock");

  // Mặc định bản sao chưa hợp lệ cho đến khi sao chép thành công.
  dtb_saved_valid = 0;
  dtb_saved_size = 0;
  if (!boot_dtb_valid || dtb_addr == 0)
    return;

  if (boot_dtb_info.dtb_size < 40 ||
      boot_dtb_info.dtb_size > DTB_SELFTEST_MAX_SIZE) {
    printk("[DTB] selftest disabled: dtb_size=%lu exceeds max=%d\n",
           boot_dtb_info.dtb_size, DTB_SELFTEST_MAX_SIZE);
    return;
  }

  // Sao chép DTB gốc vào vùng nhớ riêng để không làm thay đổi DTB ban đầu.
  dtb_saved_size = (uint32)boot_dtb_info.dtb_size;
  memmove(dtb_saved, (const void *)dtb_addr, dtb_saved_size);

  // Bảo đảm dữ liệu bản sao được ghi xong trước khi đánh dấu hợp lệ.
  __sync_synchronize();
  dtb_saved_valid = 1;
}

// Kiểm thử DTB bằng cách cố ý sửa tạm bản sao dùng chung.
// dtblock bảo đảm các hart không thể đồng thời sửa cùng một bản sao.
//
// op 10: làm hỏng magic.   op 11: totalsize nhỏ hơn header.
// op 12: structure block nằm ngoài DTB.   op 13: cắt đôi structure block.
// op 14: DTB nguyên vẹn (phải được chấp nhận).
//
// Giá trị trả về: 1 nếu parser TỪ CHỐI DTB, 0 nếu parser CHẤP NHẬN.
// Vì vậy op 10 đến 13 đạt khi trả về 1, op 14 đạt khi trả về 0.
// Trả về -2 nếu chưa có bản sao DTB, -1 nếu op không hợp lệ.
int
dtb_selftest(int op)
{
  struct dtb_info info;
  uint32 old_value;
  uchar old_byte;
  int ret;

  // Giữ khóa trong toàn bộ quá trình sửa tạm, phân tích và khôi phục DTB.
  acquire(&dtblock);

  if (!dtb_saved_valid) {
    release(&dtblock);
    return -2;
  }

  // Mỗi phép thử phải khôi phục dữ liệu gốc trước khi nhả khóa.
  switch (op) {
  case 10:
    // Corrupt FDT magic.
    old_byte = dtb_saved[0];
    dtb_saved[0] ^= 0xff;
    ret = dtb_parse((uint64)dtb_saved, &info);
    dtb_saved[0] = old_byte;
    break;

  case 11:
    // Make totalsize smaller than the FDT header.
    old_value = read_be32(dtb_saved + 4);
    write_be32(dtb_saved + 4, 20);
    ret = dtb_parse((uint64)dtb_saved, &info);
    write_be32(dtb_saved + 4, old_value);
    break;

  case 12:
    // Move structure block outside the DTB.
    old_value = read_be32(dtb_saved + 8);
    write_be32(dtb_saved + 8, dtb_saved_size);
    ret = dtb_parse((uint64)dtb_saved, &info);
    write_be32(dtb_saved + 8, old_value);
    break;

  case 13:
    // Truncate structure block halfway.
    old_value = read_be32(dtb_saved + 36);
    write_be32(dtb_saved + 36, old_value / 2);
    ret = dtb_parse((uint64)dtb_saved, &info);
    write_be32(dtb_saved + 36, old_value);
    break;

  case 14:
    // Original, unmodified DTB must be accepted.
    ret = dtb_parse((uint64)dtb_saved, &info);
    release(&dtblock);
    return ret == 0 ? 0 : 1;

  default:
    release(&dtblock);
    return -1;
  }

  release(&dtblock);
  return ret < 0 ? 1 : 0;
}

// Giới hạn trên của RAM vật lý mà kernel dùng, và địa chỉ UART đang dùng.
// Ghi: dtb_apply(), gọi từ start() trên boot hart, một lần, trước main().
// Đọc: kinit() và kfree() (kalloc.c), kvmmake() (vm.c), uart.c.
// Đồng bộ: không cần khóa vì chỉ ghi khi chưa có hart phụ nào chạy; sau đó chỉ đọc.
uint64 phystop = PHYSTOP_DEFAULT;
uint64 uart0_base = UART0;

// Áp dụng cấu hình RAM và UART lấy từ DTB; nếu DTB không hợp lệ thì giữ giá trị mặc định.
// Bất biến: chạy trước kinit() và kvminit(); chưa có printk nên không in được lỗi.
void
dtb_apply(uint64 dtb_addr)
{
  struct dtb_info info;
  uint64 ram_end;

  // Luôn bắt đầu bằng cấu hình mặc định.
  phystop = PHYSTOP_DEFAULT;
  uart0_base = UART0;
  boot_dtb_valid = 0;
  memset(&boot_dtb_info, 0, sizeof(boot_dtb_info));

  if (dtb_parse(dtb_addr, &info) < 0)
    return;

  // Kiểm tra RAM base và kích thước tối thiểu.
  if (info.ram_base != RAMBASE || info.ram_size < RAM_MIN)
    return;

  // Kiểm tra phép cộng không bị tràn số.
  if (info.ram_size > ~0UL - info.ram_base)
    return;

  ram_end = info.ram_base + info.ram_size;

  // Toàn bộ DTB phải nằm trong RAM.
  if (info.dtb_size == 0 || dtb_addr < info.ram_base || dtb_addr >= ram_end ||
      info.dtb_size > ram_end - dtb_addr)
    return;

  // Giới hạn RAM kernel sử dụng tối đa 512 MiB.
  phystop = ram_end;
  if (phystop > RAMBASE + RAM_MAX)
    phystop = RAMBASE + RAM_MAX;

  // Chỉ chấp nhận UART có địa chỉ căn hàng trang.
  if (info.uart_base != 0 && (info.uart_base % PGSIZE) == 0)
    uart0_base = info.uart_base;

  boot_dtb_info = info;
  boot_dtb_valid = 1;
}
