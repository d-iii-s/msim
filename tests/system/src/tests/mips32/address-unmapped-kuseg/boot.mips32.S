/*
 * Check that kuseg addresses are used as physical addresses
 * without the TLB when the ERL bit of the Status register is set,
 * which is the state after a reset.
 *
 * Reads a word from the boot memory and writes to the printer.
 */

#define PRINTER_ADDRESS 0x10000000

.text
.set noat
.set noreorder

    la $t0, value
    li $t1, 0x1fffffff
    and $t0, $t0, $t1
    lw $a0, 0($t0)

    li $t0, PRINTER_ADDRESS
    li $t1, 'O'
    sw $t1, 0($t0)
    li $t1, 'K'
    sw $t1, 0($t0)
    li $t1, '\n'
    sw $t1, 0($t0)

    /* Print the value of $a0. */
.insn
.word 0x35

.insn
simulator_halt

.align 4
value:
    .word 0x12345678
