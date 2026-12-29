/*
 * Copyright (c) 2025 Samuel Koribanic
 * All rights reserved.
 *
 * Distributed under the terms of GPL.
 *
 *
 *  SocketCAN Bridge Device (dsocketcan)
 *
 *  On Linux this device opens a raw SocketCAN socket, registers as a node on
 *  an MSIM internal CAN bus, and forwards frames bidirectionally:
 *
 *    MSIM bus  →  dsocketcan  →  Linux SocketCAN  (vcan0 / can0 / …)
 *    Linux SocketCAN  →  dsocketcan  →  MSIM bus
 *
 *  Incoming SocketCAN frames are read during the step4k periodic callback
 *  (non-blocking recv) to avoid threading complexity.
 *
 *  Each callback transfers at most one frame to the MSIM bus. The remaining
 *  frames wait in the socket. Transferring many frames at once would be too
 *  fast for a program to read them, so the controller would lose some of the
 *  frames. This happens for example with ISO-TP messages, when the receiver
 *  requests a separation time of 0.
 *
 *  The simulation can be slower than real time and a virtual interface does
 *  not limit the speed of the sender, so many frames may need to wait in the
 *  socket. When the receive buffer is full, the kernel discards new frames
 *  without reporting an error.
 *
 *  On non-Linux platforms the device exists but init always fails gracefully.
 *
 */

#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../fault.h"
#include "../parser.h"
#include "../utils.h"
#include "can_bus.h"
#include "device.h"
#include "dsocketcan.h"

#ifdef __linux__

#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/types.h>

#endif /* __linux__ */

/**
 * Requested size of the socket receive buffer in bytes. Each waiting frame
 * takes about 1 KiB including kernel data structures, so the default size is
 * only sufficient for about 250 frames. The kernel limits the requested size to
 * net.core.rmem_max and then doubles it.
 */
#define DSOCKETCAN_RECEIVE_BUFFER_SIZE (2 * 1024 * 1024)

typedef struct {
    char *iface_name; /**< SocketCAN interface (e.g. "vcan0") */
    can_bus_t *bus;
    can_bus_node_t bus_node;

#ifdef __linux__
    int sock_fd; /**< Raw SocketCAN socket, or -1 if not open */
#endif

    uint64_t tx_count; /**< Frames forwarded from MSIM to SocketCAN */
    uint64_t rx_count; /**< Frames forwarded from SocketCAN to MSIM */
} dsocketcan_data_t;

/** Transfer a frame from the MSIM bus to the SocketCAN interface. */
static void dsocketcan_rx_callback(void *ctx, const can_frame_t *frame)
{
#ifdef __linux__
    dsocketcan_data_t *data = (dsocketcan_data_t *) ctx;

    if (data->sock_fd < 0) {
        return;
    }

    struct can_frame cf;
    memset(&cf, 0, sizeof(cf));

    cf.can_id = can_frame_get_id_with_flags(frame);
    cf.can_dlc = (frame->dlc <= CAN_MAX_DLC) ? frame->dlc : CAN_MAX_DLC;
    memcpy(cf.data, frame->data, cf.can_dlc);

    ssize_t sent = write(data->sock_fd, &cf, sizeof(cf));
    if (sent == sizeof(cf)) {
        data->tx_count++;
    } else {
        can_bus_count_dropped_frame(data->bus);
    }
#else
    (void) ctx;
    (void) frame;
#endif
}

/** Transfer the next frame from the SocketCAN interface to the MSIM bus. */
static void dsocketcan_step4k(device_t *dev)
{
#ifdef __linux__
    dsocketcan_data_t *data = (dsocketcan_data_t *) dev->data;

    if (data->sock_fd < 0) {
        return;
    }

    struct can_frame cf;
    ssize_t nbytes = recv(data->sock_fd, &cf, sizeof(cf), MSG_DONTWAIT);
    if (nbytes != sizeof(cf)) {
        return;
    }

    //
    // Receivers copy the whole data field, so bytes beyond the length of the
    // frame must be zero.
    //
    can_frame_t frame;
    memset(&frame, 0, sizeof(frame));
    can_frame_set_id_with_flags(&frame, cf.can_id);
    frame.dlc = (cf.can_dlc <= CAN_MAX_DLC) ? cf.can_dlc : CAN_MAX_DLC;
    memcpy(frame.data, cf.data, frame.dlc);

    can_bus_transmit(data->bus, &data->bus_node, &frame);
    data->rx_count++;
#else
    (void) dev;
#endif
}

#ifdef __linux__

/** Open a socket for the given interface. Returns -1 after reporting an error. */
static int dsocketcan_open(const char *iface)
{
    int sock = socket(PF_CAN, SOCK_RAW, CAN_RAW);
    if (sock < 0) {
        error("dsocketcan: socket() failed: %s", strerror(errno));
        return -1;
    }

    int const receive_buffer_size = DSOCKETCAN_RECEIVE_BUFFER_SIZE;
    int const sockopt_error = setsockopt(
            sock, SOL_SOCKET, SO_RCVBUF,
            &receive_buffer_size, sizeof(receive_buffer_size));

    // Continue after an error, because the bridge can use a smaller buffer
    if (sockopt_error != 0) {
        alert("dsocketcan: cannot set the receive buffer size: %s", strerror(errno));
    }

    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, iface, IFNAMSIZ - 1);

    if (ioctl(sock, SIOCGIFINDEX, &ifr) < 0) {
        error("dsocketcan: interface \"%s\" not found: %s",
                iface, strerror(errno));
        close(sock);
        return -1;
    }

    struct sockaddr_can saddr;
    memset(&saddr, 0, sizeof(saddr));
    saddr.can_family = AF_CAN;
    saddr.can_ifindex = ifr.ifr_ifindex;

    if (bind(sock, (struct sockaddr *) &saddr, sizeof(saddr)) < 0) {
        error("dsocketcan: bind() failed: %s", strerror(errno));
        close(sock);
        return -1;
    }

    // Set non-blocking so step4k's recv doesn't stall the simulator
    int flags = fcntl(sock, F_GETFL, 0);
    fcntl(sock, F_SETFL, flags | O_NONBLOCK);

    return sock;
}

#endif /* __linux__ */

static bool dsocketcan_init(token_t *parm, device_t *dev)
{
    parm_next(&parm);

    // First required parameter: SocketCAN interface name
    if (parm_type(parm) != tt_str) {
        error("dsocketcan: expected interface name (e.g. vcan0)");
        return false;
    }
    const char *iface = parm_str_next(&parm);

    // Optional bus name
    const char *bus_name = "default";
    if (parm_type(parm) == tt_str) {
        bus_name = parm_str(parm);
    }

#ifdef __linux__
    int sock = dsocketcan_open(iface);
    if (sock < 0) {
        return false;
    }
#endif

    dsocketcan_data_t *data = safe_malloc_t(dsocketcan_data_t);
    dev->data = data;

    data->iface_name = safe_strdup(iface);
    data->bus = can_bus_get_or_create(bus_name);
    can_bus_register(data->bus, &data->bus_node, dsocketcan_rx_callback, data);
    data->tx_count = 0;
    data->rx_count = 0;

#ifdef __linux__
    data->sock_fd = sock;

    printf("SocketCAN bridge \"%s\" connected to %s on bus \"%s\"\n",
            dev->name, iface, bus_name);
#else
    printf("SocketCAN bridge \"%s\" compiled without Linux support "
           "(non-functional on this platform)\n",
            dev->name);
#endif

    return true;
}

static bool dsocketcan_info(token_t *parm, device_t *dev)
{
    dsocketcan_data_t *data = (dsocketcan_data_t *) dev->data;

    printf("[iface ] [bus        ]\n");
    printf("%-8s %-12s\n", data->iface_name, can_bus_get_name(data->bus));

    return true;
}

static bool dsocketcan_stat(token_t *parm, device_t *dev)
{
    dsocketcan_data_t *data = (dsocketcan_data_t *) dev->data;

    printf("[tx (msim->can)    ] [rx (can->msim)    ]\n");
    printf("%20" PRIu64 " %20" PRIu64 "\n",
            data->tx_count, data->rx_count);

    return true;
}

static void dsocketcan_done(device_t *dev)
{
    dsocketcan_data_t *data = (dsocketcan_data_t *) dev->data;

    can_bus_unregister(data->bus, &data->bus_node);

#ifdef __linux__
    if (data->sock_fd >= 0) {
        close(data->sock_fd);
        data->sock_fd = -1;
    }
#endif

    safe_free(data->iface_name);
    safe_free(dev->data);
}

static cmd_t dsocketcan_cmds[] = {
    { "init",
            (fcmd_t) dsocketcan_init,
            DEFAULT,
            DEFAULT,
            "Initialization",
            "Initialization",
            REQ STR "name/bridge name" NEXT
                    REQ STR "iface/socketcan interface" NEXT
                            OPT STR "bus/bus name" END },
    { "help",
            (fcmd_t) dev_generic_help,
            DEFAULT,
            DEFAULT,
            "Display this help text",
            "Display this help text",
            OPT STR "cmd/command name" END },
    { "info",
            (fcmd_t) dsocketcan_info,
            DEFAULT,
            DEFAULT,
            "Display bridge state",
            "Display bridge state",
            NOCMD },
    { "stat",
            (fcmd_t) dsocketcan_stat,
            DEFAULT,
            DEFAULT,
            "Display bridge statistics",
            "Display bridge statistics",
            NOCMD },
    LAST_CMD
};

device_type_t dsocketcan = {
    /* Uses real network I/O → non-deterministic */
    .nondet = true,
    .name = "dsocketcan",
    .brief = "SocketCAN Bridge",
    .full = "Bridges an MSIM internal CAN bus to a Linux SocketCAN "
            "interface (vcan0, can0, …).  Frames are forwarded "
            "bidirectionally between the simulator and real or virtual "
            "CAN hardware.",
    .done = dsocketcan_done,
    .step4k = dsocketcan_step4k,
    .cmds = dsocketcan_cmds
};
