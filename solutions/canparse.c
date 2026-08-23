#include "canparse.h"
#include <string.h>

/* Layout is part of the ABI contract: break these and every binding breaks. */
#define CANP_STATIC_ASSERT(cond, msg) typedef char canp_sa_##msg[(cond) ? 1 : -1]
CANP_STATIC_ASSERT(sizeof(canp_frame)  == 80, frame_is_80_bytes);
CANP_STATIC_ASSERT(sizeof(canp_signal) == 24, signal_is_24_bytes);

static const char *CANP_VERSION = "0.1.0";

const char* canp_version_string(void) { return CANP_VERSION; }
size_t canp_sizeof_frame(void)  { return sizeof(canp_frame); }
size_t canp_sizeof_signal(void) { return sizeof(canp_signal); }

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

/* ---------------------------------------------------------------- utils */

static int hex_val(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static int hex_run(const char *s, size_t n, uint32_t *out)
{
    uint32_t v = 0;
    for (size_t i = 0; i < n; ++i) {
        int d = hex_val(s[i]);
        if (d < 0) return 0;
        v = (v << 4) | (uint32_t)d;
    }
    *out = v;
    return 1;
}

/* --------------------------------------------------------- SLCAN parser */

int canp_parse_slcan(const char *buf, size_t len, canp_frame *out, size_t *consumed)
{
    if (!buf || !out || !consumed) return CANP_ERR_NULL_ARG;
    *consumed = 0;
    if (len == 0) return CANP_ERR_TRUNCATED;

    /* Locate the terminator first so a bad line can be skipped wholesale. */
    size_t eol = 0;
    while (eol < len && buf[eol] != '\r' && buf[eol] != '\n') ++eol;
    if (eol == len) return CANP_ERR_TRUNCATED;   /* wait for more bytes */

    const size_t line = eol;                      /* chars before terminator */
    *consumed = eol + 1;

    char kind = buf[0];
    int extended, rtr;
    switch (kind) {
    case 't': extended = 0; rtr = 0; break;
    case 'T': extended = 1; rtr = 0; break;
    case 'r': extended = 0; rtr = 1; break;
    case 'R': extended = 1; rtr = 1; break;
    default:  return CANP_ERR_MALFORMED;
    }

    const size_t id_chars = extended ? 8u : 3u;
    if (line < 1 + id_chars + 1) return CANP_ERR_MALFORMED;

    uint32_t id = 0;
    if (!hex_run(buf + 1, id_chars, &id)) return CANP_ERR_MALFORMED;
    if (!extended && id > 0x7FFu)   return CANP_ERR_MALFORMED;
    if ( extended && id > 0x1FFFFFFFu) return CANP_ERR_MALFORMED;

    int dlc = hex_val(buf[1 + id_chars]);
    if (dlc < 0 || dlc > 8) return CANP_ERR_BAD_DLC;

    memset(out, 0, sizeof(*out));
    out->id    = id;
    out->dlc   = (uint8_t)dlc;
    out->flags = (uint8_t)((extended ? CANP_FLAG_EXTENDED : 0u) |
                           (rtr      ? CANP_FLAG_RTR      : 0u));

    size_t p = 1 + id_chars + 1;
    if (!rtr) {
        if (line < p + (size_t)dlc * 2u) return CANP_ERR_MALFORMED;
        for (int i = 0; i < dlc; ++i) {
            int hi = hex_val(buf[p + (size_t)i * 2u]);
            int lo = hex_val(buf[p + (size_t)i * 2u + 1u]);
            if (hi < 0 || lo < 0) return CANP_ERR_MALFORMED;
            out->data[i] = (uint8_t)((hi << 4) | lo);
        }
        p += (size_t)dlc * 2u;
    }

    /* Optional 4-hex-digit millisecond timestamp suffix (adapter dependent). */
    if (line - p >= 4) {
        uint32_t ms;
        if (hex_run(buf + p, 4, &ms))
            out->timestamp_ns = (uint64_t)ms * 1000000ull;
    }
    return CANP_OK;
}

int canp_parse_slcan_batch(const char *buf, size_t len, canp_frame *out,
                           size_t cap, size_t *n_parsed, size_t *consumed)
{
    if (!buf || !out || !n_parsed || !consumed) return CANP_ERR_NULL_ARG;
    *n_parsed = 0;
    *consumed = 0;

    size_t off = 0;
    while (off < len && *n_parsed < cap) {
        size_t used = 0;
        int rc = canp_parse_slcan(buf + off, len - off, out + *n_parsed, &used);
        if (rc == CANP_OK) {
            (*n_parsed)++;
            off += used;
            *consumed = off;
        } else if (rc == CANP_ERR_TRUNCATED) {
            break;                     /* partial tail: caller re-feeds it */
        } else {
            off += used ? used : 1;    /* resync past the bad line */
            *consumed = off;
        }
    }
    return CANP_OK;
}

/* ----------------------------------------------------- SocketCAN parser */

int canp_parse_socketcan(const uint8_t *buf, size_t len,
                         canp_frame *out, size_t *consumed)
{
    if (!buf || !out || !consumed) return CANP_ERR_NULL_ARG;
    *consumed = 0;
    if (len < 16) return CANP_ERR_TRUNCATED;

    uint32_t can_id = (uint32_t)buf[0]        | ((uint32_t)buf[1] << 8)
                    | ((uint32_t)buf[2] << 16)| ((uint32_t)buf[3] << 24);
    uint8_t  dl     = buf[4];
    if (dl > 8) return CANP_ERR_BAD_DLC;

    memset(out, 0, sizeof(*out));
    int eff = (can_id & 0x80000000u) != 0;
    out->id    = can_id & (eff ? 0x1FFFFFFFu : 0x7FFu);
    out->dlc   = dl;
    out->flags = (uint8_t)((eff ? CANP_FLAG_EXTENDED : 0u) |
                           ((can_id & 0x40000000u) ? CANP_FLAG_RTR : 0u));
    memcpy(out->data, buf + 8, dl);

    *consumed = 16;
    return CANP_OK;
}

/* ------------------------------------------------------ bit extraction */

static int bits_le(const uint8_t *d, size_t dbytes,
                   uint16_t start, uint16_t len, uint64_t *out)
{
    if ((size_t)start + (size_t)len > dbytes * 8u) return CANP_ERR_OUT_OF_RANGE;
    uint64_t v = 0;
    for (uint16_t i = 0; i < len; ++i) {
        size_t b = (size_t)start + i;
        v |= (uint64_t)((d[b >> 3] >> (b & 7u)) & 1u) << i;
    }
    *out = v;
    return CANP_OK;
}

/* DBC "Motorola" sawtooth: start_bit is the signal MSB; within a byte the
 * bit index 7 is the MSB, and decoding walks down to 0 then into the next
 * higher byte. */
static int bits_be(const uint8_t *d, size_t dbytes,
                   uint16_t start, uint16_t len, uint64_t *out)
{
    size_t byte = (size_t)start >> 3;
    int    n    = (int)(start & 7u);
    uint64_t v  = 0;
    for (uint16_t i = 0; i < len; ++i) {
        if (byte >= dbytes) return CANP_ERR_OUT_OF_RANGE;
        v = (v << 1) | (uint64_t)((d[byte] >> n) & 1u);
        if (--n < 0) { n = 7; ++byte; }
    }
    *out = v;
    return CANP_OK;
}

static int validate_signal(const canp_signal *s)
{
    if (s->bit_length == 0 || s->bit_length > 64) return CANP_ERR_BAD_SIGNAL;
    if (s->endianness > CANP_BIG_ENDIAN)          return CANP_ERR_BAD_SIGNAL;
    if (s->start_bit >= CANP_MAX_PAYLOAD * 8u)    return CANP_ERR_BAD_SIGNAL;
    return CANP_OK;
}

int canp_extract_raw(const canp_frame *frame, const canp_signal *sig,
                     uint64_t *out_raw)
{
    if (!frame || !sig || !out_raw) return CANP_ERR_NULL_ARG;
    int rc = validate_signal(sig);
    if (rc != CANP_OK) return rc;
    if (frame->dlc > CANP_MAX_PAYLOAD) return CANP_ERR_BAD_DLC;

    return (sig->endianness == CANP_BIG_ENDIAN)
        ? bits_be(frame->data, frame->dlc, sig->start_bit, sig->bit_length, out_raw)
        : bits_le(frame->data, frame->dlc, sig->start_bit, sig->bit_length, out_raw);
}

static double apply_scaling(uint64_t raw, const canp_signal *sig)
{
    double phys;
    if (sig->is_signed && sig->bit_length < 64 &&
        ((raw >> (sig->bit_length - 1)) & 1u)) {
        raw |= ~((1ull << sig->bit_length) - 1ull);      /* sign extend */
        phys = (double)(int64_t)raw;
    } else if (sig->is_signed) {
        phys = (double)(int64_t)raw;
    } else {
        phys = (double)raw;
    }
    return phys * sig->scale + sig->offset;
}

int canp_extract_signal(const canp_frame *frame, const canp_signal *sig,
                        double *out_value)
{
    if (!out_value) return CANP_ERR_NULL_ARG;
    uint64_t raw = 0;
    int rc = canp_extract_raw(frame, sig, &raw);
    if (rc != CANP_OK) return rc;
    *out_value = apply_scaling(raw, sig);
    return CANP_OK;
}

int canp_extract_signals(const canp_frame *frame, const canp_signal *sigs,
                         size_t n, double *out_values)
{
    if (!frame || !sigs || !out_values) return CANP_ERR_NULL_ARG;
    for (size_t i = 0; i < n; ++i) {
        int rc = canp_extract_signal(frame, &sigs[i], &out_values[i]);
        if (rc != CANP_OK) return rc;
    }
    return CANP_OK;
}

int canp_extract_signal_series(const canp_frame *frames, size_t n,
                               const canp_signal *sig, double *out_values)
{
    if (!frames || !sig || !out_values) return CANP_ERR_NULL_ARG;
    for (size_t i = 0; i < n; ++i) {
        int rc = canp_extract_signal(&frames[i], sig, &out_values[i]);
        if (rc != CANP_OK) return rc;
    }
    return CANP_OK;
}
