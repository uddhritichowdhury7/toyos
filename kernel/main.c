#include "kernel.h"

void kmain(void) {
  kprintf("toyos booting\n");
  kalloc_init();
  kprintf("kalloc ok\n");
  vm_init();
  kprintf("paging on\n");
  user_init();
  trap_init();
  for (;;) asm volatile("wfi");
}
