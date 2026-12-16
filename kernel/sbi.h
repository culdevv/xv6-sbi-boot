/*
 * kernel/sbi.h - RISC-V Supervisor Binary Interface (SBI)
 * Tác giả: Vũ Đình Lực, 06/11/2026.
 *
 * Tham chiếu: RISC-V SBI Specification v2.0.
 * Các extension dùng: BASE (0x10), TIME (0x54494D45), HSM (0x48534D),
 * SRST (0x53525354), DBCN (0x4442434E) và các lời gọi Legacy.
 *
 * Quy ước gọi: a7 = EID, a6 = FID, a0-a5 = tham số;
 * trả về a0 = mã lỗi, a1 = giá trị.
 *
 * Quyết định thiết kế (console): ban đầu dùng Legacy Console (EID 1) để chạy ổn định
 * trên mọi máy. sbi_console_write() dùng DBCN khi OpenSBI hỗ trợ và tự lùi về Legacy
 * putchar khi nhận SBI_ERR_NOT_SUPPORTED (-2). uartwrite() hiện gọi sbi_putchar() (Legacy).
 */

#ifndef __SBI_H__
#define __SBI_H__

/* 1. SBI Return Structure */

struct sbiret {
  long error;
  long value;
};

/* 2. SBI Error Codes */

#define SBI_SUCCESS               0  /* thành công */
#define SBI_ERR_FAILED            -1 /* thất bại */
#define SBI_ERR_NOT_SUPPORTED     -2 /* không hỗ trợ */
#define SBI_ERR_INVALID_PARAM     -3 /* tham số không hợp lệ */
#define SBI_ERR_DENIED            -4 /* bị từ chối */
#define SBI_ERR_INVALID_ADDRESS   -5 /* địa chỉ không hợp lệ */
#define SBI_ERR_ALREADY_AVAILABLE -6 /* đã có sẵn */
#define SBI_ERR_ALREADY_STARTED   -7 /* đã bắt đầu */
#define SBI_ERR_ALREADY_STOPPED   -8 /* đã dừng */
#define SBI_ERR_NO_SHMEM          -9 /* không có bộ nhớ chia sẻ */

/* 3. Extension IDs and Function IDs */

/* Base Extension */
#define SBI_EXT_BASE                  0x10
#define SBI_EXT_BASE_GET_SPEC_VERSION 0
#define SBI_EXT_BASE_GET_IMP_ID       1
#define SBI_EXT_BASE_GET_IMP_VERSION  2
#define SBI_EXT_BASE_PROBE_EXT        3
#define SBI_EXT_BASE_GET_MVENDORID    4
#define SBI_EXT_BASE_GET_MARCHID      5
#define SBI_EXT_BASE_GET_MIMPID       6

/* Legacy Extensions */
#define SBI_EXT_LEGACY_SET_TIMER              0x00
#define SBI_EXT_LEGACY_CONSOLE_PUTCHAR        0x01
#define SBI_EXT_LEGACY_CONSOLE_GETCHAR        0x02
#define SBI_EXT_LEGACY_CLEAR_IPI              0x03
#define SBI_EXT_LEGACY_SEND_IPI               0x04
#define SBI_EXT_LEGACY_REMOTE_FENCE_I         0x05
#define SBI_EXT_LEGACY_REMOTE_SFENCE_VMA      0x06
#define SBI_EXT_LEGACY_REMOTE_SFENCE_VMA_ASID 0x07
#define SBI_EXT_LEGACY_SHUTDOWN               0x08

/* TIME Extension */
#define SBI_EXT_TIME           0x54494D45
#define SBI_EXT_TIME_SET_TIMER 0

/* HSM Extension */
#define SBI_EXT_HSM                 0x48534D
#define SBI_EXT_HSM_HART_START      0
#define SBI_EXT_HSM_HART_STOP       1
#define SBI_EXT_HSM_HART_GET_STATUS 2
#define SBI_EXT_HSM_HART_SUSPEND    3

/* HSM States */
#define SBI_HSM_STATE_STARTED         0
#define SBI_HSM_STATE_STOPPED         1
#define SBI_HSM_STATE_START_PENDING   2
#define SBI_HSM_STATE_STOP_PENDING    3
#define SBI_HSM_STATE_SUSPENDED       4
#define SBI_HSM_STATE_SUSPEND_PENDING 5
#define SBI_HSM_STATE_RESUME_PENDING  6

/* SRST Extension */
#define SBI_EXT_SRST           0x53525354
#define SBI_EXT_SRST_SYS_RESET 0

#define SBI_SRST_TYPE_SHUTDOWN    0
#define SBI_SRST_TYPE_COLD_REBOOT 1
#define SBI_SRST_TYPE_WARM_REBOOT 2

#define SBI_SRST_REASON_NONE           0
#define SBI_SRST_REASON_SYSTEM_FAILURE 1

/* DBCN Extension */
#define SBI_EXT_DBCN                    0x4442434E
#define SBI_EXT_DBCN_CONSOLE_WRITE      0
#define SBI_EXT_DBCN_CONSOLE_READ       1
#define SBI_EXT_DBCN_CONSOLE_WRITE_BYTE 2

/* 4. SBI Function Prototypes */

/* Generic SBI call */
struct sbiret sbi_ecall(long eid, long fid, long a0, long a1, long a2, long a3,
                        long a4, long a5);

/* Console and Timer */
void sbi_putchar(int c);
int sbi_getchar(void);
void sbi_set_timer(unsigned long stime_value);

/* System Shutdown */
void sbi_shutdown(void);

/* Hart State Management */
struct sbiret sbi_hart_start(unsigned long hartid, unsigned long start_addr,
                             unsigned long opaque);

struct sbiret sbi_hart_get_status(unsigned long hartid);

/* Base Extension */
int sbi_probe_extension(long ext_id);
long sbi_get_spec_version(void);

/* DBCN Extension */
long sbi_console_write(const char *buf, unsigned long len);

#endif /* __SBI_H__ */
