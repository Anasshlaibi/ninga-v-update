#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "../neon_bayer_pack.h"

static int verify_known_vectors(void) {
    static const uint16_t vec[16] = {
        0x000, 0x001, 0x00F, 0x0FF,
        0xF00, 0xFFF, 0x555, 0xAAA,
        0x123, 0x456, 0x789, 0xABC,
        0xDEF, 0x800, 0x001, 0xFFE
    };
    uint8_t scalar_out[24] = {0};
    uint8_t active_out[24] = {0};

    vraw_pack_u16_to_12bit_scalar(vec, scalar_out, 16);
    vraw_pack_u16_to_12bit(vec, active_out, 16);

    /* First pair: 0x000, 0x001 -> 00 00 01; third pair: 0xF00, 0xFFF -> F0 0F FF */
    if (scalar_out[0] != 0x00 || scalar_out[1] != 0x00 || scalar_out[2] != 0x01) {
        fprintf(stderr, "FAIL: unexpected packed bytes for pair 0\n");
        return 1;
    }
    if (scalar_out[6] != 0xF0 || scalar_out[7] != 0x0F || scalar_out[8] != 0xFF) {
        fprintf(stderr, "FAIL: unexpected packed bytes for pair 2\n");
        return 1;
    }
    if (memcmp(scalar_out, active_out, sizeof(scalar_out)) != 0) {
        fprintf(stderr, "FAIL: scalar vs active backend mismatch on 16-pixel vector\n");
        return 1;
    }
    return 0;
}

static int verify_4k_scanline_and_bench(void) {
    enum { W = 3840, H = 2160, OUT_BYTES = (W * 12) / 8 };
    uint16_t *row_in = (uint16_t *)malloc((size_t)W * sizeof(uint16_t));
    uint8_t *ref_out = (uint8_t *)malloc(OUT_BYTES);
    uint8_t *act_out = (uint8_t *)malloc(OUT_BYTES);
    if (!row_in || !ref_out || !act_out) {
        free(row_in);
        free(ref_out);
        free(act_out);
        return 1;
    }

    for (size_t x = 0; x < W; ++x) {
        row_in[x] = (uint16_t)(((x * 263U + 17U) & 0x0FFFU) | ((x & 1U) ? 0x8000U : 0U));
    }

    vraw_pack_u16_to_12bit_scalar(row_in, ref_out, W);
    vraw_pack_u16_to_12bit(row_in, act_out, W);
    if (memcmp(ref_out, act_out, OUT_BYTES) != 0) {
        fprintf(stderr, "FAIL: scalar vs active mismatch on 3840px UHD row\n");
        free(row_in);
        free(ref_out);
        free(act_out);
        return 1;
    }

    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    for (int f = 0; f < 4; ++f) {
        for (int y = 0; y < H; ++y) {
            vraw_pack_u16_to_12bit(row_in, act_out, W);
        }
    }
    clock_gettime(CLOCK_MONOTONIC, &t1);
    double ms = (t1.tv_sec - t0.tv_sec) * 1000.0 + (t1.tv_nsec - t0.tv_nsec) / 1000000.0;

#ifdef __ARM_NEON
    const char *backend = "ARM64_NEON_SIMD";
#else
    const char *backend = "HOST_SCALAR";
#endif
    printf("[PASS] neon_bayer_pack (%s): 4 x 4K UHD bit-exact parity verified in %.2f ms\n", backend, ms);

    free(row_in);
    free(ref_out);
    free(act_out);
    return 0;
}

int main(void) {
    if (verify_known_vectors() != 0) return 1;
    if (verify_4k_scanline_and_bench() != 0) return 1;
    return 0;
}
