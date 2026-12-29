SHELL := cmd.exe
CROSS ?= riscv-none-elf-
CC = $(CROSS)gcc
CFLAGS = -Wall -Wextra -Werror -O1 -g -ffreestanding -nostdlib -mcmodel=medany \
         -march=rv64imac_zicsr -mabi=lp64 -fno-omit-frame-pointer
SRC = $(wildcard kernel/*.S kernel/*.c)
QEMU = qemu-system-riscv64 -machine virt -m 128M -nographic -bios default -kernel kernel.elf

kernel.elf: $(SRC) kernel/kernel.h kernel/kernel.ld
	$(CC) $(CFLAGS) -T kernel/kernel.ld $(SRC) -o $@
run: kernel.elf
	$(QEMU)
debug: kernel.elf
	$(QEMU) -S -s
test: kernel.elf
	powershell -NoProfile -ExecutionPolicy Bypass -File tests\boot.ps1
clean:
	if exist kernel.elf del /Q kernel.elf
