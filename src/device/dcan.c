/*
 * Copyright (c) 2025 Samuel Koribanic
 * All rights reserved.
 *
 * Distributed under the terms of GPL.
 *
 *
 *  CAN Controller Device (dcan)
 *
 *  Emulates a simplified CAN controller at the object layer.  One or more
 *  dcan instances can be placed on a named CAN bus (default: "default").
 *  Frames written to MB_DATA_LO are broadcast to all other nodes on the bus.
 *  When MASTER_LOOPBACK is set the frame is also delivered to the own RX
 *  queue – useful for single-controller loopback tests.
 *
 *  MSIM configuration syntax:
 *    add dcan <name> <addr> <intno> [<bus>]
 *
 *  Example:
 *    add dcan can0  0x91000000  1  default
 *    add dcan can1  0x92000000  2  default
 *
 *  Register map (each register is 32-bit, 4-byte aligned):
 *
 *    Offset  Name          Access  Description
 *    0x00    MASTER        R/W     Master control register
 *    0x04    STATUS        R/(W)   Status register (write to clear INT_PENDING
 *                                  and TX_DONE)
 *    0x08    MB_CONFIG     R/W     Mailbox mode configuration
 *    0x0C    MB_DATA_LO    R/W     Low 32 bits of frame data
 *                                  Write triggers TX when MB_CONFIG_TX set.
 *                                  Read dequeues the head frame and updates
 *                                  MB_LAST_ID/MB_LAST_DLC to the frame just
 *                                  dequeued (post-receive identification).
 *    0x10    MB_DATA_HI    R/W     High 32 bits of frame data
 *    0x14    MB_ID         R/W     Write sets the ID of the frame to send.
 *                                  Read returns the written value when
 *                                  MB_CONFIG_TX set, otherwise the ID of the
 *                                  head frame in the RX queue (peek).
 *    0x18    MB_DLC        R/W     DLC, used in the same way as MB_ID.
 *    0x1C    MB_FILTER     R/W     RX ID filter value
 *    0x20    MB_FMASK      R/W     RX ID filter mask (1 = must match)
 *    0x24    MB_SELECT     R/W     Active mailbox index (0–DCAN_NUM_MAILBOXES-1)
 *    0x28    NODE_ID       R       Node identifier, equal to the interrupt number.
 *    0x2C    MB_LAST_ID    R       CAN ID of the most recently dequeued frame.
 *                                  Updated when MB_DATA_LO is read in RX mode.
 *    0x30    MB_LAST_DLC   R       DLC of the most recently dequeued frame.
 *                                  Updated at the same time as MB_LAST_ID.
 *    0x34    (limit)
 *
 */

#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../assert.h"
#include "../fault.h"
#include "../parser.h"
#include "../text.h"
#include "../utils.h"
#include "can_bus.h"
#include "cpu/general_cpu.h"
#include "dcan.h"
#include "device.h"

/* Register offsets */
#define REGISTER_MASTER 0x00 /**< Master control register */
#define REGISTER_STATUS 0x04 /**< Status register */
#define REGISTER_MB_CONFIG 0x08 /**< Mailbox configuration register */
#define REGISTER_MB_DATA_LO 0x0C /**< Frame data low 32 bits */
#define REGISTER_MB_DATA_HI 0x10 /**< Frame data high 32 bits */
#define REGISTER_MB_ID 0x14 /**< ID of the frame to send, or of the head frame */
#define REGISTER_MB_DLC 0x18 /**< DLC of the frame to send, or of the head frame */
#define REGISTER_MB_FILTER 0x1C /**< RX ID filter value */
#define REGISTER_MB_FMASK 0x20 /**< RX ID filter mask */
#define REGISTER_MB_SELECT 0x24 /**< Active mailbox selector (0–3) */
#define REGISTER_NODE_ID 0x28 /**< Node identifier (read-only) */
#define REGISTER_MB_LAST_ID 0x2C /**< ID of most recently dequeued frame */
#define REGISTER_MB_LAST_DLC 0x30 /**< DLC of most recently dequeued frame */
#define REGISTER_LIMIT 0x34 /**< Size of the register block */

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

#define DCAN_RX_QUEUE_SIZE 8 /**< Capacity of the per-mailbox RX queue */

typedef struct {
    can_frame_t frames[DCAN_RX_QUEUE_SIZE];
    unsigned int head; /**< Index of next frame to read */
    unsigned int tail; /**< Index of next free slot */
    unsigned int count; /**< Number of frames currently stored */
} dcan_rx_queue_t;

/** State of a mailbox */
typedef struct {
    uint32_t mb_config; /**< MB_CONFIG register */
    uint32_t mb_data_lo; /**< TX data low 32 bits / last dequeued data_lo */
    uint32_t mb_data_hi; /**< TX data high 32 bits / last dequeued data_hi */
    uint32_t mb_id; /**< ID of the frame to send */
    uint32_t mb_dlc; /**< DLC of the frame to send */
    uint32_t mb_last_id; /**< ID of most recently dequeued frame */
    uint32_t mb_last_dlc; /**< DLC of most recently dequeued frame */
    uint32_t mb_filter; /**< RX ID filter value */
    uint32_t mb_filter_mask; /**< RX ID filter mask (1=must match) */
    dcan_rx_queue_t rx_queue;
} dcan_mailbox_t;

typedef struct {
    ptr36_t addr; /**< Base register address */
    unsigned int intno; /**< Interrupt number (CPU IRQ line) */
    unsigned int last_cpu; /**< Last processor number that accessed us */

    /* Global registers */
    uint32_t master; /**< MASTER control register */
    uint32_t status; /**< STATUS register */
    uint32_t mb_select; /**< Active mailbox index (0..DCAN_NUM_MAILBOXES-1) */

    /* Mailboxes */
    dcan_mailbox_t mb[DCAN_NUM_MAILBOXES];

    /* Statistics */
    uint64_t tx_count;
    uint64_t rx_count;

    /* Bus connection */
    can_bus_t *bus;
    can_bus_node_t bus_node;
} dcan_data_t;

static bool rx_queue_empty(const dcan_rx_queue_t *q)
{
    return q->count == 0;
}

static bool rx_queue_full(const dcan_rx_queue_t *q)
{
    return q->count >= DCAN_RX_QUEUE_SIZE;
}

/**
 * Push a frame into the RX queue in CAN priority order (lower ID first).
 * Drops the frame silently if the queue is full.
 */
static void rx_queue_push(dcan_rx_queue_t *q, const can_frame_t *frame)
{
    if (rx_queue_full(q)) {
        return;
    }

    //
    // Find insertion point: walk from tail backwards to maintain
    // lowest-ID-first ordering (CAN arbitration priority).
    //
    unsigned int pos = q->tail;
    unsigned int moved = 0;

    while (moved < q->count) {
        unsigned int prev = (pos + DCAN_RX_QUEUE_SIZE - 1) % DCAN_RX_QUEUE_SIZE;
        if (q->frames[prev].id <= frame->id) {
            break; /* Existing frame has equal or higher priority */
        }
        q->frames[pos] = q->frames[prev];
        pos = prev;
        moved++;
    }

    q->frames[pos] = *frame;
    q->tail = (q->tail + 1) % DCAN_RX_QUEUE_SIZE;
    q->count++;
}

/** Dequeue the head frame. Returns false if empty. */
static bool rx_queue_pop(dcan_rx_queue_t *q, can_frame_t *out)
{
    if (rx_queue_empty(q)) {
        return false;
    }
    *out = q->frames[q->head];
    q->head = (q->head + 1) % DCAN_RX_QUEUE_SIZE;
    q->count--;
    return true;
}

/** Return the head frame without dequeuing it. The queue must not be empty. */
static const can_frame_t *rx_queue_head(const dcan_rx_queue_t *q)
{
    ASSERT(!rx_queue_empty(q));
    return &q->frames[q->head];
}

/** Check if a driver configured the mailbox for sending. */
static bool mailbox_is_in_tx_mode(const dcan_mailbox_t *mb)
{
    return (mb->mb_config & MB_CONFIG_TX) != 0;
}

/** Check if a received frame waits in the RX queue of the mailbox. */
static bool mailbox_has_frame(const dcan_mailbox_t *mb)
{
    return !rx_queue_empty(&mb->rx_queue);
}

/** Value of the MB_ID register when read. */
static uint32_t mailbox_id(const dcan_mailbox_t *mb)
{
    if (mailbox_is_in_tx_mode(mb) || !mailbox_has_frame(mb)) {
        return mb->mb_id;
    }

    const can_frame_t *head = rx_queue_head(&mb->rx_queue);
    return can_frame_get_id_with_flags(head);
}

/** Value of the MB_DLC register when read. */
static uint32_t mailbox_dlc(const dcan_mailbox_t *mb)
{
    if (mailbox_is_in_tx_mode(mb) || !mailbox_has_frame(mb)) {
        return mb->mb_dlc;
    }

    const can_frame_t *head = rx_queue_head(&mb->rx_queue);
    return head->dlc;
}

/** Check if a driver configured the mailbox for receiving. */
static bool mailbox_is_receiving(const dcan_mailbox_t *mb)
{
    return (mb->mb_config & MB_CONFIG_RX) && (mb->mb_config & MB_CONFIG_ACTIVE);
}

/** Check if the filter of the mailbox accepts the frame. */
static bool mailbox_accepts(const dcan_mailbox_t *mb, const can_frame_t *frame)
{
    return (frame->id & mb->mb_filter_mask) == (mb->mb_filter & mb->mb_filter_mask);
}

/** Store a frame in a mailbox. Returns false if the RX queue is full. */
static bool dcan_store_frame(dcan_data_t *data, dcan_mailbox_t *mb,
        const can_frame_t *frame)
{
    if (rx_queue_full(&mb->rx_queue)) {
        can_bus_count_dropped_frame(data->bus);
        return false;
    }

    rx_queue_push(&mb->rx_queue, frame);
    data->rx_count++;
    return true;
}

/** Receive a frame from the bus. */
static void dcan_rx_callback(void *ctx, const can_frame_t *frame)
{
    dcan_data_t *data = (dcan_data_t *) ctx;

    //
    // Frames are normally accepted only when MASTER_ENABLE is set.
    //
    // Educational pre-staging exception: if no mailbox is explicitly
    // configured for RX (the fallback path below), frames are queued in
    // mailbox 0 regardless of MASTER_ENABLE.  This is non-standard
    // behaviour that does not exist in real CAN controllers; it is
    // provided solely as a test convenience so that a dvcan node can
    // inject frames before the CPU driver has initialised the controller.
    // Tests that require strict hardware semantics should use the
    // dsocketcan bridge with timing-based frame injection instead.
    //
    bool enabled = (data->master & MASTER_ENABLE) != 0;

    bool any_received = false;

    //
    // Try to deliver to RX-configured mailboxes whose filter matches.
    // Only when the controller is enabled by the driver.
    //
    bool has_rx_mailbox = false;
    if (enabled) {
        for (unsigned int i = 0; i < DCAN_NUM_MAILBOXES; i++) {
            dcan_mailbox_t *mb = &data->mb[i];

            if (!mailbox_is_receiving(mb)) {
                continue;
            }

            has_rx_mailbox = true;

            if (mailbox_accepts(mb, frame) && dcan_store_frame(data, mb, frame)) {
                any_received = true;
            }
        }
    }

    //
    // Fallback: if no mailbox is explicitly RX-configured, deliver to
    // mailbox 0 unconditionally.  This preserves backward compatibility
    // with single-mailbox loopback tests that configure TX-only and
    // switch to RX later to read back frames.
    //
    if (!has_rx_mailbox) {
        any_received = dcan_store_frame(data, &data->mb[0], frame);
    }

    if (any_received) {
        // Signal frame availability
        data->status |= STATUS_RX_AVAIL | STATUS_INT_PENDING;

        if (data->master & MASTER_INT_ENABLE) {
            cpu_interrupt_up(get_cpu(data->last_cpu), data->intno);
        }
    }
}

static bool dcan_init(token_t *parm, device_t *dev)
{
    parm_next(&parm);
    uint64_t _addr = parm_uint_next(&parm);
    uint64_t _intno = parm_uint_next(&parm);

    // Optional bus name (defaults to "default")
    const char *bus_name = "default";
    if (parm_type(parm) == tt_str) {
        bus_name = parm_str(parm);
    }

    if (!phys_range(_addr)) {
        error("Physical memory address out of range");
        return false;
    }

    if (!phys_range(_addr + (uint64_t) REGISTER_LIMIT)) {
        error("Invalid address, registers would exceed the physical memory range");
        return false;
    }

    ptr36_t addr = _addr;

    if (!ptr36_dword_aligned(addr)) {
        error("Physical memory address must be 8-byte aligned");
        return false;
    }

    if (_intno > MAX_INTRS) {
        error("%s", txt_intnum_range);
        return false;
    }

    dcan_data_t *data = safe_malloc_t(dcan_data_t);
    dev->data = data;

    data->addr = addr;
    data->intno = (unsigned int) _intno;
    data->last_cpu = 0;
    data->master = 0;
    data->status = 0;
    data->mb_select = 0;
    data->tx_count = 0;
    data->rx_count = 0;

    // Initialize all mailboxes
    for (unsigned int i = 0; i < DCAN_NUM_MAILBOXES; i++) {
        memset(&data->mb[i], 0, sizeof(dcan_mailbox_t));
    }

    data->bus = can_bus_get_or_create(bus_name);
    can_bus_register(data->bus, &data->bus_node, dcan_rx_callback, data);

    printf("CAN controller \"%s\" at %#" PRIx64 " intr %u node_id %u bus \"%s\"\n",
            dev->name, data->addr, data->intno, data->intno, can_bus_get_name(data->bus));

    return true;
}

static bool dcan_info(token_t *parm, device_t *dev)
{
    dcan_data_t *data = (dcan_data_t *) dev->data;

    printf("[address    ] [int] [bus       ] [master] [status] [mb_sel]\n");
    printf("%#12" PRIx64 " %-5u %-11s %#08x %#08x %7u\n",
            data->addr, data->intno, can_bus_get_name(data->bus),
            data->master, data->status, data->mb_select);

    printf("\n  [mb] [config] [id      ] [dlc] [filter  ] [fmask   ] [rx_q]\n");
    for (unsigned int i = 0; i < DCAN_NUM_MAILBOXES; i++) {
        dcan_mailbox_t *mb = &data->mb[i];
        printf("  %s%u   %#06x  %#010x %4u  %#010x %#010x %5u\n",
                (i == data->mb_select) ? "*" : " ",
                i, mb->mb_config, mailbox_id(mb), mailbox_dlc(mb),
                mb->mb_filter, mb->mb_filter_mask, mb->rx_queue.count);
    }

    return true;
}

static bool dcan_stat(token_t *parm, device_t *dev)
{
    dcan_data_t *data = (dcan_data_t *) dev->data;

    unsigned int total_rx_queued = 0;
    for (unsigned int i = 0; i < DCAN_NUM_MAILBOXES; i++) {
        total_rx_queued += data->mb[i].rx_queue.count;
    }

    printf("[tx count          ] [rx count          ] [rx queued]\n");
    printf("%20" PRIu64 " %20" PRIu64 " %10u\n",
            data->tx_count, data->rx_count, total_rx_queued);

    printf("\nBus statistics:\n");
    can_bus_print_all_stats();

    return true;
}

static void dcan_done(device_t *dev)
{
    dcan_data_t *data = (dcan_data_t *) dev->data;

    can_bus_unregister(data->bus, &data->bus_node);

    safe_free(dev->data);
}

/** Check if a received frame waits in any mailbox. */
static bool dcan_has_received_frame(const dcan_data_t *data)
{
    for (unsigned int i = 0; i < DCAN_NUM_MAILBOXES; i++) {
        if (mailbox_has_frame(&data->mb[i])) {
            return true;
        }
    }

    return false;
}

/** Move the head frame from the RX queue to the registers of the mailbox. */
static void dcan_receive_frame(dcan_data_t *data, dcan_mailbox_t *mb)
{
    can_frame_t frame;
    if (!rx_queue_pop(&mb->rx_queue, &frame)) {
        return;
    }

    mb->mb_data_lo = can_frame_get_data32(&frame, 0);
    mb->mb_data_hi = can_frame_get_data32(&frame, 1);
    mb->mb_last_id = can_frame_get_id_with_flags(&frame);
    mb->mb_last_dlc = frame.dlc;

    if (!dcan_has_received_frame(data)) {
        data->status &= ~(STATUS_RX_AVAIL | STATUS_INT_PENDING);
        cpu_interrupt_down(get_cpu(data->last_cpu), data->intno);
    }
}

/** Send the frame described by the registers of the mailbox. */
static void dcan_send_frame(dcan_data_t *data, const dcan_mailbox_t *mb)
{
    can_frame_t frame;
    can_frame_set_id_with_flags(&frame, mb->mb_id & ~CAN_FRAME_ERR);
    frame.dlc = (uint8_t) mb->mb_dlc;
    can_frame_set_data32(&frame, 0, mb->mb_data_lo);
    can_frame_set_data32(&frame, 1, mb->mb_data_hi);
    can_frame_clear_unused_data(&frame);

    if (data->master & MASTER_LOOPBACK) {
        can_bus_transmit_loopback(data->bus, &frame);
    } else {
        can_bus_transmit(data->bus, &data->bus_node, &frame);
    }

    data->tx_count++;
    data->status |= STATUS_TX_DONE;
}

/** Check if the address belongs to the registers of the controller. */
static inline bool dcan_is_device_address(const dcan_data_t *data, ptr36_t addr)
{
    return addr >= data->addr && addr < data->addr + REGISTER_LIMIT;
}

static void dcan_read32(unsigned int procno, device_t *dev, ptr36_t addr,
        uint32_t *val)
{
    ASSERT(dev != NULL);
    ASSERT(val != NULL);

    dcan_data_t *data = (dcan_data_t *) dev->data;

    if (!dcan_is_device_address(data, addr)) {
        return;
    }

    data->last_cpu = procno;

    dcan_mailbox_t *mb = &data->mb[data->mb_select];

    switch (addr - data->addr) {

    case REGISTER_MASTER:
        *val = data->master;
        break;

    case REGISTER_STATUS:
        *val = data->status;
        break;

    case REGISTER_MB_CONFIG:
        *val = mb->mb_config;
        break;

    case REGISTER_MB_DATA_LO:
        // In TX mode just return the last written TX value
        if (mailbox_is_in_tx_mode(mb)) {
            *val = mb->mb_data_lo;
            break;
        }

        // In RX mode: dequeue the head frame and return its low 4 bytes.
        dcan_receive_frame(data, mb);
        *val = mb->mb_data_lo;
        break;

    case REGISTER_MB_DATA_HI:
        *val = mb->mb_data_hi;
        break;

    case REGISTER_MB_ID:
        *val = mailbox_id(mb);
        break;

    case REGISTER_MB_DLC:
        *val = mailbox_dlc(mb);
        break;

    case REGISTER_MB_FILTER:
        *val = mb->mb_filter;
        break;

    case REGISTER_MB_FMASK:
        *val = mb->mb_filter_mask;
        break;

    case REGISTER_MB_SELECT:
        *val = data->mb_select;
        break;

    case REGISTER_NODE_ID:
        *val = data->intno;
        break;

    case REGISTER_MB_LAST_ID:
        *val = mb->mb_last_id;
        break;

    case REGISTER_MB_LAST_DLC:
        *val = mb->mb_last_dlc;
        break;

    default:
        break;
    }
}

static void dcan_write32(unsigned int procno, device_t *dev, ptr36_t addr,
        uint32_t val)
{
    ASSERT(dev != NULL);

    dcan_data_t *data = (dcan_data_t *) dev->data;

    if (!dcan_is_device_address(data, addr)) {
        return;
    }

    data->last_cpu = procno;

    dcan_mailbox_t *mb = &data->mb[data->mb_select];

    switch (addr - data->addr) {

    case REGISTER_MASTER:
        data->master = val;
        if (val & MASTER_RESET) {
            // Reset: clear all state
            data->status = 0;
            data->mb_select = 0;
            for (unsigned int i = 0; i < DCAN_NUM_MAILBOXES; i++) {
                memset(&data->mb[i], 0, sizeof(dcan_mailbox_t));
            }
            cpu_interrupt_down(get_cpu(procno), data->intno);
            // Clear the reset bit so the controller is ready
            data->master &= ~MASTER_RESET;
        }

        // A frame can arrive before the program enables the interrupt.
        if (data->status & STATUS_INT_PENDING) {
            if (data->master & MASTER_INT_ENABLE) {
                cpu_interrupt_up(get_cpu(procno), data->intno);
            } else {
                cpu_interrupt_down(get_cpu(procno), data->intno);
            }
        }
        break;

    case REGISTER_STATUS:
        //
        // Writing clears the writable status bits (W1C style). RX_AVAIL is
        // not writable, because it reflects the state of the RX queues.
        //
        data->status &= ~(val & (STATUS_INT_PENDING | STATUS_TX_DONE));
        if (!(data->status & STATUS_INT_PENDING)) {
            cpu_interrupt_down(get_cpu(procno), data->intno);
        }
        break;

    case REGISTER_MB_CONFIG:
        mb->mb_config = val;
        break;

    case REGISTER_MB_DATA_HI:
        mb->mb_data_hi = val;
        break;

    case REGISTER_MB_ID:
        mb->mb_id = val;
        break;

    case REGISTER_MB_DLC:
        mb->mb_dlc = (val > CAN_MAX_DLC) ? CAN_MAX_DLC : val;
        break;

    case REGISTER_MB_DATA_LO:
        mb->mb_data_lo = val;

        // A write to MB_DATA_LO triggers transmission when TX is configured
        if (mailbox_is_in_tx_mode(mb)
                && (mb->mb_config & MB_CONFIG_ACTIVE)
                && (data->master & MASTER_ENABLE)) {
            dcan_send_frame(data, mb);
        }
        break;

    case REGISTER_MB_FILTER:
        mb->mb_filter = val;
        break;

    case REGISTER_MB_FMASK:
        mb->mb_filter_mask = val;
        break;

    case REGISTER_MB_SELECT:
        if (val < DCAN_NUM_MAILBOXES) {
            data->mb_select = val;
        }
        break;

    default:
        break;
    }
}

static cmd_t dcan_cmds[] = {
    { "init",
            (fcmd_t) dcan_init,
            DEFAULT,
            DEFAULT,
            "Initialization",
            "Initialization",
            REQ STR "name/can name" NEXT
                    REQ INT "addr/register address" NEXT
                            REQ INT "intno/interrupt number" NEXT
                                    OPT STR "bus/bus name" END },
    { "help",
            (fcmd_t) dev_generic_help,
            DEFAULT,
            DEFAULT,
            "Display this help text",
            "Display this help text",
            OPT STR "cmd/command name" END },
    { "info",
            (fcmd_t) dcan_info,
            DEFAULT,
            DEFAULT,
            "Display CAN controller state",
            "Display CAN controller state",
            NOCMD },
    { "stat",
            (fcmd_t) dcan_stat,
            DEFAULT,
            DEFAULT,
            "Display CAN controller statistics",
            "Display CAN controller statistics",
            NOCMD },
    LAST_CMD
};

device_type_t dcan = {
    .nondet = false,
    .name = "dcan",
    .brief = "CAN Controller",
    .full = "CAN controller device emulating a simplified CAN bus "
            "controller at the object layer.  Multiple instances can be "
            "connected to the same named bus for inter-controller "
            "communication.  Supports loopback mode for single-controller "
            "testing.",
    .done = dcan_done,
    .read32 = dcan_read32,
    .write32 = dcan_write32,
    .cmds = dcan_cmds
};
