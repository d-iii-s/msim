/*
 * Interrupt enable test.
 *
 * A dcan controller contains a frame received before the program starts.
 * Enable and disable the interrupt of the controller, and check that the
 * processor receives the interrupt request only when enabled.
 */

.text
.set noat
.set noreorder
.ent __start

/* Device base addresses (kseg1 mapping of physical addresses) */
#define PRINTER 0xB0000000
#define CAN0 0xB0001000

/* Registers of dcan */
#define MASTER 0x00
#define STATUS 0x04

#define MASTER_ENABLE 0x01
#define MASTER_INT_ENABLE 0x04
#define STATUS_INT_PENDING 0x04

/* Request of interrupt 2 in the Cause register */
#define CAUSE_IP2 0x0400

.macro read_request
	mfc0 $t1, $13
	andi $t1, $t1, CAUSE_IP2
.endm

__start:
	la $s0, CAN0
	la $s2, PRINTER

	lw $t0, STATUS($s0)
	andi $t0, $t0, STATUS_INT_PENDING
	beqz $t0, failure
	nop

	/* Interrupt disabled */
	li $t0, MASTER_ENABLE
	sw $t0, MASTER($s0)
	read_request
	bnez $t1, failure
	nop

	/* Interrupt enabled */
	li $t0, (MASTER_ENABLE | MASTER_INT_ENABLE)
	sw $t0, MASTER($s0)
	read_request
	beqz $t1, failure
	nop

	/* Interrupt disabled again */
	li $t0, MASTER_ENABLE
	sw $t0, MASTER($s0)
	read_request
	bnez $t1, failure
	nop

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
