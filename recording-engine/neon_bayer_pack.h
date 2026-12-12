#ifndef VERDANOVE_NEON_BAYER_PACK_H
#define VERDANOVE_NEON_BAYER_PACK_H

#include <stddef.h>
#include <stdint.h>

#ifdef __ARM_NEON
#include <arm_neon.h>
#endif

/*
 * Pack pairs of 12-bit Bayer samples stored in uint16_t pixels (low 12 bits)
 * into CinemaDNG / TIFF 12-bit packed big-endian nibble pairs:
 *   byte0 = A[11..4]
 *   byte1 = (A[3..0] << 4) | B[11..8]
 *   byte2 = B[7..0]
 * pixel_count must be even.
 */
static inline void vraw_pack_u16_to_12bit_scalar(
    const uint16_t *src,
    uint8_t *dst,
    size_t pixel_count
) {
    size_t out_idx = 0;
    for (size_t i = 0; i + 1 < pixel_count; i += 2) {
        uint16_t val_a = src[i] & 0x0FFFU;
        uint16_t val_b = src[i + 1] & 0x0FFFU;
        dst[out_idx++] = (uint8_t)((val_a >> 4) & 0xFFU);
        dst[out_idx++] = (uint8_t)(((val_a & 0x0FU) << 4) | ((val_b >> 8) & 0x0FU));
        dst[out_idx++] = (uint8_t)(val_b & 0xFFU);
    }
}

#ifdef __ARM_NEON
/*
 * ARM64 NEON SIMD 12-bit Bayer packer: processes 16 pixels (8 even + 8 odd)
 * into 24 packed bytes per iteration via vld2q_u16 + vst3_u8.
 */
static inline void vraw_pack_u16_to_12bit_neon(
    const uint16_t *src,
    uint8_t *dst,
    size_t pixel_count
) {
    size_t i = 0;
    size_t out_idx = 0;
    const uint16x8_t mask12 = vdupq_n_u16(0x0FFFU);

    for (; i + 15 < pixel_count; i += 16, out_idx += 24) {
        uint16x8x2_t pair = vld2q_u16(src + i);
        uint16x8_t a = vandq_u16(pair.val[0], mask12);
        uint16x8_t b = vandq_u16(pair.val[1], mask12);

        uint8x8_t byte0 = vmovn_u16(vshrq_n_u16(a, 4));
        uint8x8_t a_low = vshl_n_u8(vmovn_u16(a), 4);
        uint8x8_t b_high = vmovn_u16(vshrq_n_u16(b, 8));
        uint8x8_t byte1 = vorr_u8(a_low, b_high);
        uint8x8_t byte2 = vmovn_u16(b);

        uint8x8x3_t packed;
        packed.val[0] = byte0;
        packed.val[1] = byte1;
        packed.val[2] = byte2;
        vst3_u8(dst + out_idx, packed);
    }

    if (i < pixel_count) {
        vraw_pack_u16_to_12bit_scalar(src + i, dst + out_idx, pixel_count - i);
    }
}
#endif

static inline void vraw_pack_u16_to_12bit(
    const uint16_t *src,
    uint8_t *dst,
    size_t pixel_count
) {
#ifdef __ARM_NEON
    vraw_pack_u16_to_12bit_neon(src, dst, pixel_count);
#else
    vraw_pack_u16_to_12bit_scalar(src, dst, pixel_count);
#endif
}

/* Fill a synthetic 12-bit Bayer frame with a horizontal ramp + frame wave. */
static inline void vraw_fill_synthetic_12bit_bayer(
    uint8_t *pixel_buf,
    uint32_t width,
    uint32_t height,
    uint32_t frame_index,
    uint32_t step_mul
) {
    uint16_t row_u16[4096];
    const size_t row_packed_bytes = ((size_t)width * 12U) / 8U;
    if (width > 4096U) {
        return;
    }
    for (uint32_t x = 0; x < width; ++x) {
        uint16_t val = (uint16_t)(((uint32_t)x * 4095U) / width);
        row_u16[x] = (uint16_t)((val + (frame_index * step_mul)) & 0x0FFFU);
    }
    for (uint32_t y = 0; y < height; ++y) {
        vraw_pack_u16_to_12bit(row_u16, pixel_buf + ((size_t)y * row_packed_bytes), width);
    }
}

#endif /* VERDANOVE_NEON_BAYER_PACK_H */
