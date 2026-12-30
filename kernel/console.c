#include <stdarg.h>
#include "kernel.h"
#define UART ((volatile uint8_t *)0x10000000UL)

void uart_putc(char c) {
  while ((UART[5] & 0x20) == 0) ;
  UART[0] = c;
}
int uart_getc(void) {            /* -1 if nothing typed */
  return (UART[5] & 1) ? UART[0] : -1;
}
static void puts_(const char *s) { while (*s) uart_putc(*s++); }
static void putnum(uint64_t x, int base) {
  char buf[24]; int i = 0;
  do { buf[i++] = "0123456789abcdef"[x % base]; x /= base; } while (x);
  while (i) uart_putc(buf[--i]);
}
void kprintf(const char *fmt, ...) {
  va_list ap; va_start(ap, fmt);
  for (; *fmt; fmt++) {
    if (*fmt != '%') { uart_putc(*fmt); continue; }
    if (!*++fmt) break;
    if (*fmt == 's') puts_(va_arg(ap, const char *));
    else if (*fmt == 'd') {
      long v = va_arg(ap, int);
      if (v < 0) { uart_putc('-'); v = -v; }
      putnum(v, 10);
    } else if (*fmt == 'p') { puts_("0x"); putnum(va_arg(ap, uint64_t), 16); }
    else uart_putc(*fmt);
  }
  va_end(ap);
}
void panic(const char *msg) {
  kprintf("PANIC: %s\n", msg);
  for (;;) asm volatile("wfi");
}
