SHELL := cmd.exe
CROSS ?= riscv-none-elf-
CC = $(CROSS)gcc
COMMON = -Wall -Wextra -Werror -O1 -ffreestanding -nostdlib -mcmodel=medany \
         -march=rv64imac_zicsr -mabi=lp64
CFLAGS = $(COMMON) -g -fno-omit-frame-pointer
SRC = $(addprefix kernel/,entry.S trapvec.S swtch.S programs.S main.c console.c \
        kalloc.c vm.c trap.c proc.c syscall.c elf.c)
PROGS = user/sh.elf user/hello.elf user/forktest.elf user/spy.elf
QEMU = qemu-system-riscv64 -machine virt -m 128M -nographic -bios default -kernel kernel.elf

kernel.elf: $(SRC) $(PROGS) kernel/kernel.h kernel/kernel.ld
	$(CC) $(CFLAGS) -T kernel/kernel.ld $(SRC) -o $@
user/%.elf: user/%.c user/ulib.h user/user.ld
	$(CC) $(COMMON) -s -T user/user.ld $< -o $@
run: kernel.elf
	$(QEMU)
debug: kernel.elf
	$(QEMU) -S -s
test: kernel.elf
	powershell -NoProfile -ExecutionPolicy Bypass -File tests\boot.ps1
clean:
	if exist kernel.elf del /Q kernel.elf
	if exist user\sh.elf del /Q user\*.elf
