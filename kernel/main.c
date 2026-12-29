#include "kernel.h"

void vm_init(void);

void kmain(void) {
  kprintf("toyos booting\n");
  kalloc_init();
  kprintf("kalloc ok\n");
  vm_init();
  kprintf("paging on\n");
  trap_init();

 

  for (;;) asm volatile("wfi");
}