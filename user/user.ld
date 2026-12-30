ENTRY(_start)
SECTIONS {
  . = 0x1000;
  .text : { *(.text.start) *(.text*) *(.rodata* .srodata*) }
  . = ALIGN(4096);
  .data : { *(.data* .sdata*) }
  .bss : { *(.bss* .sbss* COMMON) }
}
