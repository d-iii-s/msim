/*
 * Copyright (c) 2025 Samuel Koribanic
 * All rights reserved.
 *
 * Distributed under the terms of GPL.
 *
 *
 *  CAN Bus Core - Shared object-layer bus infrastructure
 *
 */

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../assert.h"
#include "../list.h"
#include "../utils.h"
#include "can_bus.h"

/** Known flag bits */
#define CAN_FRAME_FLAG_MASK (CAN_FRAME_EFF | CAN_FRAME_RTR | CAN_FRAME_ERR)

struct can_bus {
    item_t item; /**< List linkage (must be first) */
    char *name; /**< Bus name (e.g. "default", "bus0") */
    list_t nodes; /**< Registered can_bus_node_t instances */
    unsigned int node_count; /**< Number of registered nodes */
    uint64_t tx_frames; /**< Total frames transmitted on this bus */
    uint64_t dropped_frames; /**< Frames dropped (e.g. full RX queue) */
    bool echoing; /**< The bus is delivering an echo */
};

/** Global list of all named can_bus_t instances */
static list_t bus_list = LIST_INITIALIZER;

/** Check the length, the flags, and the range of the identifier. */
static bool can_frame_is_valid(const can_frame_t *frame)
{
    // DLC must be 0..8
    if (frame->dlc > CAN_MAX_DLC) {
        return false;
    }

    // Only known flag bits are allowed
    if (frame->flags & ~CAN_FRAME_FLAG_MASK) {
        return false;
    }

    // ID range check
    if (frame->flags & CAN_FRAME_EFF) {
        if (frame->id > CAN_EXT_ID_MAX) {
            return false;
        }
    } else {
        if (frame->id > CAN_STD_ID_MAX) {
            return false;
        }
    }

    return true;
}

/** Return the bus with the given name, or NULL if there is none. */
static can_bus_t *can_bus_find(const char *name)
{
    can_bus_t *bus;
    for_each(bus_list, bus, can_bus_t)
    {
        if (strcmp(bus->name, name) == 0) {
            return bus;
        }
    }

    return NULL;
}

can_bus_t *can_bus_get_or_create(const char *name)
{
    can_bus_t *bus = can_bus_find(name);
    if (bus != NULL) {
        return bus;
    }

    bus = safe_malloc_t(can_bus_t);
    bus->name = safe_strdup(name);
    list_init(&bus->nodes);
    bus->node_count = 0;
    bus->tx_frames = 0;
    bus->dropped_frames = 0;
    bus->echoing = false;
    item_init(&bus->item);
    list_append(&bus_list, &bus->item);

    return bus;
}

const char *can_bus_get_name(const can_bus_t *bus)
{
    return bus->name;
}

void can_bus_register(can_bus_t *bus, can_bus_node_t *node,
        can_rx_callback_t cb, void *ctx)
{
    node->rx_callback = cb;
    node->ctx = ctx;
    item_init(&node->item);
    list_append(&bus->nodes, &node->item);
    bus->node_count++;
}

void can_bus_unregister(can_bus_t *bus, can_bus_node_t *node)
{
    list_remove(&bus->nodes, &node->item);
    bus->node_count--;
}

/** Deliver a frame to all nodes except the given one, which can be NULL. */
static inline void can_bus_deliver(can_bus_t *bus, const can_bus_node_t *except,
        const can_frame_t *frame)
{
    ASSERT(can_frame_is_valid(frame));

    bus->tx_frames++;

    can_bus_node_t *node;
    for_each(bus->nodes, node, can_bus_node_t)
    {
        if (node != except) {
            node->rx_callback(node->ctx, frame);
        }
    }
}

void can_bus_transmit(can_bus_t *bus, can_bus_node_t *sender,
        const can_frame_t *frame)
{
    can_bus_deliver(bus, sender, frame);
}

bool can_bus_echo(can_bus_t *bus, can_bus_node_t *sender,
        const can_frame_t *frame)
{
    if (bus->echoing) {
        return false;
    }

    // The other nodes receive the frame before can_bus_transmit() returns.
    bus->echoing = true;
    can_bus_transmit(bus, sender, frame);
    bus->echoing = false;

    return true;
}

void can_bus_transmit_loopback(can_bus_t *bus, const can_frame_t *frame)
{
    can_bus_deliver(bus, NULL, frame);
}

void can_bus_count_dropped_frame(can_bus_t *bus)
{
    bus->dropped_frames++;
}

void can_bus_print_all_stats(void)
{
    can_bus_t *bus;
    printf("[bus       ] [nodes] [tx frames         ] [dropped           ]\n");
    for_each(bus_list, bus, can_bus_t)
    {
        printf("%-11s %6u %20" PRIu64 " %20" PRIu64 "\n",
                bus->name, bus->node_count,
                bus->tx_frames, bus->dropped_frames);
    }
}

void can_bus_cleanup(void)
{
    while (!is_empty(&bus_list)) {
        can_bus_t *bus = (can_bus_t *) bus_list.head;

        // The nodes are a part of the devices, which unregister them
        ASSERT(is_empty(&bus->nodes));

        list_remove(&bus_list, &bus->item);
        safe_free(bus->name);
        safe_free(bus);
    }
}
