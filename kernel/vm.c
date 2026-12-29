#include "kernel.h"

int vpn(uint64_t va, int level) {
  int shift = 12 + 9 * level;
  return (va >> shift) & 0x1FF;
}