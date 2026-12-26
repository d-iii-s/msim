# Count machine-level cycles using the first and the last performance counter.
# Inhibit the first one after a while, and stop the last one later by removing
# the event. The counter mhpmcounter4 counts user-level cycles, which do not occur,
# and mhpmcounter5 has no event.
_start:
    li t0, 4
    li t1, 1
    csrw mhpmevent3, t0
    csrw mhpmevent31, t0
    csrw mhpmevent4, t1
    nop
    nop
    csrsi mcountinhibit, 8
    csrr a0, mhpmcounter3
    nop
    csrr a1, mhpmcounter31
    csrci mcountinhibit, 8
    nop
    nop
    csrr a2, mhpmcounter3
    csrw mhpmevent31, zero
    csrr a3, mhpmcounter31
    nop
    csrr a4, mhpmcounter31
    csrr a5, mhpmcounter3
    csrr a6, mhpmcounter4
    csrr a7, mhpmcounter5
    simulator_reg_dump
    simulator_halt
