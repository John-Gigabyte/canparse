/*
 * canparse.c -- YOUR IMPLEMENTATION GOES HERE.
 *
 * Every function below compiles but returns a placeholder, so the project
 * builds from step 0 and the test suite fails loudly. Work through the TODOs
 * in numeric order; each one maps to a step in GUIDE.md.
 *
 * Reference implementation: solutions/canparse.c -- read it only after you
 * have written something and seen it fail.
 */
#include "canparse.h"
#include <string.h>

/* ---------------------------------------------------------------- step 3 */
/*
 * TODO(step 3): activate the layout assertions.
 *
 * This macro declares an array of length 1 when the condition holds and
 * length -1 when it does not -- a compile error. C11 has _Static_assert;
 * this keeps us on C99.
 *
 * Uncomment both assertions once the struct sizes are what you expect, then
 * deliberately add a field to canp_frame and confirm the build BREAKS. You
 * want to have seen that failure once so you trust it later.
 */
#define CANP_STATIC_ASSERT(cond, msg) typedef char canp_sa_##msg[(cond) ? 1 : -1]
/* CANP_STATIC_ASSERT(sizeof(canp_frame)  == 80, frame_is_80_bytes);  */
/* CANP_STATIC_ASSERT(sizeof(canp_signal) == 24, signal_is_24_bytes); */

static const char *CANP_VERSION = "0.1.0";

const char* canp_version_string(void) { return CANP_VERSION; }

/* TODO(step 3): return the real sizes. One line each. The bindings call these
 * at load time to prove their mirrors match -- returning a constant you typed
 * by hand would defeat the entire point, so use sizeof. */
size_t canp_sizeof_frame(void)  { return 0; }
size_t canp_sizeof_signal(void) { return 0; }

const char* canp_status_string(int status)
{
    switch (status) {
    case CANP_OK:               return "ok";
    case CANP_ERR_NULL_ARG:     return "null argument";
    case CANP_ERR_TRUNCATED:    return "truncated input";
    case CANP_ERR_MALFORMED:    return "malformed frame";
    case CANP_ERR_BAD_DLC:      return "invalid dlc";
    case CANP_ERR_BAD_SIGNAL:   return "invalid signal descriptor";
    case CANP_ERR_OUT_OF_RANGE: return "signal exceeds payload";
    case CANP_ERR_CAPACITY:     return "output capacity exceeded";
    default:                    return "unknown status";
    }
}

/* ---------------------------------------------------------------- step 4 */

/*
 * TODO(step 4): map one ASCII hex character to 0..15, or -1 if it is not a
 * hex digit. Accept both cases: adapters are inconsistent about it.
 */
static int hex_val(char c)
{
    (void)c;
    return -1;
}

/*
 * TODO(step 4): read exactly n hex characters from s into *out.
 * Return 1 on success, 0 if any character is not a hex digit.
 *
 * Do NOT reach for strtoul. It wants a NUL-terminated string, and you are
 * parsing inside a byte buffer that has no NULs and may end mid-frame.
 */
static int hex_run(const char *s, size_t n, uint32_t *out)
{
    (void)s; (void)n; (void)out;
    return 0;
}

/* ------------------------------------------------------------ steps 5-7 */

/*
 * TODO(step 5): parse ONE standard SLCAN data frame.
 * TODO(step 6): extend to 'T' (extended id), 'r' and 'R' (remote frames).
 * TODO(step 7): handle the optional 4-hex-digit millisecond timestamp suffix.
 *
 *   t 123 8 0011223344556677 \r
 *   │  │  │ └── dlc*2 hex chars of payload (absent for remote frames)
 *   │  │  └──── dlc, one hex char, 0..8
 *   │  └─────── 3 hex chars of 11-bit id (8 chars / 29 bits for 'T' and 'R')
 *   └────────── t=std data, T=ext data, r=std remote, R=ext remote
 *
 * Order of operations, and this is the part that matters:
 *
 *   1. Scan for the terminator (\r or \n) FIRST. If there isn't one, the
 *      buffer holds a partial frame: return CANP_ERR_TRUNCATED with
 *      *consumed = 0 and let the caller feed you more bytes later.
 *   2. Only once you know where the line ends can you set *consumed on a
 *      MALFORMED line too -- which is what lets the batch parser in step 8
 *      skip a garbage line instead of stalling on it forever.
 *   3. memset the output frame before filling it, so data[] past dlc is
 *      zero rather than stale.
 *
 * Validate the id against its width (0x7FF standard, 0x1FFFFFFF extended)
 * and return CANP_ERR_BAD_DLC -- not MALFORMED -- for dlc > 8. The tests
 * distinguish these, and so will anyone debugging a flaky adapter.
 */
int canp_parse_slcan(const char *buf, size_t len, canp_frame *out, size_t *consumed)
{
    if (!buf || !out || !consumed) return CANP_ERR_NULL_ARG;
    *consumed = 0;
    (void)len;
    /* Keeps the skeleton warning-free before you have wired the helpers up.
     * Delete this line once you actually call them. */
    (void)hex_val; (void)hex_run;
    return CANP_ERR_MALFORMED;   /* placeholder */
}

/* ---------------------------------------------------------------- step 8 */

/*
 * TODO(step 8): drain as many frames as fit into out[0..cap-1].
 *
 * Loop canp_parse_slcan and handle exactly three cases:
 *
 *   CANP_OK        -> record the frame, advance by consumed, update *consumed
 *   ERR_TRUNCATED  -> STOP. Do not advance. The tail is a partial frame and
 *                     the caller will re-feed it on the next read.
 *   anything else  -> advance past the bad line and keep going. Advance by
 *                     `consumed` if nonzero, else by 1 -- that fallback is
 *                     what guarantees forward progress and prevents an
 *                     infinite loop on input you did not anticipate.
 *
 * Return CANP_OK even when you skipped garbage. A noisy serial line is
 * normal, not exceptional; per-line errors are not batch-level errors.
 */
int canp_parse_slcan_batch(const char *buf, size_t len, canp_frame *out,
                           size_t cap, size_t *n_parsed, size_t *consumed)
{
    if (!buf || !out || !n_parsed || !consumed) return CANP_ERR_NULL_ARG;
    *n_parsed = 0;
    *consumed = 0;
    (void)len; (void)cap;
    return CANP_OK;   /* placeholder: parses nothing */
}

/* ---------------------------------------------------------------- step 9 */

/*
 * TODO(step 9): parse one 16-byte Linux SocketCAN `struct can_frame`:
 *
 *   u32 can_id (little endian)   bytes 0..3
 *   u8  len                      byte  4
 *   u8  pad[3]                   bytes 5..7
 *   u8  data[8]                  bytes 8..15
 *
 * Flag bits live in the top of can_id: bit31 = extended, bit30 = RTR,
 * bit29 = error frame. Mask the id to 29 or 11 bits accordingly.
 *
 * Assemble the u32 with explicit byte shifts, NOT by casting buf to a
 * uint32_t*. Two reasons worth being able to state out loud: the buffer may
 * not be 4-byte aligned, and a cast would read in host byte order, silently
 * producing garbage on a big-endian machine. The compiler generates the same
 * code either way.
 */
int canp_parse_socketcan(const uint8_t *buf, size_t len,
                         canp_frame *out, size_t *consumed)
{
    if (!buf || !out || !consumed) return CANP_ERR_NULL_ARG;
    *consumed = 0;
    if (len < 16) return CANP_ERR_TRUNCATED;
    return CANP_ERR_MALFORMED;   /* placeholder */
}

/* -------------------------------------------------------------- step 10 */

/*
 * TODO(step 10): little-endian ("Intel") bit extraction.
 *
 * `start` is the position of the signal's LEAST significant bit, counting
 * from bit 0 of byte 0. The signal grows upward from there.
 *
 * Bounds-check BEFORE touching memory: start + len > dbytes*8 is
 * CANP_ERR_OUT_OF_RANGE. A signal descriptor is caller-supplied data and a
 * bad one must never become an out-of-bounds read.
 *
 * The naive bit-at-a-time loop is correct and clear -- write that. It is
 * fast enough that FFI overhead dwarfs it, which is precisely the point you
 * will be making in step 22.
 */
static int bits_le(const uint8_t *d, size_t dbytes,
                   uint16_t start, uint16_t len, uint64_t *out)
{
    (void)d; (void)dbytes; (void)start; (void)len;
    *out = 0;
    return CANP_ERR_OUT_OF_RANGE;   /* placeholder */
}

/* -------------------------------------------------------------- step 11 */

/*
 * TODO(step 11): big-endian ("Motorola") bit extraction. This is the one
 * everybody gets wrong the first time.
 *
 * `start` is the position of the signal's MOST significant bit. Within a
 * byte, bit 7 is the MSB and you walk DOWN to bit 0 -- then move to the NEXT
 * HIGHER byte and resume at bit 7. The bit index sawtooths.
 *
 * Concretely: payload 12 34, start_bit 7, length 16  ->  0x1234.
 * The same payload read little-endian from start_bit 0 ->  0x3412.
 * If your two functions return the same value for both descriptors, one of
 * them is wrong.
 *
 * Shift the accumulator left and OR in each bit, as opposed to the LE
 * version which ORs each bit into position i. If the two loops end up
 * looking identical, look again.
 */
static int bits_be(const uint8_t *d, size_t dbytes,
                   uint16_t start, uint16_t len, uint64_t *out)
{
    (void)d; (void)dbytes; (void)start; (void)len;
    *out = 0;
    return CANP_ERR_OUT_OF_RANGE;   /* placeholder */
}

/* -------------------------------------------------------------- step 12 */

/* TODO(step 12): reject nonsense descriptors -- zero or >64 bit length, an
 * endianness value outside the enum, a start_bit beyond the payload. */
static int validate_signal(const canp_signal *s)
{
    (void)s;
    return CANP_OK;   /* placeholder: validates nothing */
}

int canp_extract_raw(const canp_frame *frame, const canp_signal *sig,
                     uint64_t *out_raw)
{
    if (!frame || !sig || !out_raw) return CANP_ERR_NULL_ARG;
    /* TODO(step 12): validate, check dlc, then dispatch to bits_be or
     * bits_le based on sig->endianness. */
    (void)validate_signal; (void)bits_le; (void)bits_be;
    *out_raw = 0;
    return CANP_ERR_BAD_SIGNAL;   /* placeholder */
}

/*
 * TODO(step 12): sign-extend if needed, then apply scale and offset.
 *
 * physical = raw * scale + offset
 *
 * If the signal is signed and its top bit is set, OR in every bit above
 * bit_length before casting to int64_t.
 *
 * The bit_length == 64 case needs its own branch: 1ull << 64 is undefined
 * behaviour, not zero. Write the branch even if you have never been bitten
 * by it.
 */
static double apply_scaling(uint64_t raw, const canp_signal *sig)
{
    (void)raw; (void)sig;
    return 0.0;   /* placeholder */
}

int canp_extract_signal(const canp_frame *frame, const canp_signal *sig,
                        double *out_value)
{
    if (!out_value) return CANP_ERR_NULL_ARG;
    /* TODO(step 12): canp_extract_raw, then apply_scaling. */
    (void)frame; (void)sig; (void)apply_scaling;
    *out_value = 0.0;
    return CANP_ERR_BAD_SIGNAL;   /* placeholder */
}

/*
 * TODO(step 12): the two batch wrappers.
 *
 * Both are thin loops over canp_extract_signal. They look almost too trivial
 * to bother writing -- but they are the entire experiment. Each one lets a
 * caller do N decodes in ONE FFI transition instead of N, and the gap
 * between them and the per-frame path is the number you are here to measure.
 */
int canp_extract_signals(const canp_frame *frame, const canp_signal *sigs,
                         size_t n, double *out_values)
{
    if (!frame || !sigs || !out_values) return CANP_ERR_NULL_ARG;
    (void)n;
    return CANP_ERR_BAD_SIGNAL;   /* placeholder */
}

int canp_extract_signal_series(const canp_frame *frames, size_t n,
                               const canp_signal *sig, double *out_values)
{
    if (!frames || !sig || !out_values) return CANP_ERR_NULL_ARG;
    (void)n;
    return CANP_ERR_BAD_SIGNAL;   /* placeholder */
}
