#ifndef KINFO_H
#define KINFO_H

// kinfo() query identifiers.
#define KINFO_NCPU        0
#define KINFO_HARTTICKS   1
#define KINFO_FREEPAGES   2
#define KINFO_SBITEST     3
#define KINFO_BENCH_ECALL 4
#define KINFO_DTB         5
#define KINFO_DTB_SELFTEST 6

// kinfo(KINFO_DTB, arg) selectors.
#define KINFO_DTB_VALID    0
#define KINFO_DTB_RAM_MB   1
#define KINFO_DTB_NCPU     2
#define KINFO_DTB_UART     3
#define KINFO_DTB_TIMEBASE 4

#endif
