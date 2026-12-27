/* SPDX-License-Identifier: MIT */
#ifndef FAST_OBJ_RATTLE_H
#define FAST_OBJ_RATTLE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Returns 1 iff all four bytes are ASCII decimal digits '0'..'9'. */
uint32_t fast_obj_rattle_is_4_digits_base(uint8_t b0, uint8_t b1, uint8_t b2, uint8_t b3);
uint32_t fast_obj_rattle_is_4_digits_opt(uint8_t b0, uint8_t b1, uint8_t b2, uint8_t b3);

/* Parses four ASCII decimal digits into 0..=9999 (or 0 if any byte is not a digit). */
uint32_t fast_obj_rattle_parse_4_digits_base(uint8_t b0, uint8_t b1, uint8_t b2, uint8_t b3);
uint32_t fast_obj_rattle_parse_4_digits_opt(uint8_t b0, uint8_t b1, uint8_t b2, uint8_t b3);

/* Preconditions:
 * - buf_ptr non-NULL with buf_len >= max(int_start + int_len, frac_start + frac_len)
 * - int_len + frac_len <= 18
 * - All bytes in [int_start, int_start + int_len) and [frac_start, frac_start + frac_len)
 *   are ASCII decimal digits '0'..'9'.
 */
float fast_obj_rattle_parse_decimal_opt(
    const uint8_t *buf_ptr,
    size_t buf_len,
    size_t int_start,
    size_t int_len,
    size_t frac_start,
    size_t frac_len,
    double signed_inv_pow10);

float fast_obj_rattle_parse_decimal_base(
    const uint8_t *buf_ptr,
    size_t buf_len,
    size_t int_start,
    size_t int_len,
    size_t frac_start,
    size_t frac_len,
    double div_pow10,
    double sign);

#ifdef __cplusplus
}
#endif

#endif /* FAST_OBJ_RATTLE_H */
