.section .rodata
.macro PROG name
.balign 8
.globl \name\()_elf
\name\()_elf:
.incbin "user/\name\().elf"
.endm
PROG sh
PROG hello
PROG forktest
PROG spy
PROG cowtest
