// ticks: in số tick của kernel trước và sau khi ngủ 20 tick, dạng "TICKS <trước> <sau>".
#include "kernel/types.h"
#include "user/user.h"

int
main(void)
{
  int a = uptime();
  pause(20); // ngủ 20 tick
  int b = uptime();
  printf("TICKS %d %d\n", a, b);
  exit(0);
}
