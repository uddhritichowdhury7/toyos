ENTRY(_start)
SECTIONS {
  . = 0x80200000;
  .text : { *(.text.entry) *(.text*) }
  .rodata : { *(.rodata* .srodata*) }
  .data : { *(.data* .sdata*) }
  .bss : {
    . = ALIGN(8); __bss_start = .;
    *(.bss* .sbss* COMMON)
    . = ALIGN(8); __bss_end = .;
  }
  . = ALIGN(4096); kernel_end = .;
}
