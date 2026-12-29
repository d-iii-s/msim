/*
 * Copyright (c) 2025 Samuel Koribanic
 * All rights reserved.
 *
 * Distributed under the terms of GPL.
 *
 *
 *  SocketCAN Bridge Device (dsocketcan)
 *
 *  Bridges an MSIM internal CAN bus to a Linux SocketCAN interface
 *  (e.g. vcan0 or can0).  Only available on Linux.
 *
 *  MSIM configuration syntax:
 *    add dsocketcan <name> <iface> [<bus>]
 *
 *  Example:
 *    add dsocketcan bridge0  vcan0  default
 *
 */

#ifndef DSOCKETCAN_H_
#define DSOCKETCAN_H_

#include "device.h"

extern device_type_t dsocketcan;

#endif /* DSOCKETCAN_H_ */
