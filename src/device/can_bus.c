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

#include "../list.h"
#include "../utils.h"
#include "can_bus.h"

/** Known flag bits */
#define CAN_FRAME_FLAG_MASK (CAN_FRAME_EFF | CAN_FRAME_RTR | CAN_FRAME_ERR)

/** Global list of all named can_bus_t instances */
static list_t bus_list = LIST_INITIALIZER;

bool can_frame_validate(const can_frame_t *frame)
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

can_bus_t *can_bus_get_or_create(const char *name)
{
    // Search for an existing bus with this name
    can_bus_t *bus;
    for_each(bus_list, bus, can_bus_t)
    {
        if (strcmp(bus->name, name) == 0) {
            return bus;
        }
    }

    // Not found – create a new bus
    bus = safe_malloc_t(can_bus_t);
    bus->name = safe_strdup(name);
    list_init(&bus->nodes);
    bus->node_count = 0;
    bus->msg_count = 0;
    memset(&bus->stats, 0, sizeof(bus->stats));
    item_init(&bus->item);
    list_append(&bus_list, &bus->item);

    return bus;
}

can_bus_node_t *can_bus_register(can_bus_t *bus,
        can_rx_callback_t cb, void *ctx)
{
    can_bus_node_t *node = safe_malloc_t(can_bus_node_t);
    node->rx_callback = cb;
    node->ctx = ctx;
    item_init(&node->item);
    list_append(&bus->nodes, &node->item);
    bus->node_count++;
    return node;
}

void can_bus_unregister(can_bus_t *bus, can_bus_node_t *node)
{
    list_remove(&bus->nodes, &node->item);
    bus->node_count--;
    safe_free(node);
}

void can_bus_transmit(can_bus_t *bus, can_bus_node_t *sender,
        const can_frame_t *frame)
{
    if (!can_frame_validate(frame)) {
        bus->stats.invalid_frames++;
        return;
    }

    bus->msg_count++;
    bus->stats.tx_frames++;

    can_bus_node_t *node;
    for_each(bus->nodes, node, can_bus_node_t)
    {
        if (node != sender && node->rx_callback != NULL) {
            node->rx_callback(node->ctx, frame);
        }
    }
}

void can_bus_transmit_loopback(can_bus_t *bus, const can_frame_t *frame)
{
    if (!can_frame_validate(frame)) {
        bus->stats.invalid_frames++;
        return;
    }

    bus->msg_count++;
    bus->stats.tx_frames++;

    can_bus_node_t *node;
    for_each(bus->nodes, node, can_bus_node_t)
    {
        if (node->rx_callback != NULL) {
            node->rx_callback(node->ctx, frame);
        }
    }
}

void can_bus_print_all_stats(void)
{
    can_bus_t *bus;
    printf("[bus       ] [nodes] [tx frames         ] [dropped           ] [invalid           ]\n");
    for_each(bus_list, bus, can_bus_t)
    {
        printf("%-11s %6u %20" PRIu64 " %20" PRIu64 " %20" PRIu64 "\n",
                bus->name, bus->node_count,
                bus->stats.tx_frames,
                bus->stats.dropped_frames,
                bus->stats.invalid_frames);
    }
}

void can_bus_cleanup(void)
{
    can_bus_t *bus = (can_bus_t *) bus_list.head;
    while (bus != NULL) {
        can_bus_t *next_bus = (can_bus_t *) bus->item.next;

        // Free all registered nodes
        can_bus_node_t *node = (can_bus_node_t *) bus->nodes.head;
        while (node != NULL) {
            can_bus_node_t *next_node = (can_bus_node_t *) node->item.next;
            safe_free(node);
            node = next_node;
        }

        safe_free(bus->name);
        safe_free(bus);
        bus = next_bus;
    }

    // Re-initialise so cleanup is idempotent
    bus_list.head = NULL;
    bus_list.tail = NULL;
}
