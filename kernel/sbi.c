#include "types.h"
#include "riscv.h"
#include "sbi.h"

/*
 * Giả định khi boot (SBI), do Vũ Đình Lực viết:
 * 1. OpenSBI chạy ở M-mode làm firmware.
 * 2. Kernel xv6 được nạp tại 0x80200000.
 * 3. OpenSBI chuyển điều khiển cho kernel ở S-mode.
 * 4. OpenSBI truyền hartid trong a0 và địa chỉ DTB trong a1.
 */

// Generic SBI call
// a7 = EID, a6 = FID, a0-a5 = arguments
// Return: a0 = error, a1 = value
struct sbiret
sbi_ecall(long eid, long fid, long a0, long a1, long a2, long a3, long a4,
          long a5)
{
  register long r0 asm("a0") = a0;
  register long r1 asm("a1") = a1;
  register long r2 asm("a2") = a2;
  register long r3 asm("a3") = a3;
  register long r4 asm("a4") = a4;
  register long r5 asm("a5") = a5;
  register long r6 asm("a6") = fid;
  register long r7 asm("a7") = eid;

  asm volatile("ecall"
               : "+r"(r0), "+r"(r1)
               : "r"(r2), "r"(r3), "r"(r4), "r"(r5), "r"(r6), "r"(r7)
               : "memory");

  struct sbiret ret = {
    .error = r0,
    .value = r1,
  };

  return ret;
}

// Legacy Console Putchar
// Output one character through OpenSBI.
void
sbi_putchar(int c)
{
  sbi_ecall(SBI_EXT_LEGACY_CONSOLE_PUTCHAR, 0, (long)c, 0, 0, 0, 0, 0);
}

// Ghi len byte qua DBCN (SBI Debug Console). Nếu OpenSBI không hỗ trợ DBCN thì lùi về
// Legacy putchar từng ký tự. Trả về số byte đã ghi, hoặc mã lỗi SBI (số âm).
long
sbi_console_write(const char *buf, unsigned long len)
{
  // Trong xv6 kernel identity-mapped, địa chỉ ảo kernel = địa chỉ vật lý
  unsigned long pa = (unsigned long)buf;
  struct sbiret ret =
    sbi_ecall(SBI_EXT_DBCN, SBI_EXT_DBCN_CONSOLE_WRITE, len, pa, 0, 0, 0, 0);
  if (ret.error == SBI_ERR_NOT_SUPPORTED) {
    for (unsigned long i = 0; i < len; i++) {
      sbi_putchar(buf[i]);
    }
    return len;
  }
  return ret.error < 0 ? ret.error : ret.value;
}

// Legacy Console Getchar
// Return received character, or -1 if no character is available.
int
sbi_getchar(void)
{
  struct sbiret ret;

  ret = sbi_ecall(SBI_EXT_LEGACY_CONSOLE_GETCHAR, 0, 0, 0, 0, 0, 0, 0);

  return (int)ret.error;
}

// SBI TIME Extension
// Set the next supervisor timer interrupt using an absolute time value.
// Dùng bởi bộ xử lý ngắt timer (trap.c) và benchcall.c.
void
sbi_set_timer(unsigned long stime_value)
{
  sbi_ecall(SBI_EXT_TIME,           // a7 = EID
            SBI_EXT_TIME_SET_TIMER, // a6 = FID
            (long)stime_value,      // a0 = stime_value
            0, 0, 0, 0, 0);
}

// SBI System Reset (shutdown)
// Dùng bởi lệnh halt (sysproc.c).
void
sbi_shutdown(void)
{
  struct sbiret ret;

  ret = sbi_ecall(SBI_EXT_SRST, SBI_EXT_SRST_SYS_RESET, SBI_SRST_TYPE_SHUTDOWN,
                  SBI_SRST_REASON_NONE, 0, 0, 0, 0);

  if (ret.error == SBI_ERR_NOT_SUPPORTED) {
    sbi_ecall(SBI_EXT_LEGACY_SHUTDOWN, 0, 0, 0, 0, 0, 0, 0);
  }

  for (;;) {
    asm volatile("wfi");
  }
}

// HSM Hart Start
// Dùng bởi start_one_hart() (main.c) và sbitest.c.
struct sbiret
sbi_hart_start(unsigned long hartid, unsigned long start_addr,
               unsigned long opaque)
{
  return sbi_ecall(SBI_EXT_HSM, SBI_EXT_HSM_HART_START, (long)hartid,
                   (long)start_addr, (long)opaque, 0, 0, 0);
}

// HSM Hart Get Status
// Dùng bởi start_one_hart() (main.c) và sbitest.c.
struct sbiret
sbi_hart_get_status(unsigned long hartid)
{
  return sbi_ecall(SBI_EXT_HSM, SBI_EXT_HSM_HART_GET_STATUS, (long)hartid, 0, 0,
                   0, 0, 0);
}

// SBI Base Extension Probe
// Check whether an SBI extension is supported by OpenSBI.
int
sbi_probe_extension(long ext_id)
{
  struct sbiret ret;

  ret = sbi_ecall(SBI_EXT_BASE, SBI_EXT_BASE_PROBE_EXT, ext_id, 0, 0, 0, 0, 0);

  if (ret.error != SBI_SUCCESS)
    return 0;

  return ret.value != 0;
}

// SBI Base Extension: lấy phiên bản đặc tả SBI (EID 0x10 = BASE, FID 0 = GET_SPEC_VERSION).
// Trả về mã lỗi nếu có lỗi, ngược lại trả về phiên bản.
long
sbi_get_spec_version(void)
{
  struct sbiret r = sbi_ecall(0x10, 0, 0, 0, 0, 0, 0, 0);
  return r.error ? r.error : r.value;
}
