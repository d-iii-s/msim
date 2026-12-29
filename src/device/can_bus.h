/*
 * Copyright (c) 2025 Samuel Koribanic
 * All rights reserved.
 *
 * Distributed under the terms of GPL.
 *
 *
 *  CAN Bus Core - Shared object-layer bus infrastructure
 *
 *  Connects CAN devices on a named virtual CAN bus.  Communication is
 *  handled at the object layer (complete frames), not at the physical/bit
 *  level.
 *
 */

#ifndef CAN_BUS_H_
#define CAN_BUS_H_

#include <stdbool.h>
#include <stdint.h>

#include "../list.h"

/* Frame flags, at the same positions as in canid_t of Linux SocketCAN */

/** Extended frame format: 29-bit ID instead of 11-bit */
#define CAN_FRAME_EFF 0x80000000U
/** Remote transmission request */
#define CAN_FRAME_RTR 0x40000000U
/** Error frame */
#define CAN_FRAME_ERR 0x20000000U

/** Maximum standard (11-bit) CAN ID */
#define CAN_STD_ID_MAX 0x7FFU
/** Maximum extended (29-bit) CAN ID */
#define CAN_EXT_ID_MAX 0x1FFFFFFFU

/** Maximum payload bytes in one CAN frame */
#define CAN_MAX_DLC 8U

/**
 * Object-layer CAN frame.
 *
 * The id field carries the raw 11- or 29-bit identifier.
 * The flags field carries CAN_FRAME_EFF / RTR / ERR bits.
 */
typedef struct {
    uint32_t id; /**< CAN identifier (11-bit or 29-bit) */
    uint32_t flags; /**< Frame flags: EFF, RTR, ERR */
    uint8_t dlc; /**< Data length code (0-8) */
    uint8_t data[CAN_MAX_DLC]; /**< Frame payload */
} can_frame_t;

/**
 * Callback invoked when a frame arrives at a node.
 *
 * The callback is invoked before the function that sends the frame returns.
 * If a callback sends a frame, it can be invoked again before it returns.
 */
typedef void (*can_rx_callback_t)(void *ctx, const can_frame_t *frame);

/**
 * A node registered on a CAN bus.
 *
 * The caller provides the memory for the node, usually as a member of the
 * structure with the state of the device. The node must stay at the same
 * address until it is unregistered, and can only be on one bus at a time.
 *
 * item_t MUST be the first field so the list for_each macro works.
 */
typedef struct can_bus_node {
    item_t item; /**< List linkage (must be first) */
    can_rx_callback_t rx_callback; /**< Called on incoming frame */
    void *ctx; /**< Opaque context passed to callback */
} can_bus_node_t;

/**
 * A named CAN bus instance.
 *
 * Multiple devices share one bus by using the same bus name in their
 * configuration.  Created on demand via can_bus_get_or_create().
 */
typedef struct can_bus can_bus_t;

/**
 * Set the identifier and the flags of a frame.
 *
 * Discards the bits that are not valid for the given frame format.
 *
 * @param frame  Frame to change.
 * @param id     Identifier combined with the EFF, RTR, and ERR flags.
 */
static inline void can_frame_set_id_with_flags(can_frame_t *frame, uint32_t id)
{
    frame->flags = id & (CAN_FRAME_EFF | CAN_FRAME_RTR | CAN_FRAME_ERR);
    frame->id = id & ((id & CAN_FRAME_EFF) ? CAN_EXT_ID_MAX : CAN_STD_ID_MAX);
}

/** Return the identifier of a frame combined with the flags. */
static inline uint32_t can_frame_get_id_with_flags(const can_frame_t *frame)
{
    return frame->id | frame->flags;
}

/**
 * Set a 32-bit part of the frame payload.
 *
 * @param frame  Frame to change.
 * @param index  0 for data bytes 0 to 3, 1 for data bytes 4 to 7.
 * @param value  The bytes, starting with the least significant one.
 */
static inline void can_frame_set_data32(can_frame_t *frame, unsigned int index,
        uint32_t value)
{
    uint8_t *bytes = &frame->data[index * sizeof(value)];

    for (unsigned int i = 0; i < sizeof(value); i++) {
        bytes[i] = (uint8_t) (value >> (8 * i));
    }
}

/** Return a 32-bit part of the frame payload, see can_frame_set_data32(). */
static inline uint32_t can_frame_get_data32(const can_frame_t *frame,
        unsigned int index)
{
    uint32_t value = 0;
    const uint8_t *bytes = &frame->data[index * sizeof(value)];

    for (unsigned int i = 0; i < sizeof(value); i++) {
        value |= (uint32_t) bytes[i] << (8 * i);
    }

    return value;
}

/**
 * Set the payload bytes beyond the length of the frame to zero.
 *
 * Receivers can copy all 8 bytes, but a real bus does not transfer the
 * unused ones.
 */
static inline void can_frame_clear_unused_data(can_frame_t *frame)
{
    for (unsigned int i = frame->dlc; i < CAN_MAX_DLC; i++) {
        frame->data[i] = 0;
    }
}

/**
 * Get an existing bus by name or create a new one.
 *
 * @param name  Human-readable bus name (e.g. "default").
 * @return      Pointer to the bus; never NULL (aborts on OOM).
 */
extern can_bus_t *can_bus_get_or_create(const char *name);

/** Return the name of a bus. */
extern const char *can_bus_get_name(const can_bus_t *bus);

/**
 * Register a node on a bus.
 *
 * @param bus   The bus to attach to.
 * @param node  The node to register, does not need to be initialized.
 * @param cb    Callback invoked for each received frame.
 * @param ctx   Opaque value forwarded to cb.
 */
extern void can_bus_register(can_bus_t *bus, can_bus_node_t *node,
        can_rx_callback_t cb, void *ctx);

/**
 * Unregister a node from the bus.
 *
 * @param bus   Bus the node belongs to.
 * @param node  Node registered using can_bus_register().
 */
extern void can_bus_unregister(can_bus_t *bus, can_bus_node_t *node);

/**
 * Broadcast a frame to every OTHER node on the bus (normal operation).
 *
 * The sender does not receive its own frame; use can_bus_transmit_loopback()
 * for that.
 *
 * @param bus     Bus to transmit on.
 * @param sender  The sending node (excluded from delivery).
 * @param frame   Frame to broadcast.
 */
extern void can_bus_transmit(can_bus_t *bus, can_bus_node_t *sender,
        const can_frame_t *frame);

/**
 * Send a received frame back to every OTHER node on the bus.
 *
 * Only call this function from the callback for received frames. Echoes from
 * other nodes are not sent back, so several echo nodes can use the same bus.
 *
 * @param bus     Bus to transmit on.
 * @param sender  The node that sends the echo (excluded from delivery).
 * @param frame   The received frame.
 * @return        True if the frame was sent back; false if it is an echo.
 */
extern bool can_bus_echo(can_bus_t *bus, can_bus_node_t *sender,
        const can_frame_t *frame);

/**
 * Broadcast a frame to ALL nodes, including the sender (loopback mode).
 *
 * Used when a controller also receives the frames that it transmits.
 *
 * @param bus    Bus to transmit on.
 * @param frame  Frame to broadcast.
 */
extern void can_bus_transmit_loopback(can_bus_t *bus,
        const can_frame_t *frame);

/**
 * Count a frame that a node could not accept.
 *
 * @param bus  Bus that delivered the frame.
 */
extern void can_bus_count_dropped_frame(can_bus_t *bus);

/**
 * Print statistics for all known CAN buses to stdout.
 */
extern void can_bus_print_all_stats(void);

/**
 * Release all bus instances (called at simulator shutdown, after removing
 * all devices).
 */
extern void can_bus_cleanup(void);

#endif /* CAN_BUS_H_ */
