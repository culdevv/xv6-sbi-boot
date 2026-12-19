#ifndef KINFO_H
#define KINFO_H

// kinfo() query identifiers.
#define KINFO_NCPU         0 // số hart đã vào hoạt động lúc này (runtime)
#define KINFO_HARTTICKS    1 // số ngắt timer của hart có chỉ số arg
#define KINFO_FREEPAGES    2 // số trang vật lý còn trống
#define KINFO_SBITEST      3 // chạy phép thử SBI số arg (xem sbitest.c)
#define KINFO_BENCH_ECALL  4 // đo chi phí lời gọi SBI (xem benchcall.c)
#define KINFO_DTB          5 // thông tin DTB, arg chọn trường (bên dưới)
#define KINFO_DTB_SELFTEST 6 // kiểm thử parser DTB, arg = op 10..14 (xem dtb.c)
#define KINFO_FREEINODES   7 // số inode còn trống trên đĩa (ROOTDEV)

// kinfo(KINFO_DTB, arg) selectors.
#define KINFO_DTB_VALID    0 // 1 nếu DTB hợp lệ
#define KINFO_DTB_RAM_MB   1 // dung lượng RAM theo DTB, đơn vị MiB
#define KINFO_DTB_NCPU     2 // số hart khai báo trong DTB (khác KINFO_NCPU)
#define KINFO_DTB_UART     3 // địa chỉ UART
#define KINFO_DTB_TIMEBASE 4 // timebase-frequency, đơn vị Hz

#endif
