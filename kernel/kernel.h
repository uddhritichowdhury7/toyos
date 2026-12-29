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
void trap(void);
