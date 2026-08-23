/*
 * Pure-C baseline. This is the number every binding gets compared against;
 * (managed_ns - native_ns) is the marshalling cost you are trying to measure.
 *
 * Usage: bench_native [n_frames]
 */
#if !defined(_WIN32)
#  define _POSIX_C_SOURCE 199309L   /* clock_gettime under strict C99 */
#endif
#include "canparse.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1.0e6;
}

/* Builds an SLCAN text stream of n frames. Caller frees. */
static char *make_stream(size_t n, size_t *out_len)
{
    const size_t per = 22;                 /* "tIIILDDDDDDDDDDDDDDDD\r" */
    char *buf = (char *)malloc(n * per + 1);
    size_t off = 0;
    for (size_t i = 0; i < n; ++i) {
        off += (size_t)sprintf(buf + off, "t%03X8%016llX\r",
                               (unsigned)(0x100 + (i & 0xFF)),
                               (unsigned long long)(i * 0x0102030405060708ull));
    }
    *out_len = off;
    return buf;
}

int main(int argc, char **argv)
{
    size_t n = (argc > 1) ? (size_t)strtoul(argv[1], NULL, 10) : 1000000;
    size_t len = 0;
    char *stream = make_stream(n, &len);
    canp_frame *frames = (canp_frame *)malloc(n * sizeof(canp_frame));
    double *values = (double *)malloc(n * sizeof(double));
    canp_signal sig = {0, 16, CANP_LITTLE_ENDIAN, 0, {0, 0}, 0.1, -40.0};

    double t0 = now_ms();
    size_t parsed = 0, consumed = 0;
    canp_parse_slcan_batch(stream, len, frames, n, &parsed, &consumed);
    double t1 = now_ms();
    canp_extract_signal_series(frames, parsed, &sig, values);
    double t2 = now_ms();

    printf("frames parsed : %zu\n", parsed);
    printf("parse         : %8.2f ms  (%6.1f ns/frame)\n",
           t1 - t0, (t1 - t0) * 1e6 / (double)parsed);
    printf("decode        : %8.2f ms  (%6.1f ns/frame)\n",
           t2 - t1, (t2 - t1) * 1e6 / (double)parsed);
    printf("checksum      : %.3f\n", values[parsed / 2]);

    free(values); free(frames); free(stream);
    return 0;
}
