#include "kernel.h"

void kmain(void) {
  kprintf("toyos booting\n");
  kalloc_init();
  vm_init();
  disk_init();
  fs_init();
  trap_init();
  proc_init();
  scheduler();
}
