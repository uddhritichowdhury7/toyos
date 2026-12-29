# Roadmap (about 3-5 months part-time)
Finish each stage's "done when" test before moving on.

| Stage | Build | Done when | Weeks |
|---|---|---|---|
| 1 | Sv39 page tables, identity-map the kernel and UART, enable satp | A bad pointer gives a clean page-fault report | 2-3 |
| 2 | Kernel threads, context switch, round-robin scheduler | Two threads interleave on timer ticks | 2 |
| 3 | User mode, user trap path, syscalls (write, exit, yield) | A user program prints, and cannot touch kernel memory | 3 |
| 4 | ELF loading, fork, exec, wait | A tiny shell runs programs | 2-3 |
| 5 | virtio-blk driver, simple inode file system | A file survives a reboot | 3-4 |
| 6 | Your own feature | Measured and written up | 2-3 |

## Stage 6 ideas (pick one)
- Copy-on-write fork: measure fork time and memory before and after.
- Priority or multilevel-feedback scheduler: compare response times.
- Crash-safe journaling: kill QEMU mid-write, then verify consistency.

## Reading
- xv6 book and MIT 6.1810: https://pdos.csail.mit.edu/6.1810/
- xv6 source, for reference: https://github.com/mit-pdos/xv6-riscv
- OSTEP (free): https://pages.cs.wisc.edu/~remzi/OSTEP/
- RISC-V privileged specification: https://riscv.org
