// Polling driver for the virtio block device (one request at a time).
#include "kernel.h"
#define R(off) (*(volatile uint32_t *)(VIRTIO + (off)))
#define QSIZE 8

struct desc { uint64_t addr; uint32_t len; uint16_t flags, next; };
struct avail { uint16_t flags, idx, ring[QSIZE]; };
struct used { uint16_t flags, idx; struct { uint32_t id, len; } ring[QSIZE]; };

static struct desc *desc;
static volatile struct avail *avail;
static volatile struct used *used;

static void set_addr(int reg, void *p) {
  R(reg) = (uint64_t)p;
  R(reg + 4) = (uint64_t)p >> 32;
}

void disk_init(void) {
  if (R(0x000) != 0x74726976 || R(0x004) != 2 || R(0x008) != 2) panic("no disk");
  R(0x070) = 0;                       // reset
  R(0x070) = 1 | 2;                   // acknowledge, driver
  R(0x024) = 0; R(0x020) = 0;         // no optional features
  R(0x024) = 1; R(0x020) = 1;         // VIRTIO_F_VERSION_1
  R(0x070) = 1 | 2 | 8;               // features ok
  if (!(R(0x070) & 8)) panic("disk features");
  R(0x030) = 0;                       // queue 0
  if (R(0x034) < QSIZE) panic("disk queue");
  R(0x038) = QSIZE;
  desc = kalloc(); avail = kalloc(); used = kalloc();
  if (!desc || !avail || !used) panic("disk memory");
  set_addr(0x080, desc);
  set_addr(0x090, (void *)avail);
  set_addr(0x0a0, (void *)used);
  R(0x044) = 1;                       // queue ready
  R(0x070) = 1 | 2 | 8 | 4;           // driver ok
}

// Read or write one 512-byte sector. buf must be kernel memory.
void disk_rw(uint64_t sector, void *buf, int write) {
  static struct { uint32_t type, reserved; uint64_t sector; } req;
  static volatile uint8_t status;
  req.type = write ? 1 : 0;
  req.sector = sector;
  status = 0xff;
  desc[0] = (struct desc){(uint64_t)&req, sizeof(req), 1, 1};
  desc[1] = (struct desc){(uint64_t)buf, 512, write ? 1 : 3, 2};
  desc[2] = (struct desc){(uint64_t)&status, 1, 2, 0};
  uint16_t before = used->idx;
  avail->ring[avail->idx % QSIZE] = 0;
  asm volatile("fence");
  avail->idx++;
  asm volatile("fence");
  R(0x050) = 0;                       // notify
  while (used->idx == before) ;
  asm volatile("fence");
  if (status) panic("disk error");
}
