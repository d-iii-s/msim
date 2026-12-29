/*
 * Short frame test.
 *
 * Send a frame with 2 data bytes from one dcan controller to another and
 * check that the receiver only gets these bytes, although all data registers
 * of the sender contain a value.
 */

.text
.set noat
.set noreorder
.ent __start

/* Device base addresses (kseg1 mapping of physical addresses) */
#define PRINTER 0xB0000000
#define SENDER 0xB0001000
#define RECEIVER 0xB0002000

/* Registers of dcan */
#define MASTER 0x00
#define STATUS 0x04
#define MB_CONFIG 0x08
#define MB_DATA_LO 0x0C
#define MB_DATA_HI 0x10
#define MB_ID 0x14
#define MB_DLC 0x18
#define MB_LAST_DLC 0x30

#define MASTER_ENABLE 0x01
#define STATUS_RX_AVAIL 0x08
#define MB_TX_ACTIVE 0x05
#define MB_RX_ACTIVE 0x06

__start:
	la $s0, SENDER
	la $s1, RECEIVER
	la $s2, PRINTER

	/* Receive to mailbox 0 */
	li $t0, MASTER_ENABLE
	sw $t0, MASTER($s1)
	li $t0, MB_RX_ACTIVE
	sw $t0, MB_CONFIG($s1)

	/* Send 2 bytes, writing MB_DATA_LO starts the transmission */
	li $t0, MASTER_ENABLE
	sw $t0, MASTER($s0)
	li $t0, MB_TX_ACTIVE
	sw $t0, MB_CONFIG($s0)
	li $t0, 0x42
	sw $t0, MB_ID($s0)
	li $t0, 2
	sw $t0, MB_DLC($s0)
	li $t0, 0xCAFEBABE
	sw $t0, MB_DATA_HI($s0)
	li $t0, 0xDEADBEEF
	sw $t0, MB_DATA_LO($s0)

	lw $t0, STATUS($s1)
	andi $t0, $t0, STATUS_RX_AVAIL
	beqz $t0, failure
	nop

	lw $t0, MB_DATA_LO($s1)
	li $t1, 0x0000BEEF
	bne $t0, $t1, failure
	nop

	lw $t0, MB_DATA_HI($s1)
	bnez $t0, failure
	nop

	lw $t0, MB_LAST_DLC($s1)
	li $t1, 2
	bne $t0, $t1, failure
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
