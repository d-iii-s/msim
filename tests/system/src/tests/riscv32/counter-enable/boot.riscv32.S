/*
 * Check that the bits of mcounteren and scounteren control access to the
 * respective counters in the supervisor and user mode.
 *
 * Each line of the output is for one combination of mode and enabled counters.
 * It contains 'r' for each counter that can be read and 'x' for each counter
 * that causes an illegal instruction exception, in the order cycle, time,
 * instret, hpmcounter3, hpmcounter4.
 */

#define PRINTER_ADDRESS 0x90000000

#define MSTATUS_MPP_MASK (0b11 << 11)
#define MODE_S (0b01 << 11)
#define MODE_U (0b00 << 11)

#define CY (1 << 0)
#define TM (1 << 1)
#define IR (1 << 2)
#define HPM3 (1 << 3)
#define ALL 0xffffffff

#define CAUSE_ILLEGAL_INSTRUCTION 2

/* Continue in the given mode with the given counters enabled. */
.macro switch_mode mode, mcounteren_value, scounteren_value
    la s1, 1f
    li s2, \mode
    li s3, \mcounteren_value
    li s4, \scounteren_value
    ecall
1:
.endm

/* Print 'r' if the counter can be read. The handler changes s0 to 'x'. */
.macro try_read counter
    li s0, 'r'
    csrr t0, \counter
    sw s0, (s5)
.endm

.macro try_read_all
    try_read cycle
    try_read time
    try_read instret
    try_read hpmcounter3
    try_read hpmcounter4
    li t0, '\n'
    sw t0, (s5)
.endm

.text
    li s5, PRINTER_ADDRESS
    la t0, handler
    csrw mtvec, t0

    switch_mode MODE_S, IR | HPM3, 0
    try_read_all

    switch_mode MODE_S, CY | TM, 0
    try_read_all

    switch_mode MODE_U, ALL, TM | HPM3
    try_read_all

    switch_mode MODE_U, TM, ALL
    try_read_all

    simulator_halt

.align 2
handler:
    csrr t0, mcause
    li t1, CAUSE_ILLEGAL_INSTRUCTION
    beq t0, t1, illegal_instruction

    /* The only other exception is ecall in switch_mode. */
    csrw mcounteren, s3
    csrw scounteren, s4
    li t0, MSTATUS_MPP_MASK
    csrc mstatus, t0
    csrs mstatus, s2
    csrw mepc, s1
    mret

illegal_instruction:
    li s0, 'x'
    csrr t0, mepc
    addi t0, t0, 4
    csrw mepc, t0
    mret
