# toyos: a RISC-V teaching kernel

A starter kit. It boots, prints, allocates physical pages and handles timer
interrupts. Everything else is yours to build (docs/ROADMAP.md).

## Setup (Windows)
1. In PowerShell: `winget install SoftwareFreedomConservancy.QEMU ezwinports.make`
2. Download the win32-x64 zip from
   https://github.com/xpack-dev-tools/riscv-none-elf-gcc-xpack/releases
   and extract it so that C:\riscv\bin\riscv-none-elf-gcc.exe exists.
3. Add C:\riscv\bin and C:\Program Files\qemu to your user PATH.
4. Restart VS Code.

## Use
    make run     # quit QEMU: Ctrl-A then X
    make test    # boot check
    make debug   # waits for the debugger

To debug in VS Code, set a breakpoint and press F5.
