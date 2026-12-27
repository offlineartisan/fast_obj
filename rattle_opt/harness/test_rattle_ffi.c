/* SPDX-License-Identifier: MIT */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

#include "fast_obj_rattle.h"

#define FAST_OBJ_IMPLEMENTATION
#include "../../fast_obj.h"

static uint32_t f32_bits(float f) {
    uint32_t u;
    memcpy(&u, &f, sizeof(u));
    return u;
}

static const double POWER_10_NEG_SIGNED[2][MAX_POWER] = {
    {
        1.0e0,   1.0e-1,  1.0e-2,  1.0e-3,  1.0e-4,  1.0e-5,  1.0e-6,  1.0e-7,  1.0e-8,  1.0e-9,
        1.0e-10, 1.0e-11, 1.0e-12, 1.0e-13, 1.0e-14, 1.0e-15, 1.0e-16, 1.0e-17, 1.0e-18, 1.0e-19,
    },
    {
        -1.0e0,   -1.0e-1,  -1.0e-2,  -1.0e-3,  -1.0e-4,  -1.0e-5,  -1.0e-6,  -1.0e-7,  -1.0e-8,  -1.0e-9,
        -1.0e-10, -1.0e-11, -1.0e-12, -1.0e-13, -1.0e-14, -1.0e-15, -1.0e-16, -1.0e-17, -1.0e-18, -1.0e-19,
    }
};

int main(void) {
    /* 1. Boundary sweep of is_4_digits (16^4 = 65,536 byte quadruples) */
    static const uint8_t bvals[16] = {
        0x00, 0x0a, 0x20, 0x2e, 0x2f, 0x30, 0x31, 0x38,
        0x39, 0x3a, 0x7f, 0x80, 0xb9, 0xba, 0xd0, 0xff
    };
    for (int i0 = 0; i0 < 16; i0++)
    for (int i1 = 0; i1 < 16; i1++)
    for (int i2 = 0; i2 < 16; i2++)
    for (int i3 = 0; i3 < 16; i3++) {
        uint8_t b0 = bvals[i0], b1 = bvals[i1], b2 = bvals[i2], b3 = bvals[i3];
        uint32_t rb = fast_obj_rattle_is_4_digits_base(b0, b1, b2, b3);
        uint32_t ro = fast_obj_rattle_is_4_digits_opt(b0, b1, b2, b3);
        if (rb != ro) {
            fprintf(stderr, "FAIL is_4_digits (%u,%u,%u,%u): base=%u opt=%u\n", b0, b1, b2, b3, rb, ro);
            return 1;
        }
    }

    /* 2. Exhaustive sweep of all 10,000 valid 4-digit strings */
    for (uint32_t v = 0; v < 10000; v++) {
        uint8_t b0 = (uint8_t)('0' + (v / 1000) % 10);
        uint8_t b1 = (uint8_t)('0' + (v / 100) % 10);
        uint8_t b2 = (uint8_t)('0' + (v / 10) % 10);
        uint8_t b3 = (uint8_t)('0' + v % 10);
        uint32_t rb = fast_obj_rattle_parse_4_digits_base(b0, b1, b2, b3);
        uint32_t ro = fast_obj_rattle_parse_4_digits_opt(b0, b1, b2, b3);
        if (rb != v || ro != v) {
            fprintf(stderr, "FAIL parse_4_digits %u: base=%u opt=%u\n", v, rb, ro);
            return 1;
        }
    }

    /* 3. Direct FFI parity on 100,000 OBJ-style floats (%.6f & %.8f) */
    uint64_t rng = 0x123456789abcdef0ULL;
    size_t n_checked = 0;
    for (int i = 0; i < 100000; i++) {
        rng = rng * 6364136223846793005ULL + 1442695040888963407ULL;
        double x = ((double)(int32_t)(rng >> 32) / 2147483648.0) * 1000.0;
        char buf[64];
        int prec = (i & 1) ? 8 : 6;
        int len = snprintf(buf, sizeof(buf), prec == 8 ? "%.8f\n" : "%.6f\n", x);
        int neg = (buf[0] == '-');
        size_t int_start = (size_t)neg;
        const char *dot = strchr(buf, '.');
        size_t int_len = (size_t)(dot - (buf + int_start));
        size_t frac_start = (size_t)(dot - buf) + 1;
        size_t frac_len = (size_t)prec;

        float v_up;
        parse_float(buf, &v_up);
        float v_base = fast_obj_rattle_parse_decimal_base(
            (const uint8_t *)buf, (size_t)len, int_start, int_len, frac_start, frac_len,
            POWER_10_POS[frac_len], neg ? -1.0 : 1.0);
        float v_opt = fast_obj_rattle_parse_decimal_opt(
            (const uint8_t *)buf, (size_t)len, int_start, int_len, frac_start, frac_len,
            POWER_10_NEG_SIGNED[neg][frac_len]);
        float v_ref = strtof(buf, NULL);

        if (f32_bits(v_base) != f32_bits(v_up)) {
            fprintf(stderr, "FAIL rattle_base vs upstream on '%.*s': 0x%08x vs 0x%08x\n",
                    len - 1, buf, f32_bits(v_base), f32_bits(v_up));
            return 1;
        }
        if (f32_bits(v_opt) != f32_bits(v_ref) || f32_bits(v_opt) != f32_bits(v_up)) {
            fprintf(stderr, "FAIL rattle_opt vs strtof/upstream on '%.*s': opt=0x%08x ref=0x%08x up=0x%08x\n",
                    len - 1, buf, f32_bits(v_opt), f32_bits(v_ref), f32_bits(v_up));
            return 1;
        }
        n_checked++;
    }

    printf("RATTLE FFI PARITY PASS: 65536 is_4_digits + 10000 parse_4_digits + %zu decimal floats (0 diffs)\n",
           n_checked);
    return 0;
}
