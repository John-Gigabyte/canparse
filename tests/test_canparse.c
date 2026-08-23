#include "canparse.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

static int failures = 0;

#define CHECK(cond, ...) do { \
    if (!(cond)) { printf("FAIL %s:%d  ", __FILE__, __LINE__); \
                   printf(__VA_ARGS__); printf("\n"); ++failures; } \
} while (0)

static void test_layout(void)
{
    CHECK(canp_sizeof_frame()  == 80, "frame size = %zu", canp_sizeof_frame());
    CHECK(canp_sizeof_signal() == 24, "signal size = %zu", canp_sizeof_signal());
}

static void test_slcan_standard(void)
{
    const char *s = "t12380011223344556677\r";
    canp_frame f; size_t used = 0;
    int rc = canp_parse_slcan(s, strlen(s), &f, &used);
    CHECK(rc == CANP_OK, "rc=%s", canp_status_string(rc));
    CHECK(f.id == 0x123, "id=%X", f.id);
    CHECK(f.dlc == 8, "dlc=%u", f.dlc);
    CHECK(!(f.flags & CANP_FLAG_EXTENDED), "unexpected EFF");
    CHECK(f.data[0] == 0x00 && f.data[7] == 0x77, "payload mismatch");
    CHECK(used == strlen(s), "consumed=%zu", used);
}

static void test_slcan_extended_and_rtr(void)
{
    const char *s = "T1FFFFFFF2DEAD\r";
    canp_frame f; size_t used = 0;
    CHECK(canp_parse_slcan(s, strlen(s), &f, &used) == CANP_OK, "eff parse");
    CHECK(f.id == 0x1FFFFFFF, "id=%X", f.id);
    CHECK(f.flags & CANP_FLAG_EXTENDED, "EFF flag missing");
    CHECK(f.data[0] == 0xDE && f.data[1] == 0xAD, "payload");

    const char *r = "r2450\r";
    CHECK(canp_parse_slcan(r, strlen(r), &f, &used) == CANP_OK, "rtr parse");
    CHECK(f.flags & CANP_FLAG_RTR, "RTR flag missing");
}

static void test_slcan_truncated_and_batch(void)
{
    canp_frame f; size_t used = 0;
    CHECK(canp_parse_slcan("t123800", 7, &f, &used) == CANP_ERR_TRUNCATED,
          "expected truncated");

    /* Two good frames, one garbage line, then a partial tail. */
    const char *stream = "t1002AABB\rZZZjunk\rt2001FF\rt300";
    canp_frame out[8]; size_t n = 0, consumed = 0;
    int rc = canp_parse_slcan_batch(stream, strlen(stream), out, 8, &n, &consumed);
    CHECK(rc == CANP_OK, "batch rc");
    CHECK(n == 2, "parsed %zu frames, expected 2", n);
    CHECK(out[0].id == 0x100 && out[1].id == 0x200, "ids %X %X",
          out[0].id, out[1].id);
    CHECK(strcmp(stream + consumed, "t300") == 0,
          "tail should be the partial frame, got '%s'", stream + consumed);
}

static void test_socketcan(void)
{
    uint8_t raw[16] = {0};
    raw[0] = 0x23; raw[1] = 0x01;            /* id 0x123, little endian */
    raw[4] = 2;                              /* len */
    raw[8] = 0xAA; raw[9] = 0xBB;
    canp_frame f; size_t used = 0;
    CHECK(canp_parse_socketcan(raw, sizeof raw, &f, &used) == CANP_OK, "sc parse");
    CHECK(f.id == 0x123 && f.dlc == 2 && used == 16, "sc fields");
    CHECK(f.data[0] == 0xAA && f.data[1] == 0xBB, "sc payload");
}

static void test_signals(void)
{
    canp_frame f;
    memset(&f, 0, sizeof f);
    f.dlc = 8;
    /* 0x12 0x34 0x56 0x78 ... */
    f.data[0] = 0x12; f.data[1] = 0x34; f.data[2] = 0x56; f.data[3] = 0x78;

    /* Little endian, bits 0..15 -> 0x3412 */
    canp_signal le = {0, 16, CANP_LITTLE_ENDIAN, 0, {0,0}, 1.0, 0.0};
    uint64_t raw = 0;
    CHECK(canp_extract_raw(&f, &le, &raw) == CANP_OK, "le extract");
    CHECK(raw == 0x3412, "le raw=%llX", (unsigned long long)raw);

    /* Big endian, start at byte0 MSB, 16 bits -> 0x1234 */
    canp_signal be = {7, 16, CANP_BIG_ENDIAN, 0, {0,0}, 1.0, 0.0};
    CHECK(canp_extract_raw(&f, &be, &raw) == CANP_OK, "be extract");
    CHECK(raw == 0x1234, "be raw=%llX", (unsigned long long)raw);

    /* Scaling: raw 0x3412 = 13330, scale 0.1, offset -40 */
    canp_signal temp = {0, 16, CANP_LITTLE_ENDIAN, 0, {0,0}, 0.1, -40.0};
    double v = 0;
    CHECK(canp_extract_signal(&f, &temp, &v) == CANP_OK, "scaled extract");
    CHECK(fabs(v - (13330 * 0.1 - 40.0)) < 1e-9, "scaled v=%f", v);

    /* Signed: 0xF0 as 8-bit signed = -16 */
    f.data[4] = 0xF0;
    canp_signal sg = {32, 8, CANP_LITTLE_ENDIAN, 1, {0,0}, 1.0, 0.0};
    CHECK(canp_extract_signal(&f, &sg, &v) == CANP_OK, "signed extract");
    CHECK(fabs(v - (-16.0)) < 1e-9, "signed v=%f", v);

    /* Out of range must be rejected, not read past the payload. */
    canp_signal bad = {60, 16, CANP_LITTLE_ENDIAN, 0, {0,0}, 1.0, 0.0};
    CHECK(canp_extract_raw(&f, &bad, &raw) == CANP_ERR_OUT_OF_RANGE, "bounds");

    /* Batch decode of one signal across many frames. */
    canp_frame frames[4];
    for (int i = 0; i < 4; ++i) {
        memset(&frames[i], 0, sizeof frames[i]);
        frames[i].dlc = 2;
        frames[i].data[0] = (uint8_t)i;
    }
    canp_signal s8 = {0, 8, CANP_LITTLE_ENDIAN, 0, {0,0}, 2.0, 1.0};
    double series[4];
    CHECK(canp_extract_signal_series(frames, 4, &s8, series) == CANP_OK, "series");
    CHECK(fabs(series[3] - 7.0) < 1e-9, "series[3]=%f", series[3]);
}

int main(void)
{
    printf("canparse %s\n", canp_version_string());
    test_layout();
    test_slcan_standard();
    test_slcan_extended_and_rtr();
    test_slcan_truncated_and_batch();
    test_socketcan();
    test_signals();
    if (failures == 0) { printf("all tests passed\n"); return 0; }
    printf("%d check(s) failed\n", failures);
    return 1;
}
