/*
 * Send after receive test.
 *
 * Prepare a frame in a dcan mailbox configured for transmission, receive a
 * frame from another controller to the same mailbox, and then send the
 * prepared frame. Check that the received frame does not replace the
 * identifier and the length of the prepared one.
 */

.text
.set noat
.set noreorder
.ent __start

/* Device base addresses (kseg1 mapping of physical addresses) */
#define PRINTER 0xB0000000
#define CAN0 0xB0001000
#define CAN1 0xB0002000

/* Registers of dcan */
#define MASTER 0x00
#define MB_CONFIG 0x08
#define MB_DATA_LO 0x0C
#define MB_ID 0x14
#define MB_DLC 0x18

#define MASTER_ENABLE 0x01
#define MB_TX_ACTIVE 0x05
#define MB_RX_ACTIVE 0x06

.macro expect base, register, value
	lw $t0, \register(\base)
	li $t1, \value
	bne $t0, $t1, failure
	nop
.endm

__start:
	la $s0, CAN0
	la $s1, CAN1
	la $s2, PRINTER

	/* Without a mailbox for receiving, frames are stored in mailbox 0 */
	li $t0, MASTER_ENABLE
	sw $t0, MASTER($s0)
	sw $t0, MASTER($s1)
	li $t0, MB_TX_ACTIVE
	sw $t0, MB_CONFIG($s0)
	sw $t0, MB_CONFIG($s1)

	/* Prepare a frame in can0 */
	li $t0, 0x111
	sw $t0, MB_ID($s0)
	li $t0, 1
	sw $t0, MB_DLC($s0)

	/* Send a different frame from can1 to can0 */
	li $t0, 0x222
	sw $t0, MB_ID($s1)
	li $t0, 2
	sw $t0, MB_DLC($s1)
	li $t0, 0x2222
	sw $t0, MB_DATA_LO($s1)

	/* Send the prepared frame from can0 to can1 */
	expect $s0, MB_ID, 0x111
	expect $s0, MB_DLC, 1
	li $t0, 0x11
	sw $t0, MB_DATA_LO($s0)

	/* Read the received frames */
	li $t0, MB_RX_ACTIVE
	sw $t0, MB_CONFIG($s0)
	sw $t0, MB_CONFIG($s1)
	expect $s0, MB_ID, 0x222
	expect $s0, MB_DLC, 2
	expect $s0, MB_DATA_LO, 0x2222
	expect $s1, MB_ID, 0x111
	expect $s1, MB_DLC, 1
	expect $s1, MB_DATA_LO, 0x11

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
