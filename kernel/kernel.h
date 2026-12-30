#pragma once
#include <stdint.h>
#include <stddef.h>
#define PGSIZE 4096
#define PHYS_END 0x88000000UL   /* 128 MB of RAM from 0x80000000 */

void uart_putc(char c);
void kprintf(const char *fmt, ...);   /* %s %d %p %% */
void panic(const char *msg);
void kalloc_init(void);
void *kalloc(void);                   /* one zeroed page, or 0 */
void kfree(void *p);
void trap_init(void);

struct frame {                 /* registers saved by trapvec */
  uint64_t ra, t0, t1, t2, a0, a1, a2, a3, a4, a5, a6, a7, t3, t4, t5, t6, sp, pad;
};
extern uint64_t *kernel_table;
extern volatile int ticks;
void trap(struct frame *f);
void vm_init(void);
uint64_t *walk(uint64_t *table, uint64_t va, int alloc);
int mappages(uint64_t *table, uint64_t va, uint64_t pa, uint64_t size, int perm);
void thread_create(void (*fn)(void));
void yield(void);
void thread_exit(void);
void syscall(struct frame *f);
void user_init(void);
void enter_user(uint64_t pc, uint64_t sp);
