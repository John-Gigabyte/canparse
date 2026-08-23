/*
 * canparse.h - Minimal CAN frame parsing / signal decoding library.
 *
 * Design constraints (deliberate, and worth defending in a writeup):
 *   - Pure C99, no dependencies, no allocation in the hot path.
 *   - Flat C ABI: fixed-width types, explicit padding, no bitfields,
 *     no callbacks, no structs returned by value. Everything below is
 *     directly representable in C# [StructLayout(Sequential)] and
 *     Python ctypes.Structure with identical layout on x86-64/ARM64.
 *   - Batch entry points exist so the FFI overhead per frame can be
 *     amortized and *measured* against the per-call variants.
 */
#ifndef CANPARSE_H
#define CANPARSE_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32)
#  if defined(CANPARSE_BUILD_SHARED)
#    define CANP_API __declspec(dllexport)
#  else
#    define CANP_API
#  endif
#  define CANP_CALL __cdecl
#else
#  define CANP_API __attribute__((visibility("default")))
#  define CANP_CALL
#endif

#define CANP_VERSION_MAJOR 0
#define CANP_VERSION_MINOR 1
#define CANP_VERSION_PATCH 0

#define CANP_MAX_PAYLOAD 64  /* CAN FD; classic CAN uses first 8 bytes */

/* ---- status codes --------------------------------------------------- */
typedef enum canp_status {
    CANP_OK              =  0,
    CANP_ERR_NULL_ARG    = -1,
    CANP_ERR_TRUNCATED   = -2,  /* input buffer ended mid-frame          */
    CANP_ERR_MALFORMED   = -3,  /* framing/charset violation             */
    CANP_ERR_BAD_DLC     = -4,
    CANP_ERR_BAD_SIGNAL  = -5,  /* signal descriptor is nonsensical      */
    CANP_ERR_OUT_OF_RANGE= -6,  /* signal does not fit inside payload    */
    CANP_ERR_CAPACITY    = -7   /* caller-supplied output array too small*/
} canp_status;

/* ---- frame flags (bitmask) ------------------------------------------ */
#define CANP_FLAG_EXTENDED  0x01u  /* 29-bit identifier */
#define CANP_FLAG_RTR       0x02u
#define CANP_FLAG_FD        0x04u
#define CANP_FLAG_BRS       0x08u

/* 80 bytes, naturally aligned, no implicit padding. Verified by
 * static assertion in canparse.c and by round-trip tests in each binding. */
typedef struct canp_frame {
    uint32_t id;            /* 11-bit or 29-bit, right-aligned          */
    uint8_t  dlc;           /* payload length in BYTES (0..64)          */
    uint8_t  flags;         /* CANP_FLAG_*                              */
    uint8_t  _reserved[2];
    uint64_t timestamp_ns;  /* 0 if the transport carried no timestamp  */
    uint8_t  data[CANP_MAX_PAYLOAD];
} canp_frame;

/* ---- signal descriptor (DBC-style) ---------------------------------- */
typedef enum canp_endianness {
    CANP_LITTLE_ENDIAN = 0,  /* "Intel":   start_bit = LSB position     */
    CANP_BIG_ENDIAN    = 1   /* "Motorola": start_bit = MSB, sawtooth   */
} canp_endianness;

/* 24 bytes. */
typedef struct canp_signal {
    uint16_t start_bit;
    uint16_t bit_length;    /* 1..64                                    */
    uint8_t  endianness;    /* canp_endianness                          */
    uint8_t  is_signed;     /* 0/1; two's complement                    */
    uint8_t  _reserved[2];
    double   scale;         /* physical = raw * scale + offset          */
    double   offset;
} canp_signal;

/* ---- introspection --------------------------------------------------- */
CANP_API const char* CANP_CALL canp_version_string(void);
CANP_API const char* CANP_CALL canp_status_string(int status);
/* Lets a binding assert at load time that its struct mirrors match. */
CANP_API size_t      CANP_CALL canp_sizeof_frame(void);
CANP_API size_t      CANP_CALL canp_sizeof_signal(void);

/* ---- parsing --------------------------------------------------------- */

/*
 * SLCAN / Lawicel ASCII, as emitted by most USB-serial CAN adapters:
 *   t<iii><l><dd..>\r          standard data frame
 *   T<iiiiiiii><l><dd..>\r     extended data frame
 *   r<iii><l>\r  /  R<...>\r   remote frames
 * Non-frame lines (status replies, bare \r) are skipped by the batch API.
 *
 * On success writes *out and sets *consumed to the bytes eaten INCLUDING
 * the terminator. *consumed is also set on CANP_ERR_MALFORMED so a caller
 * can resynchronize.
 */
CANP_API int CANP_CALL canp_parse_slcan(const char *buf, size_t len,
                                        canp_frame *out, size_t *consumed);

/*
 * Linux SocketCAN `struct can_frame`: 16 bytes, LE.
 *   u32 can_id (bit31=EFF, bit30=RTR, bit29=ERR) | u8 len | 3 pad | u8 data[8]
 */
CANP_API int CANP_CALL canp_parse_socketcan(const uint8_t *buf, size_t len,
                                            canp_frame *out, size_t *consumed);

/*
 * Batch variant: drains as many frames as fit into out[0..cap-1].
 * Returns CANP_OK when the buffer is exhausted or capacity is reached.
 * *n_parsed and *consumed are always written; feed the unconsumed tail
 * back in on the next call (stream-safe).
 *
 * This is the entry point to benchmark against calling canp_parse_slcan
 * once per frame from C#/Python -- same work, N fewer transitions.
 */
CANP_API int CANP_CALL canp_parse_slcan_batch(const char *buf, size_t len,
                                              canp_frame *out, size_t cap,
                                              size_t *n_parsed, size_t *consumed);

/* ---- signal decoding -------------------------------------------------- */

CANP_API int CANP_CALL canp_extract_raw(const canp_frame *frame,
                                        const canp_signal *sig,
                                        uint64_t *out_raw);

/* Applies sign extension, then scale/offset. */
CANP_API int CANP_CALL canp_extract_signal(const canp_frame *frame,
                                           const canp_signal *sig,
                                           double *out_value);

/* Decodes n signals from one frame in a single transition. */
CANP_API int CANP_CALL canp_extract_signals(const canp_frame *frame,
                                            const canp_signal *sigs, size_t n,
                                            double *out_values);

/* Decodes one signal across n frames -- the shape most telemetry
 * pipelines actually want (one column of a time series). */
CANP_API int CANP_CALL canp_extract_signal_series(const canp_frame *frames, size_t n,
                                                  const canp_signal *sig,
                                                  double *out_values);

#ifdef __cplusplus
}
#endif
#endif /* CANPARSE_H */
