// A small flat file system.
// Sector 0: magic number. Sector 1: inode table. Then 8 sectors (4 KB) per file.
#include "kernel.h"
#define NFILES 16
#define MAGIC 0x746f7966          /* "toyf" */

struct inode { char name[FS_NAME]; uint32_t size, used, pad[2]; };
static struct inode inodes[NFILES];          // exactly one sector
_Static_assert(sizeof(inodes) == 512, "inode table must fill a sector");
static uint8_t sector[512];

static uint64_t data_start(int i) { return 2 + i * 8; }

static int find(const char *name) {
  for (int i = 0; i < NFILES; i++) {
    if (!inodes[i].used) continue;
    int k = 0;
    while (name[k] && name[k] == inodes[i].name[k]) k++;
    if (name[k] == inodes[i].name[k]) return i;
  }
  return -1;
}

void fs_init(void) {
  disk_rw(0, sector, 0);
  if (*(uint32_t *)sector != MAGIC) {       // blank disk: format it
    disk_rw(1, inodes, 1);                  // all zero
    *(uint32_t *)sector = MAGIC;
    disk_rw(0, sector, 1);
    kprintf("disk formatted\n");
  }
  disk_rw(1, inodes, 0);
}

// Create or replace a file. data is kernel memory, len <= FS_MAX.
int fs_write(const char *name, const char *data, int len) {
  int i = find(name);
  if (i < 0)
    for (int j = 0; j < NFILES && i < 0; j++)
      if (!inodes[j].used) i = j;
  if (i < 0 || !name[0] || len < 0 || len > FS_MAX) return -1;
  for (int off = 0; off < len; off += 512) {
    for (int k = 0; k < 512; k++) sector[k] = off + k < len ? data[off + k] : 0;
    disk_rw(data_start(i) + off / 512, sector, 1);
  }
  int k = 0;
  for (; k < FS_NAME - 1 && name[k]; k++) inodes[i].name[k] = name[k];
  for (; k < FS_NAME; k++) inodes[i].name[k] = 0;
  inodes[i].size = len;
  inodes[i].used = 1;
  disk_rw(1, inodes, 1);                    // data first, then the inode
  return len;
}

int fs_read(const char *name, char *data, int max) {
  int i = find(name);
  if (i < 0) return -1;
  int len = (int)inodes[i].size < max ? (int)inodes[i].size : max;
  for (int off = 0; off < len; off += 512) {
    disk_rw(data_start(i) + off / 512, sector, 0);
    for (int k = 0; k < 512 && off + k < len; k++) data[off + k] = sector[k];
  }
  return len;
}

int fs_remove(const char *name) {
  int i = find(name);
  if (i < 0) return -1;
  inodes[i].used = 0;
  disk_rw(1, inodes, 1);
  return 0;
}

void fs_list(void) {
  for (int i = 0; i < NFILES; i++)
    if (inodes[i].used) kprintf("%s  %d bytes\n", inodes[i].name, inodes[i].size);
}
