/*
 * Copyright (c) 2026 Lubomir Bulej
 * All rights reserved.
 *
 * Distributed under the terms of GPL.
 *
 *
 *  Simulation speed limit
 *
 */

#ifndef SPEED_H_
#define SPEED_H_

#include <stdbool.h>
#include <stdint.h>

/** Maximum number of cycles simulated per second of real time, 0 for no limit */
extern unsigned int machine_clock_hz;

/** Function type for getting the number of cycles simulated since the start */
typedef uint64_t (*get_cycles_func_t)(void *data);

/** Function limiting the simulation speed, selected when setting the limit */
extern void (*speed_limiter)(void);

extern void speed_limiter_set_counter(get_cycles_func_t get_cycles, void *data);

extern bool set_clock_hz(unsigned int hz);

/** Limit the simulation speed to machine_clock_hz
 *
 * Must be called periodically during the simulation.
 *
 */
static inline void limit_speed(void)
{
    speed_limiter();
}

#endif
