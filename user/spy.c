#include "ulib.h"
int main(void) {
  print("spy: trying to read the kernel\n");
  volatile long *kernel = (long *)0x80200000;
  long x = *kernel;
  (void)x;
  print("FAIL: kernel was readable\n");
  return 0;
}
