/*
 * Copyright (c) 2025 Samuel Koribanic
 * All rights reserved.
 *
 * Distributed under the terms of GPL.
 *
 *
 *  CAN Controller Device (dcan) – register definitions and declarations
 *
 *  Register map (each register is 32-bit, 4-byte aligned):
 *
 *    Offset  Name          Access  Description
 *    0x00    MASTER        R/W     Master control register
 *    0x04    STATUS        R/(W)   Status register (write to clear bits)
 *    0x08    MB_CONFIG     R/W     Mailbox mode configuration
 *    0x0C    MB_DATA_LO    R/W     Low 32 bits of frame data
 *                                  Write triggers TX when MB_CONFIG_TX set.
 *                                  Read dequeues the head frame and updates
 *                                  MB_ID/MB_DLC to the next head (peek) and
 *                                  MB_LAST_ID/MB_LAST_DLC to the frame just
 *                                  dequeued (post-receive identification).
 *    0x10    MB_DATA_HI    R/W     High 32 bits of frame data
 *    0x14    MB_ID         R       ID of the head frame in the RX queue
 *                                  (peek — valid before calling MB_DATA_LO
 *                                  read; preserved from enqueue callback).
 *    0x18    MB_DLC        R       DLC of the head frame in the RX queue
 *                                  (peek — same lifetime as MB_ID).
 *    0x1C    MB_FILTER     R/W     RX ID filter value
 *    0x20    MB_FMASK      R/W     RX ID filter mask (1 = must match)
 *    0x24    MB_SELECT     R/W     Active mailbox index (0–DCAN_NUM_MAILBOXES-1)
 *    0x28    NODE_ID       R       Node identifier set at device creation.
 *                                  Distinct from the interrupt number; set via
 *                                  the optional node_id parameter of "add dcan".
 *    0x2C    MB_LAST_ID    R       CAN ID of the most recently dequeued frame.
 *                                  Updated when MB_DATA_LO is read in RX mode.
 *    0x30    MB_LAST_DLC   R       DLC of the most recently dequeued frame.
 *                                  Updated at the same time as MB_LAST_ID.
 *    0x34    (limit)
 *
 */

#ifndef DCAN_H_
#define DCAN_H_

#include "device.h"

/* Register offsets */
#define REGISTER_MASTER 0x00 /**< Master control register */
#define REGISTER_STATUS 0x04 /**< Status register */
#define REGISTER_MB_CONFIG 0x08 /**< Mailbox configuration register */
#define REGISTER_MB_DATA_LO 0x0C /**< Frame data low 32 bits */
#define REGISTER_MB_DATA_HI 0x10 /**< Frame data high 32 bits */
#define REGISTER_MB_ID 0x14 /**< Head-of-queue frame ID (peek) */
#define REGISTER_MB_DLC 0x18 /**< Head-of-queue frame DLC (peek) */
#define REGISTER_MB_FILTER 0x1C /**< RX ID filter value */
#define REGISTER_MB_FMASK 0x20 /**< RX ID filter mask */
#define REGISTER_MB_SELECT 0x24 /**< Active mailbox selector (0–3) */
#define REGISTER_NODE_ID 0x28 /**< Node identifier (read-only) */
#define REGISTER_MB_LAST_ID 0x2C /**< ID of most recently dequeued frame */
#define REGISTER_MB_LAST_DLC 0x30 /**< DLC of most recently dequeued frame */
#define REGISTER_LIMIT 0x34 /**< Size of the register block */

/* Legacy alias so existing driver code using REGISTER_MB_DATA still works */
#define REGISTER_MB_DATA REGISTER_MB_DATA_LO

#define DCAN_NUM_MAILBOXES 4 /**< Number of mailboxes per controller */

/* Bits of the MASTER register */
#define MASTER_ENABLE 0x01 /**< Enable CAN controller */
#define MASTER_RESET 0x02 /**< Reset CAN controller */
#define MASTER_INT_ENABLE 0x04 /**< Enable interrupts */
#define MASTER_LOOPBACK 0x08 /**< Loopback: own TX frames arrive at RX */

/* Bits of the STATUS register */
#define STATUS_BUSY 0x01 /**< Controller is processing */
#define STATUS_ERROR 0x02 /**< Error occurred */
#define STATUS_INT_PENDING 0x04 /**< Interrupt pending */
#define STATUS_RX_AVAIL 0x08 /**< RX frame(s) available in queue */
#define STATUS_TX_DONE 0x10 /**< Last transmission completed */

/* Bits of the MB_CONFIG register */
#define MB_CONFIG_TX 0x01 /**< Mailbox configured for transmission */
#define MB_CONFIG_RX 0x02 /**< Mailbox configured for reception */
#define MB_CONFIG_ACTIVE 0x04 /**< Mailbox is active */

/* Bits of the MB_ID and MB_LAST_ID registers */
/** Set this bit in MB_ID to use 29-bit extended frame format */
#define MB_ID_EFF 0x80000000U
/** Set this bit in MB_ID to send a Remote Transmission Request */
#define MB_ID_RTR 0x40000000U

extern device_type_t dcan;

#endif /* DCAN_H_ */
