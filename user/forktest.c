#include "ulib.h"
static int value = 1;
int main(void) {
  int pid = fork();
  if (pid == 0) {
    value = 2;                    // changes only the child's copy
    print("child: value set to 2\n");
    exit();
  }
  wait();
  print(value == 1 ? "parent: value is still 1, memory is private\n"
                   : "parent: FAIL, memory is shared\n");
  return 0;
}
