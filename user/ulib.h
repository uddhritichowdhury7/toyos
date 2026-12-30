#pragma once
static inline long syscall(long n, long x, long y) {
  register long a0 asm("a0") = x;
  register long a1 asm("a1") = y;
  register long a7 asm("a7") = n;
  asm volatile("ecall" : "+r"(a0) : "r"(a1), "r"(a7) : "memory");
  return a0;
}
static inline void print(const char *s) {
  long n = 0;
  while (s[n]) n++;
  syscall(1, (long)s, n);
}
static inline void exit(void)        { syscall(2, 0, 0); }
static inline char getchar(void)     { char c = 0; syscall(4, (long)&c, 0); return c; }
static inline int fork(void)         { return syscall(5, 0, 0); }
static inline int exec(const char *p){ return syscall(6, (long)p, 0); }
static inline int wait(void)         { return syscall(7, 0, 0); }

static inline long syscall3(long n, long x, long y, long z) {
  register long a0 asm("a0") = x;
  register long a1 asm("a1") = y;
  register long a2 asm("a2") = z;
  register long a7 asm("a7") = n;
  asm volatile("ecall" : "+r"(a0) : "r"(a1), "r"(a2), "r"(a7) : "memory");
  return a0;
}
int main(void);
__attribute__((section(".text.start"))) void _start(void) {
  main();
  exit();
  for (;;) ;
}
