/*
 * bench_native.c -- YOUR IMPLEMENTATION GOES HERE (step 21).
 *
 * The pure-C baseline. Every binding measurement gets compared against this
 * number; (managed_ns - native_ns) is the interop cost you are trying to
 * isolate. Reference: solutions/bench_native.c
 *
 * Usage: bench_native [n_frames]
 */

/* TODO(step 21): you need this BEFORE the includes to get clock_gettime
 * under strict C99. Without it you get "storage size of 'ts' isn't known"
 * and "CLOCK_MONOTONIC undeclared", which is exactly the sort of thing that
 * eats twenty minutes the first time you meet it.
 *
 * #if !defined(_WIN32)
 * #  define _POSIX_C_SOURCE 199309L
 * #endif
 */

#include "canparse.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* TODO(step 21): monotonic wall clock in milliseconds.
 *
 * clock_gettime(CLOCK_MONOTONIC) on POSIX. Do NOT use clock() -- it measures
 * CPU time, not elapsed time, and the two diverge the moment anything blocks.
 * On Windows use QueryPerformanceCounter. */
static double now_ms(void)
{
    return 0.0;   /* placeholder */
}

/* TODO(step 21): build a synthetic SLCAN stream of n frames.
 *
 * "t%03X8%016llX\r" gives you a well-formed 8-byte standard frame. Vary the
 * id and payload across frames so the branch predictor cannot learn the
 * whole stream -- a benchmark on perfectly uniform input measures the
 * predictor, not the parser.
 *
 * Caller frees. */
static char *make_stream(size_t n, size_t *out_len)
{
    (void)n;
    *out_len = 0;
    return NULL;   /* placeholder */
}

int main(int argc, char **argv)
{
    size_t n = (argc > 1) ? (size_t)strtoul(argv[1], NULL, 10) : 1000000;
    (void)n;

    /* TODO(step 21): the measurement.
     *
     *   1. make_stream(n)
     *   2. malloc the frame array and the output values array
     *   3. t0; canp_parse_slcan_batch(...); t1
     *   4. canp_extract_signal_series(...); t2
     *   5. print ms and ns/frame for each phase
     *
     * TODO(step 21): PRINT A CHECKSUM derived from the decoded values --
     * values[parsed/2] is enough. Without something observable downstream,
     * an optimizing compiler is entirely within its rights to delete the
     * loop you are trying to time, and you will report an impossibly fast
     * number without noticing.
     *
     * Then run it five times. If the variance is large you are measuring
     * your machine's thermal state, not your code. */

    printf("TODO(step 21): implement the benchmark\n");
    return 0;
}
