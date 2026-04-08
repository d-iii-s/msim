/*
 * Copyright (c) 2025 Samuel Koribanic
 * All rights reserved.
 *
 * Distributed under the terms of GPL.
 *
 *
 *  CAN Bus Core - Shared object-layer bus infrastructure
 *
 *  Connects multiple dcan controller devices (and optionally a dsocketcan
 *  bridge) on a named virtual CAN bus.  Communication is handled at the
 *  object layer (complete frames), not at the physical/bit level.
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
    uint8_t data[8]; /**< Frame payload */
} can_frame_t;

/** Callback invoked when a frame arrives at a node */
typedef void (*can_rx_callback_t)(void *ctx, const can_frame_t *frame);

/**
 * A node (controller) registered on a CAN bus.
 *
 * item_t MUST be the first field so the list for_each macro works.
 */
typedef struct can_bus_node {
    item_t item; /**< List linkage (must be first) */
    can_rx_callback_t rx_callback; /**< Called on incoming frame */
    void *ctx; /**< Opaque context passed to callback */
} can_bus_node_t;

/** Counters maintained per bus instance. */
typedef struct {
    uint64_t tx_frames; /**< Total frames successfully transmitted */
    uint64_t dropped_frames; /**< Frames dropped (e.g. full RX queue) */
    uint64_t invalid_frames; /**< Frames rejected by validation */
} can_bus_stats_t;

/**
 * A named CAN bus instance.
 *
 * Multiple controllers share one bus by using the same bus name in their
 * configuration.  Created on demand via can_bus_get_or_create().
 */
typedef struct can_bus {
    item_t item; /**< List linkage (must be first) */
    char *name; /**< Bus name (e.g. "default", "bus0") */
    list_t nodes; /**< Registered can_bus_node_t instances */
    unsigned int node_count; /**< Number of registered nodes */
    uint64_t msg_count; /**< Total frames transmitted on this bus */
    can_bus_stats_t stats; /**< Bus-level statistics */
} can_bus_t;

/**
 * Validate a CAN frame at the object layer.
 *
 * Checks:
 *   - DLC is within 0..CAN_MAX_DLC
 *   - ID does not exceed CAN_STD_ID_MAX (SFF) or CAN_EXT_ID_MAX (EFF)
 *   - flags field contains only known bits (EFF, RTR, ERR)
 *
 * @param frame  Frame to validate.
 * @return       True if the frame is valid; false otherwise.
 */
extern bool can_frame_validate(const can_frame_t *frame);

/**
 * Get an existing bus by name or create a new one.
 *
 * @param name  Human-readable bus name (e.g. "default").
 * @return      Pointer to the bus; never NULL (aborts on OOM).
 */
extern can_bus_t *can_bus_get_or_create(const char *name);

/**
 * Register a controller node on a bus.
 *
 * @param bus  The bus to attach to.
 * @param cb   Callback invoked for each received frame.
 * @param ctx  Opaque value forwarded to cb.
 * @return     Node handle used for transmitting and unregistering.
 */
extern can_bus_node_t *can_bus_register(can_bus_t *bus,
        can_rx_callback_t cb, void *ctx);

/**
 * Unregister a node from the bus and free the node.
 *
 * @param bus   Bus the node belongs to.
 * @param node  Handle returned by can_bus_register().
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
 * Broadcast a frame to ALL nodes, including the sender (loopback mode).
 *
 * Used when a controller has MASTER_LOOPBACK set so that its own transmitted
 * frames are also delivered to its RX path.
 *
 * @param bus    Bus to transmit on.
 * @param frame  Frame to broadcast.
 */
extern void can_bus_transmit_loopback(can_bus_t *bus,
        const can_frame_t *frame);

/**
 * Print statistics for all known CAN buses to stdout.
 */
extern void can_bus_print_all_stats(void);

/**
 * Release all bus instances (called at simulator shutdown).
 */
extern void can_bus_cleanup(void);

#endif /* CAN_BUS_H_ */
