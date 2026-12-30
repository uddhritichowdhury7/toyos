# toyos

A small RISC-V kernel that runs in QEMU: Sv39 paging, preemptive processes,
system calls, fork/exec/wait with copy-on-write, a shell, a virtio disk driver
and a flat file system (16 files, 4 KB each, no folders).

    make run      # quit with Ctrl-A then X
    make test     # boots twice and checks the results
    make debug    # waits for the debugger

To compare with copying fork: `make clean`, then `make run EAGER=1`, then run
`cowtest`. Run `make clean` again afterwards.
