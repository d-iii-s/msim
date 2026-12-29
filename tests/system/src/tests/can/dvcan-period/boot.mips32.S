/*
 * Period test.
 *
 * Wait for more than 6 and less than 7 periods of 4096 cycles, while a
 * virtual node sends a frame in every third period. The log contains 2 frames.
 */

.text
.set noat
.set noreorder
.ent __start

/* Device base address (kseg1 mapping of the physical address) */
#define PRINTER 0xB0000000

/* The loop takes 2 cycles in each iteration */
#define ITERATIONS (13 * 4096 / 4)

__start:
	li $t0, ITERATIONS
wait:
	bnez $t0, wait
	addiu $t0, $t0, -1

	la $s0, PRINTER
	li $t0, 'S'
	sw $t0, 0($s0)
	li $t0, '\n'
	sw $t0, 0($s0)

	/* Halt the machine */
	.insn
	.word 0x28
	nop

.end __start
