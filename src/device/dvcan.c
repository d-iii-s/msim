/*
 * Copyright (c) 2025 Samuel Koribanic
 * All rights reserved.
 *
 * Distributed under the terms of GPL.
 *
 *
 *  Virtual CAN Node Device (dvcan)
 *
 *  A software-only participant on a named CAN bus.  No CPU-visible registers.
 *  Useful for testing bus communication without a second CPU-driven controller.
 *
 *  Modes:
 *    PASSIVE  – count frames, do nothing else
 *    ECHO     – retransmit every received frame back (different node, so the
 *               sender sees it as an incoming frame)
 *    PERIODIC – transmit a fixed frame every <period_4k> step4k ticks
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
#include "device.h"
#include "dvcan.h"

typedef enum {
    DVCAN_PASSIVE = 0,
    DVCAN_ECHO,
    DVCAN_PERIODIC
} dvcan_mode_t;

typedef struct {
    char *bus_name;
    can_bus_t *bus;
    can_bus_node_t *bus_node;

    dvcan_mode_t mode;
    bool logging; /**< Print frames to MSIM console */

    /* Periodic-mode parameters */
    can_frame_t tx_frame; /**< Frame to send periodically */
    unsigned int period_4k; /**< Inter-transmission interval (4K steps) */
    unsigned int counter_4k; /**< Remaining 4K steps until next TX */

    /* Statistics */
    uint64_t rx_count;
    uint64_t tx_count;
} dvcan_data_t;

static void dvcan_log_frame(const dvcan_data_t *data, const char *dir,
        const can_frame_t *frame)
{
    if (!data->logging) {
        return;
    }

    uint32_t data_lo = frame->data[0]
            | ((uint32_t) frame->data[1] << 8)
            | ((uint32_t) frame->data[2] << 16)
            | ((uint32_t) frame->data[3] << 24);

    printf("[%s:%s] ID=%#05x DLC=%u flags=%s%s data=%08x",
            data->bus_name, dir,
            frame->id, frame->dlc,
            (frame->flags & CAN_FRAME_EFF) ? "EFF " : "",
            (frame->flags & CAN_FRAME_RTR) ? "RTR " : "",
            data_lo);

    if (frame->dlc > 4) {
        uint32_t data_hi = frame->data[4]
                | ((uint32_t) frame->data[5] << 8)
                | ((uint32_t) frame->data[6] << 16)
                | ((uint32_t) frame->data[7] << 24);
        printf(" %08x", data_hi);
    }

    printf("\n");
}

static void dvcan_rx_callback(void *ctx, const can_frame_t *frame)
{
    dvcan_data_t *data = (dvcan_data_t *) ctx;

    data->rx_count++;
    dvcan_log_frame(data, "RX", frame);

    if (data->mode == DVCAN_ECHO) {
        //
        // Retransmit the frame; this node is the sender, so other nodes
        // (including the original sender) will receive it.
        //
        can_bus_transmit(data->bus, data->bus_node, frame);
        data->tx_count++;
        dvcan_log_frame(data, "TX", frame);
    }
}

/** Send a frame in the periodic mode. */
static void dvcan_step4k(device_t *dev)
{
    dvcan_data_t *data = (dvcan_data_t *) dev->data;

    if (data->mode != DVCAN_PERIODIC) {
        return;
    }

    if (data->counter_4k > 0) {
        data->counter_4k--;
        return;
    }

    // Time to transmit
    can_bus_transmit(data->bus, data->bus_node, &data->tx_frame);
    data->tx_count++;
    dvcan_log_frame(data, "TX", &data->tx_frame);
    data->counter_4k = data->period_4k;
}

static bool dvcan_init(token_t *parm, device_t *dev)
{
    // Skip the name of the command
    parm_next(&parm);

    // Bus name
    if (parm_type(parm) != tt_str) {
        error("dvcan: expected bus name");
        return false;
    }
    const char *bus_name = parm_str(parm);
    parm_next(&parm);

    // Mode string
    dvcan_mode_t mode = DVCAN_PASSIVE;
    can_frame_t tx_frame;
    unsigned int period_4k = 100;

    memset(&tx_frame, 0, sizeof(tx_frame));

    if (parm_type(parm) == tt_str) {
        const char *mode_str = parm_str(parm);
        parm_next(&parm);

        if (strcmp(mode_str, "passive") == 0) {
            mode = DVCAN_PASSIVE;
        } else if (strcmp(mode_str, "echo") == 0) {
            mode = DVCAN_ECHO;
        } else if (strcmp(mode_str, "periodic") == 0) {
            mode = DVCAN_PERIODIC;

            // <id> <data_lo> <dlc> <period_4k>
            if (parm_type(parm) != tt_uint) {
                error("dvcan periodic: expected frame ID");
                return false;
            }
            uint64_t raw_id = parm_uint_next(&parm);

            if (parm_type(parm) != tt_uint) {
                error("dvcan periodic: expected data_lo");
                return false;
            }
            uint64_t data_lo = parm_uint_next(&parm);

            if (parm_type(parm) != tt_uint) {
                error("dvcan periodic: expected DLC");
                return false;
            }
            uint64_t dlc = parm_uint_next(&parm);

            if (parm_type(parm) != tt_uint) {
                error("dvcan periodic: expected period_4k");
                return false;
            }
            period_4k = (unsigned int) parm_uint_next(&parm);

            tx_frame.flags = (uint32_t) raw_id & (CAN_FRAME_EFF | CAN_FRAME_RTR);
            tx_frame.id = (uint32_t) raw_id & (tx_frame.flags & CAN_FRAME_EFF ? CAN_EXT_ID_MAX : CAN_STD_ID_MAX);
            tx_frame.dlc = (uint8_t) (dlc > CAN_MAX_DLC ? CAN_MAX_DLC : dlc);
            tx_frame.data[0] = (uint8_t) (data_lo & 0xFF);
            tx_frame.data[1] = (uint8_t) ((data_lo >> 8) & 0xFF);
            tx_frame.data[2] = (uint8_t) ((data_lo >> 16) & 0xFF);
            tx_frame.data[3] = (uint8_t) ((data_lo >> 24) & 0xFF);
        } else {
            error("dvcan: unknown mode \"%s\" (passive|echo|periodic)", mode_str);
            return false;
        }
    }

    dvcan_data_t *data = safe_malloc_t(dvcan_data_t);
    dev->data = data;

    data->bus_name = safe_strdup(bus_name);
    data->bus = can_bus_get_or_create(bus_name);
    data->bus_node = can_bus_register(data->bus, dvcan_rx_callback, data);
    data->mode = mode;
    data->logging = false;
    data->tx_frame = tx_frame;
    data->period_4k = period_4k;
    data->counter_4k = period_4k;
    data->rx_count = 0;
    data->tx_count = 0;

    static const char *const mode_names[] = { "passive", "echo", "periodic" };
    printf("Virtual CAN node \"%s\" on bus \"%s\" mode=%s\n",
            dev->name, data->bus_name, mode_names[mode]);

    return true;
}

static bool dvcan_info(token_t *parm, device_t *dev)
{
    dvcan_data_t *data = (dvcan_data_t *) dev->data;
    static const char *const mode_names[] = { "passive", "echo", "periodic" };

    printf("[bus       ] [mode    ] [tx count          ] [rx count          ]\n");
    printf("%-11s %-9s %20" PRIu64 " %20" PRIu64 "\n",
            data->bus_name, mode_names[data->mode],
            data->tx_count, data->rx_count);

    return true;
}

static bool dvcan_log(token_t *parm, device_t *dev)
{
    dvcan_data_t *data = (dvcan_data_t *) dev->data;
    data->logging = !data->logging;
    printf("Frame logging %s for \"%s\"\n",
            data->logging ? "enabled" : "disabled", dev->name);
    return true;
}

/** send <id> <data_lo> <dlc> [<data_hi>]
 *
 * Transmit a single CAN frame immediately onto the bus.  Useful for driving
 * test scenarios from MSIM scripts without needing a second CPU-driven
 * controller.
 *
 * Examples (from MSIM interactive console or script):
 *   dvcan0 send 0x100 0xDEADBEEF 4
 *   dvcan0 send 0x1FFFFFFF 0x12345678 8 0xAABBCCDD
 */
static bool dvcan_send(token_t *parm, device_t *dev)
{
    dvcan_data_t *data = (dvcan_data_t *) dev->data;

    //
    // Note: cmd_run_by_parm already stripped the command name token
    // before calling us, so parm starts directly at the first argument.
    //
    if (parm_type(parm) != tt_uint) {
        error("dvcan send: expected frame ID (e.g. 0x100)");
        return false;
    }
    uint64_t raw_id = parm_uint_next(&parm);

    if (parm_type(parm) != tt_uint) {
        error("dvcan send: expected data_lo (lower 4 bytes as uint32)");
        return false;
    }
    uint64_t data_lo = parm_uint_next(&parm);

    if (parm_type(parm) != tt_uint) {
        error("dvcan send: expected DLC (0-8)");
        return false;
    }
    uint64_t dlc = parm_uint_next(&parm);

    // Optional upper 4 bytes for 8-byte frames
    uint64_t data_hi = 0;
    if (parm_type(parm) == tt_uint) {
        data_hi = parm_uint_next(&parm);
    }

    can_frame_t frame;
    memset(&frame, 0, sizeof(frame));

    frame.flags = (uint32_t) raw_id & (CAN_FRAME_EFF | CAN_FRAME_RTR);
    frame.id = (uint32_t) raw_id & (frame.flags & CAN_FRAME_EFF ? CAN_EXT_ID_MAX : CAN_STD_ID_MAX);
    frame.dlc = (uint8_t) (dlc > CAN_MAX_DLC ? CAN_MAX_DLC : dlc);

    frame.data[0] = (uint8_t) (data_lo & 0xFF);
    frame.data[1] = (uint8_t) ((data_lo >> 8) & 0xFF);
    frame.data[2] = (uint8_t) ((data_lo >> 16) & 0xFF);
    frame.data[3] = (uint8_t) ((data_lo >> 24) & 0xFF);
    frame.data[4] = (uint8_t) (data_hi & 0xFF);
    frame.data[5] = (uint8_t) ((data_hi >> 8) & 0xFF);
    frame.data[6] = (uint8_t) ((data_hi >> 16) & 0xFF);
    frame.data[7] = (uint8_t) ((data_hi >> 24) & 0xFF);

    can_bus_transmit(data->bus, data->bus_node, &frame);
    data->tx_count++;
    dvcan_log_frame(data, "TX", &frame);

    return true;
}

static void dvcan_done(device_t *dev)
{
    dvcan_data_t *data = (dvcan_data_t *) dev->data;

    if (data->bus != NULL && data->bus_node != NULL) {
        can_bus_unregister(data->bus, data->bus_node);
        data->bus_node = NULL;
    }

    safe_free(data->bus_name);
    safe_free(dev->data);
}

static cmd_t dvcan_cmds[] = {
    { "init",
            (fcmd_t) dvcan_init,
            DEFAULT,
            DEFAULT,
            "Initialization",
            "Initialization",
            REQ STR "name/node name" NEXT
                    REQ STR "bus/bus name" NEXT
                            OPT STR "mode/passive|echo|periodic" NEXT
                                    OPT INT "id/frame ID (periodic)" NEXT
                                            OPT INT "data/data_lo (periodic)" NEXT
                                                    OPT INT "dlc/DLC (periodic)" NEXT
                                                            OPT INT "period/period_4k (periodic)" END },
    { "help",
            (fcmd_t) dev_generic_help,
            DEFAULT,
            DEFAULT,
            "Display this help text",
            "Display this help text",
            OPT STR "cmd/command name" END },
    { "info",
            (fcmd_t) dvcan_info,
            DEFAULT,
            DEFAULT,
            "Display virtual CAN node state",
            "Display virtual CAN node state",
            NOCMD },
    { "log",
            (fcmd_t) dvcan_log,
            DEFAULT,
            DEFAULT,
            "Toggle frame logging to console",
            "Toggle frame logging to console",
            NOCMD },
    { "send",
            (fcmd_t) dvcan_send,
            DEFAULT,
            DEFAULT,
            "Transmit a single CAN frame onto the bus",
            "Transmit a single CAN frame immediately onto the bus.\n"
            "Usage: send <id> <data_lo> <dlc> [<data_hi>]\n"
            "  id      - frame ID (use EFF/RTR flag bits if needed)\n"
            "  data_lo - lower 4 data bytes packed as uint32 (little-endian)\n"
            "  dlc     - data length code (0-8)\n"
            "  data_hi - upper 4 data bytes (optional, for DLC > 4)\n"
            "Examples:\n"
            "  dvcan0 send 0x100 0xDEADBEEF 4\n"
            "  dvcan0 send 0x1FFFFFFF 0x12345678 8 0xAABBCCDD",
            REQ INT "id/frame ID" NEXT
                    REQ INT "data_lo/lower 4 bytes" NEXT
                            REQ INT "dlc/DLC (0-8)" NEXT
                                    OPT INT "data_hi/upper 4 bytes" END },
    LAST_CMD
};

device_type_t dvcan = {
    .nondet = false,
    .name = "dvcan",
    .brief = "Virtual CAN Node",
    .full = "Software-only CAN bus participant.  Operates in one of three "
            "modes: passive (count frames), echo (retransmit every received "
            "frame), or periodic (transmit a fixed frame at regular "
            "intervals).  Useful for bus testing without a second "
            "CPU-driven controller.",
    .done = dvcan_done,
    .read32 = NULL,
    .write32 = NULL,
    .step4k = dvcan_step4k,
    .cmds = dvcan_cmds
};
