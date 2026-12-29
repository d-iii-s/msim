/*
 * Copyright (c) 2025 Samuel Koribanic
 * All rights reserved.
 *
 * Distributed under the terms of GPL.
 *
 *  Virtual CAN Node Device (dvcan)
 *
 *  A software-only CAN node attached to a named bus.  Unlike dcan, dvcan has
 *  no CPU-visible registers; it participates in the bus autonomously.
 *
 *  Three operating modes:
 *    passive  – silently count received frames (default)
 *    echo     – retransmit every received frame back onto the bus, except
 *               echoes from other nodes
 *    periodic – transmit a fixed frame every <period> 4K-cycle ticks
 *
 *  MSIM configuration syntax:
 *    add dvcan <name> <bus> passive
 *    add dvcan <name> <bus> echo
 *    add dvcan <name> <bus> periodic <id> <data_lo> <dlc> <period_4k>
 *
 *  Examples:
 *    add dvcan tap0  default passive
 *    add dvcan echo0 default echo
 *    add dvcan sensor0 default periodic 0x200 0xDEAD0001 4 100
 */

#ifndef DVCAN_H_
#define DVCAN_H_

#include "device.h"

extern device_type_t dvcan;

#endif /* DVCAN_H_ */
