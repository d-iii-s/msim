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
 */

#include <inttypes.h>
#include <stdbool.h>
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
    uint32_t mb_id; /**< Head-of-queue frame ID (peek shadow) */
    uint32_t mb_dlc; /**< Head-of-queue frame DLC (peek shadow) */
    uint32_t mb_last_id; /**< ID of most recently dequeued frame */
    uint32_t mb_last_dlc; /**< DLC of most recently dequeued frame */
    uint32_t mb_filter; /**< RX ID filter value */
    uint32_t mb_filter_mask; /**< RX ID filter mask (1=must match) */
    dcan_rx_queue_t rx_queue;
} dcan_mailbox_t;

typedef struct {
    ptr36_t addr; /**< Base register address */
    unsigned int intno; /**< Interrupt number (CPU IRQ line) */
    unsigned int node_id; /**< Node identity (set at creation, distinct from intno) */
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
    char *bus_name;
    can_bus_t *bus;
    can_bus_node_t *bus_node;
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

            // Skip mailboxes not in active RX mode
            if (!(mb->mb_config & MB_CONFIG_RX) || !(mb->mb_config & MB_CONFIG_ACTIVE)) {
                continue;
            }

            has_rx_mailbox = true;

            //
            // Apply ID filter: if a mask is set, only accept matching frames.
            // Filter logic: (frame_id & mask) == (filter & mask)
            //
            if (mb->mb_filter_mask != 0) {
                uint32_t frame_id = frame->id;
                if ((frame_id & mb->mb_filter_mask) != (mb->mb_filter & mb->mb_filter_mask)) {
                    continue; /* Frame does not match this mailbox's filter */
                }
            }

            // Drop frame if this mailbox's RX queue is full
            if (rx_queue_full(&mb->rx_queue)) {
                if (data->bus != NULL) {
                    data->bus->stats.dropped_frames++;
                }
                continue;
            }

            rx_queue_push(&mb->rx_queue, frame);
            data->rx_count++;
            any_received = true;

            // Pre-populate shadow registers when this is the first queued frame
            if (mb->rx_queue.count == 1) {
                mb->mb_id = frame->id | frame->flags;
                mb->mb_dlc = frame->dlc;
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
        dcan_mailbox_t *mb = &data->mb[0];
        if (!rx_queue_full(&mb->rx_queue)) {
            rx_queue_push(&mb->rx_queue, frame);
            data->rx_count++;
            any_received = true;
            if (mb->rx_queue.count == 1) {
                mb->mb_id = frame->id | frame->flags;
                mb->mb_dlc = frame->dlc;
            }
        } else if (data->bus != NULL) {
            data->bus->stats.dropped_frames++;
        }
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

    //
    // Optional node_id — an explicit identity for the node, independent of
    // the interrupt number.  Defaults to intno for backward compatibility
    // with configurations that omit it.
    // Syntax: add dcan <name> <addr> <intno> [<node_id>] [<bus>]
    //
    uint64_t _node_id = _intno;
    if (parm_type(parm) == tt_uint) {
        _node_id = parm_uint_next(&parm);
    }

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
    data->node_id = (unsigned int) _node_id;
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

    data->bus_name = safe_strdup(bus_name);
    data->bus = can_bus_get_or_create(bus_name);
    data->bus_node = can_bus_register(data->bus, dcan_rx_callback, data);

    printf("CAN controller \"%s\" at %#" PRIx64 " intr %u node_id %u bus \"%s\"\n",
            dev->name, data->addr, data->intno, data->node_id, data->bus_name);

    return true;
}

static bool dcan_info(token_t *parm, device_t *dev)
{
    dcan_data_t *data = (dcan_data_t *) dev->data;

    printf("[address    ] [int] [bus       ] [master] [status] [mb_sel]\n");
    printf("%#12" PRIx64 " %-5u %-11s %#08x %#08x %7u\n",
            data->addr, data->intno, data->bus_name,
            data->master, data->status, data->mb_select);

    printf("\n  [mb] [config] [id      ] [dlc] [filter  ] [fmask   ] [rx_q]\n");
    for (unsigned int i = 0; i < DCAN_NUM_MAILBOXES; i++) {
        dcan_mailbox_t *mb = &data->mb[i];
        printf("  %s%u   %#06x  %#010x %4u  %#010x %#010x %5u\n",
                (i == data->mb_select) ? "*" : " ",
                i, mb->mb_config, mb->mb_id, mb->mb_dlc,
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

    if (data->bus != NULL && data->bus_node != NULL) {
        can_bus_unregister(data->bus, data->bus_node);
        data->bus_node = NULL;
    }

    safe_free(data->bus_name);
    safe_free(dev->data);
}

static void dcan_read32(unsigned int procno, device_t *dev, ptr36_t addr,
        uint32_t *val)
{
    ASSERT(dev != NULL);
    ASSERT(val != NULL);

    dcan_data_t *data = (dcan_data_t *) dev->data;

    // Ignore accesses outside this device's register window
    if (addr < data->addr || addr >= data->addr + REGISTER_LIMIT) {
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

    case REGISTER_MB_DATA_LO: {
        // In TX mode just return the last written TX value
        if (mb->mb_config & MB_CONFIG_TX) {
            *val = mb->mb_data_lo;
            break;
        }
        //
        // In RX mode: dequeue the head frame and return its low 4 bytes.
        // Shadow registers (MB_ID, MB_DLC) are updated with the popped
        // frame so the driver can read them immediately after MB_DATA.
        // If more frames remain in the queue the next read will advance
        // the shadows again.
        //
        can_frame_t frame;
        if (rx_queue_pop(&mb->rx_queue, &frame)) {
            mb->mb_data_lo = frame.data[0]
                    | ((uint32_t) frame.data[1] << 8)
                    | ((uint32_t) frame.data[2] << 16)
                    | ((uint32_t) frame.data[3] << 24);
            mb->mb_data_hi = frame.data[4]
                    | ((uint32_t) frame.data[5] << 8)
                    | ((uint32_t) frame.data[6] << 16)
                    | ((uint32_t) frame.data[7] << 24);

            //
            // MB_LAST_ID / MB_LAST_DLC capture the just-dequeued frame so
            // the driver can identify it after calling MB_DATA_LO read.
            //
            mb->mb_last_id = frame.id | frame.flags;
            mb->mb_last_dlc = frame.dlc;

            //
            // MB_ID / MB_DLC (peek registers) advance to the new queue head
            // so the driver can inspect the next waiting frame before
            // consuming it.  If the queue is now empty they retain the last
            // values; the driver must not read them when rx_available is
            // false.
            //
            if (!rx_queue_empty(&mb->rx_queue)) {
                const can_frame_t *head = &mb->rx_queue.frames[mb->rx_queue.head];
                mb->mb_id = head->id | head->flags;
                mb->mb_dlc = head->dlc;
            }

            if (rx_queue_empty(&mb->rx_queue)) {
                // Check if ANY mailbox still has frames
                bool any_avail = false;
                for (unsigned int i = 0; i < DCAN_NUM_MAILBOXES; i++) {
                    if (!rx_queue_empty(&data->mb[i].rx_queue)) {
                        any_avail = true;
                        break;
                    }
                }
                if (!any_avail) {
                    data->status &= ~(STATUS_RX_AVAIL | STATUS_INT_PENDING);
                    cpu_interrupt_down(get_cpu(procno), data->intno);
                }
            }
        }
        *val = mb->mb_data_lo;
        break;
    }

    case REGISTER_MB_DATA_HI:
        *val = mb->mb_data_hi;
        break;

    case REGISTER_MB_ID:
        *val = mb->mb_id;
        break;

    case REGISTER_MB_DLC:
        *val = mb->mb_dlc;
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
        *val = (uint32_t) data->node_id;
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

    // Ignore accesses outside this device's register window
    if (addr < data->addr || addr >= data->addr + REGISTER_LIMIT) {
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
        break;

    case REGISTER_STATUS:
        // Writing clears the writable status bits (W1C style)
        data->status &= ~(val & (STATUS_INT_PENDING | STATUS_RX_AVAIL | STATUS_TX_DONE));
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
        if ((mb->mb_config & MB_CONFIG_TX)
                && (mb->mb_config & MB_CONFIG_ACTIVE)
                && (data->master & MASTER_ENABLE)) {

            // Build the CAN frame
            can_frame_t frame;
            frame.flags = mb->mb_id & (CAN_FRAME_EFF | CAN_FRAME_RTR);
            frame.id = mb->mb_id & (frame.flags & CAN_FRAME_EFF ? CAN_EXT_ID_MAX : CAN_STD_ID_MAX);
            frame.dlc = (uint8_t) mb->mb_dlc;

            // Pack low 4 bytes
            frame.data[0] = (uint8_t) (mb->mb_data_lo & 0xFF);
            frame.data[1] = (uint8_t) ((mb->mb_data_lo >> 8) & 0xFF);
            frame.data[2] = (uint8_t) ((mb->mb_data_lo >> 16) & 0xFF);
            frame.data[3] = (uint8_t) ((mb->mb_data_lo >> 24) & 0xFF);
            // Pack high 4 bytes
            frame.data[4] = (uint8_t) (mb->mb_data_hi & 0xFF);
            frame.data[5] = (uint8_t) ((mb->mb_data_hi >> 8) & 0xFF);
            frame.data[6] = (uint8_t) ((mb->mb_data_hi >> 16) & 0xFF);
            frame.data[7] = (uint8_t) ((mb->mb_data_hi >> 24) & 0xFF);

            // Transmit on the shared bus
            if (data->master & MASTER_LOOPBACK) {
                can_bus_transmit_loopback(data->bus, &frame);
            } else {
                can_bus_transmit(data->bus, data->bus_node, &frame);
            }

            data->tx_count++;
            data->status |= STATUS_TX_DONE;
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
