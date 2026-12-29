/*
 * Acknowledge receive test.
 *
 * Two frames wait in a dcan controller before the program starts. Clear all
 * status bits and read the frames one by one. Check that STATUS reports a
 * received frame until the program reads the last one.
 */

.text
.set noat
.set noreorder
.ent __start

/* Device base addresses (kseg1 mapping of physical addresses) */
#define PRINTER 0xB0000000
#define CAN0 0xB0001000

/* Registers of dcan */
#define STATUS 0x04
#define MB_DATA_LO 0x0C

#define STATUS_INT_PENDING 0x04
#define STATUS_RX_AVAIL 0x08

.macro expect register, value
	lw $t0, \register($s0)
	li $t1, \value
	bne $t0, $t1, failure
	nop
.endm

__start:
	la $s0, CAN0
	la $s2, PRINTER

	expect STATUS, (STATUS_INT_PENDING | STATUS_RX_AVAIL)

	/* Clear all bits, but the frames still wait */
	li $t0, 0xFFFFFFFF
	sw $t0, STATUS($s0)
	expect STATUS, STATUS_RX_AVAIL

	expect MB_DATA_LO, 0x11
	expect STATUS, STATUS_RX_AVAIL

	expect MB_DATA_LO, 0x22
	expect STATUS, 0

	li $t0, 'S'
	b finish
	nop

failure:
	li $t0, 'F'

finish:
	sw $t0, 0($s2)
	li $t0, '\n'
	sw $t0, 0($s2)

	/* Halt the machine */
	.insn
	.word 0x28
	nop

.end __start
