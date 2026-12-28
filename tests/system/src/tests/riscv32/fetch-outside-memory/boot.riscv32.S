# Jump to an address without any memory. The processor reads a word with all bits
# set, which causes an illegal instruction exception. The handler dumps the
# registers with mcause in a0, mepc in a1, and mtval in a2.
_start:
    la t0, handler
    csrw mtvec, t0
    li t1, 0x20000000
    jr t1

.balign 4
handler:
    csrr a0, mcause
    csrr a1, mepc
    csrr a2, mtval
    simulator_reg_dump
    simulator_halt
