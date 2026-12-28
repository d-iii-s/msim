/*
 * Jump to an address without any memory, which causes an address error. The
 * handler dumps the registers with Cause in $k0.
 */
.set noreorder

    la $t0, 0xa1000000
    jr $t0
    nop

.org 0x380
    mfc0 $k0, $13
    simulator_reg_dump
    simulator_halt
