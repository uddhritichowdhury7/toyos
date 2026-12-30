// Measures how many physical pages fork really uses.
#include "ulib.h"
#define PAGES 16
static char data[PAGES * 4096];

static long freepages(void) { return syscall(12, 0, 0); }

static void show(const char *label, long n) {
  char buf[24];
  int i = sizeof(buf) - 1;
  buf[i] = 0;
  do { buf[--i] = '0' + n % 10; n /= 10; } while (n);
  print(label);
  print(buf + i);
  print(" pages\n");
}

int main(void) {
  for (int i = 0; i < PAGES; i++) data[i * 4096] = 'P';
  long before = freepages();
  if (fork() == 0) {
    long forked = freepages();
    show("fork used:        ", before - forked);
    for (int i = 0; i < PAGES; i++) data[i * 4096] = 'C';
    show("then writes used: ", forked - freepages());
    exit();
  }
  wait();
  for (int i = 0; i < PAGES; i++)
    if (data[i * 4096] != 'P') { print("cowtest FAILED\n"); return 1; }
  print("cowtest passed\n");
  return 0;
}
