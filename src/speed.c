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

#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#include "speed.h"

#define NS_PER_SECOND INT64_C(1000000000)

/*
 * Capacity of the token bucket. With a larger capacity, the simulation would
 * exceed the speed limit for too long after a pause in interactive mode.
 */
#define MAX_TOKENS_NS (10 * NS_PER_SECOND / 1000)

/* Minimum time to wait, because short waits are not accurate. */
#define MIN_WAIT_NS (NS_PER_SECOND / 1000)

unsigned int machine_clock_hz = 0;

/** Counter of simulated cycles that the limit applies to */
static struct {
    get_cycles_func_t get_cycles;
    void *data;
} counter;

/** State of the token bucket, with one token for each nanosecond */
static struct {
    double ns_per_cycle;
    int64_t last_time;
    uint64_t last_cycles;
    int64_t tokens;
} bucket;

static int64_t get_time_ns(void)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return now.tv_sec * NS_PER_SECOND + now.tv_nsec;
}

/** Do not limit the simulation speed */
static void speed_limiter_none(void)
{
}

/** Limit the simulation speed using a token bucket
 *
 * Real time adds tokens, simulated time removes tokens. If there are not
 * enough tokens, the simulation is ahead of real time and needs to wait.
 *
 */
static void speed_limiter_token_bucket(void)
{
    int64_t now = get_time_ns();
    uint64_t cycles = counter.get_cycles(counter.data);

    bucket.tokens += now - bucket.last_time;
    if (bucket.tokens > MAX_TOKENS_NS) {
        bucket.tokens = MAX_TOKENS_NS;
    }

    bucket.tokens -= (int64_t) ((double) (cycles - bucket.last_cycles) * bucket.ns_per_cycle);

    bucket.last_time = now;
    bucket.last_cycles = cycles;

    if (bucket.tokens <= -MIN_WAIT_NS) {
        /*
         * There is no need to check how long the wait took, because the next
         * call adds tokens for the actual time. Repeating a wait interrupted
         * by a signal would delay switching to interactive mode.
         */
        struct timespec wait = {
            .tv_sec = -bucket.tokens / NS_PER_SECOND,
            .tv_nsec = -bucket.tokens % NS_PER_SECOND,
        };
        nanosleep(&wait, NULL);
    }
}

void (*speed_limiter)(void) = speed_limiter_none;

/** Start with an empty token bucket and use it from the next call */
static void speed_limiter_token_bucket_start(void)
{
    bucket.last_time = get_time_ns();
    bucket.last_cycles = counter.get_cycles(counter.data);
    bucket.tokens = 0;

    speed_limiter = speed_limiter_token_bucket;
}

/** Select the limiter according to the current limit */
static void speed_limiter_select(void)
{
    speed_limiter = (machine_clock_hz == 0) ? speed_limiter_none : speed_limiter_token_bucket_start;
}

/** Set the counter of simulated cycles that the limit applies to
 *
 * @param get_cycles Function returning the number of cycles since the start
 * @param data       Argument for the function
 *
 */
void speed_limiter_set_counter(get_cycles_func_t get_cycles, void *data)
{
    counter.get_cycles = get_cycles;
    counter.data = data;

    /* The values of different counters are not related */
    speed_limiter_select();
}

/** Set the limit of the simulation speed
 *
 * @param hz Maximum number of cycles simulated per second of real time,
 *           0 for no limit
 *
 * @return True (always successful)
 *
 */
bool set_clock_hz(unsigned int hz)
{
    machine_clock_hz = hz;

    if (hz != 0) {
        bucket.ns_per_cycle = (double) NS_PER_SECOND / hz;
    }

    speed_limiter_select();

    return true;
}
