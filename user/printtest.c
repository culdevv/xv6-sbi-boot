// printtest: in 200 dòng "PT <i> ABC...789" rồi PT_DONE.
// tests/t_console.py (T17) kiểm tra không mất dòng nào khi in qua SBI.
#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
  for (int i = 0; i < 200; i++)
    printf("PT %d ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789\n", i);
  printf("PT_DONE\n");
  exit(0);
}