/*
 * CAN loopback test.
 *
 * Single dcan controller in loopback mode: TX a frame, receive it back,
 * verify the data, and print 'OK' to the printer.  Any mismatch halts
 * without printing, so the guest.expected check catches the failure.
 *
 * Register offsets (from dcan.h):
 *   0x00  MASTER       0x04  STATUS       0x08  MB_CONFIG
 *   0x0C  MB_DATA_LO   0x10  MB_DATA_HI   0x14  MB_ID
 *   0x18  MB_DLC       0x2C  MB_LAST_ID   0x30  MB_LAST_DLC
 *
 * Bit definitions:
 *   MASTER:    ENABLE=0x01  RESET=0x02  LOOPBACK=0x08
 *   STATUS:    BUSY=0x01   RX_AVAIL=0x08  TX_DONE=0x10
 *   MB_CONFIG: TX=0x01  RX=0x02  ACTIVE=0x04
 */

.text
.set noat
.set noreorder
.ent __start

/* Device base addresses (kseg0 mapping of physical addresses). */
#define PRINTER   0x90000000
#define CAN0      0x90001000

/* MASTER register bits. */
#define MASTER_ENABLE   0x01
#define MASTER_RESET    0x02
#define MASTER_LOOPBACK 0x08

/* STATUS register bits. */
#define STATUS_BUSY     0x01
#define STATUS_RX_AVAIL 0x08

/* MB_CONFIG register bits. */
#define MB_TX_ACTIVE    0x05    /* TX | ACTIVE */
#define MB_RX_ACTIVE    0x06    /* RX | ACTIVE */

/* Test frame. */
#define TEST_ID         0x42
#define TEST_DLC        4
#define TEST_DATA       0xDEADBEEF

__start:
	nop

	/* $s0 = CAN0 base, $s1 = printer base */
	la $s0, CAN0
	la $s1, PRINTER

	/* ---- Reset controller ---- */
	li $t0, MASTER_RESET
	sw $t0, 0x00($s0)
.Lwait_reset:
	lw $t0, 0x04($s0)
	andi $t0, $t0, STATUS_BUSY
	bnez $t0, .Lwait_reset
	nop

	/* ---- Enable with loopback ---- */
	li $t0, (MASTER_ENABLE | MASTER_LOOPBACK)
	sw $t0, 0x00($s0)

	/* ---- Configure mailbox 0 for TX ---- */
	li $t0, MB_TX_ACTIVE
	sw $t0, 0x08($s0)

	/* ---- Set frame ID and DLC ---- */
	li $t0, TEST_ID
	sw $t0, 0x14($s0)
	li $t0, TEST_DLC
	sw $t0, 0x18($s0)

	/* ---- Write data — triggers transmission ---- */
	li $t0, TEST_DATA
	sw $t0, 0x0C($s0)

	/* ---- Switch mailbox to RX ---- */
	li $t0, MB_RX_ACTIVE
	sw $t0, 0x08($s0)

	/* ---- Poll for looped-back frame ---- */
.Lwait_rx:
	lw $t0, 0x04($s0)
	andi $t0, $t0, STATUS_RX_AVAIL
	beqz $t0, .Lwait_rx
	nop

	/* ---- Read received data (dequeues frame) ---- */
	lw $t1, 0x0C($s0)

	/* ---- Verify data matches what we sent ---- */
	li $t2, TEST_DATA
	bne $t1, $t2, .Lfail
	nop

	/* ---- Verify LAST_ID ---- */
	lw $t1, 0x2C($s0)
	li $t2, TEST_ID
	bne $t1, $t2, .Lfail
	nop

	/* ---- Verify LAST_DLC ---- */
	lw $t1, 0x30($s0)
	li $t2, TEST_DLC
	bne $t1, $t2, .Lfail
	nop

	/* ---- All checks passed — print "OK\n" ---- */
	li $t0, 'O'
	sw $t0, 0($s1)
	li $t0, 'K'
	sw $t0, 0($s1)
	li $t0, 0x0A
	sw $t0, 0($s1)

.Lhalt:
	.insn
	.word 0x28
	nop

.Lfail:
	/* Print "FAIL\n" then halt. */
	li $t0, 'F'
	sw $t0, 0($s1)
	li $t0, 'A'
	sw $t0, 0($s1)
	li $t0, 'I'
	sw $t0, 0($s1)
	li $t0, 'L'
	sw $t0, 0($s1)
	li $t0, 0x0A
	sw $t0, 0($s1)
	.insn
	.word 0x28
	nop

.end __start
