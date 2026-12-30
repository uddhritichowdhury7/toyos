#pragma once
#include <stdint.h>
#include <stddef.h>
#define PGSIZE 4096
#define PHYS_END 0x88000000UL
#define VIRTIO 0x10001000UL      /* first virtio-mmio slot */
#define FS_NAME 16
#define FS_MAX 4096
#define USER_TOP 0x40000UL       /* user memory is 0 .. USER_TOP */

enum { PTE_V = 1, PTE_R = 2, PTE_W = 4, PTE_X = 8, PTE_U = 16, PTE_A = 64, PTE_D = 128, PTE_COW = 256 };

struct frame {                   /* all user registers, saved by trapvec */
  uint64_t ra, sp, gp, tp, t0, t1, t2, s0, s1, a0, a1, a2, a3, a4, a5, a6, a7,
           s2, s3, s4, s5, s6, s7, s8, s9, s10, s11, t3, t4, t5, t6,
           sepc, sstatus, pad;
};
struct context { uint64_t ra, sp, s[12]; };
enum state { UNUSED, RUNNABLE, ZOMBIE };
struct proc {
  enum state state;
  int pid;
  struct proc *parent;
  uint64_t *table;               /* this process's page table */
  char *kstack;
  struct context ctx;
};

void uart_putc(char c);
int uart_getc(void);
void kprintf(const char *fmt, ...);
void panic(const char *msg);
void kalloc_init(void);
void *kalloc(void);
void kfree(void *p);

extern uint64_t *kernel_table;
void vm_init(void);
void vm_switch(uint64_t *table);
uint64_t *walk(uint64_t *table, uint64_t va, int alloc);
int mappages(uint64_t *table, uint64_t va, uint64_t pa, uint64_t size, int perm);
uint64_t *user_table(void);
int user_copy(uint64_t *to, uint64_t *from);
void user_free(uint64_t *table);
char *user_byte(uint64_t *table, uint64_t va, int perm);

void trap_init(void);
void trap(struct frame *f);
extern struct proc *current;
void scheduler(void);
void yield(void);
void proc_init(void);
int proc_fork(struct frame *f);
int proc_exec(const char *name, struct frame *f);
int proc_wait(void);
void proc_exit(void);
void syscall(struct frame *f);
uint64_t load_program(uint64_t *table, const char *name);
void disk_init(void);
void disk_rw(uint64_t sector, void *buf, int write);
void fs_init(void);
int fs_write(const char *name, const char *data, int len);
int fs_read(const char *name, char *data, int max);
int fs_remove(const char *name);
void fs_list(void);
int map_devices(uint64_t *table);
void kref(void *p);
int krefcount(void *p);
uint64_t kfree_pages(void);
int cow_fault(uint64_t *table, uint64_t va);
