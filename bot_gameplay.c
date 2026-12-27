#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define SIZE 841368
#define OUT_OFF 431288
#define AUD_OFF 831288
#define AUD_FLOATS 2520

#define OFF_PX 16
#define OFF_PY 20
#define OFF_PZ 24
#define OFF_YAW 40
#define OFF_PITCH 44
#define OFF_HIT_VALID 88

#define KEY_FWD    1u
#define KEY_BACK   2u
#define KEY_LEFT   4u
#define KEY_RIGHT  8u
#define KEY_JUMP   16u
#define KEY_SNEAK  32u
#define KEY_BREAK  64u
#define KEY_PLACE  128u
#define KEY_FLY    256u
#define KEY_SPRINT 512u
#define KEY_TIME   1024u

extern void tick(void *g, uint32_t keys, float dyaw, float dpitch, uint32_t slot);

static float rd_f32(const void *g, int off) {
    return *(const float *)((const uint8_t *)g + off);
}

static uint32_t rd_u32(const void *g, int off) {
    return *(const uint32_t *)((const uint8_t *)g + off);
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <out.rgb> <out.aud>\n", argv[0]);
        return 1;
    }

    void *g = calloc(1, SIZE);
    if (!g) return 1;

    FILE *fv = fopen(argv[1], "wb");
    FILE *fa = fopen(argv[2], "wb");
    if (!fv || !fa) return 1;

    uint8_t *rgb = (uint8_t *)malloc(400 * 250 * 3);
    const uint8_t *fb = (const uint8_t *)g + OUT_OFF;
    const float *aud = (const float *)((const uint8_t *)g + AUD_OFF);

    const int TOTAL_TICKS = 560; // 16.0 seconds at 35 FPS
    int mined = 0;
    int placed = 0;

    for (int t = 0; t < TOTAL_TICKS; t++) {
        uint32_t keys = 0;
        float dyaw = 0.0f;
        float dpitch = 0.0f;
        uint32_t slot = 0;

        float cur_pitch = rd_f32(g, OFF_PITCH);
        uint32_t hit_ok = rd_u32(g, OFF_HIT_VALID);

        if (t < 45) {
            // Phase 1: Walk forward out of shelter, gentle look around
            keys = KEY_FWD;
            dyaw = 0.008f;
            float target_p = -0.08f;
            dpitch = (target_p - cur_pitch) * 0.15f;
        } else if (t < 135) {
            // Phase 2: Move & jump across terrain
            keys = KEY_FWD | KEY_SPRINT;
            if ((t >= 55 && t <= 60) || (t >= 88 && t <= 93) || (t >= 118 && t <= 123)) {
                keys |= KEY_JUMP;
            }
            dyaw = (t < 90) ? -0.012f : 0.018f;
            float target_p = -0.18f;
            dpitch = (target_p - cur_pitch) * 0.12f;
        } else if (t < 265) {
            // Phase 3: Mine blocks (aim down at terrain/stone and dig!)
            float target_p = -0.45f;
            dpitch = (target_p - cur_pitch) * 0.2f;
            if (t < 170) {
                keys = KEY_FWD;
            } else if (t < 215) {
                dyaw = 0.014f;
            } else {
                dyaw = -0.012f;
                if (t % 20 < 10) keys = KEY_LEFT;
            }
            if (hit_ok && (t % 12 < 9)) {
                keys |= KEY_BREAK;
                if (t % 12 == 8) mined++;
            }
        } else if (t < 325) {
            // Phase 4: Jump out of the pit onto sunlit ground and turn to build
            keys = KEY_BACK | KEY_JUMP;
            dyaw = 0.035f;
            float target_p = -0.22f;
            dpitch = (target_p - cur_pitch) * 0.15f;
        } else if (t < 475) {
            // Phase 5: Build a small cobble + wood + torch structure
            if (t == 326) slot = 7; // Cobble
            if (t == 385) slot = 4; // Wood
            if (t == 435) slot = 8; // Torch

            float target_p = (t < 385) ? -0.38f : -0.22f;
            dpitch = (target_p - cur_pitch) * 0.2f;

            if (t >= 340 && t < 385) {
                if (t % 16 < 8) keys |= KEY_RIGHT;
                dyaw = 0.006f;
            } else if (t >= 385 && t < 435) {
                if (t % 16 < 8) keys |= KEY_LEFT;
                dyaw = -0.005f;
            } else if (t >= 435) {
                keys |= KEY_BACK;
            }

            if (hit_ok && (t % 14 == 0)) {
                keys |= KEY_PLACE;
                placed++;
            }
        } else {
            // Phase 6: Step back, jump, and pan to admire the build
            if (t < 510) keys = KEY_BACK;
            if (t >= 512 && t <= 518) keys |= KEY_JUMP;
            dyaw = (t < 520) ? -0.012f : 0.014f;
            float target_p = -0.10f;
            dpitch = (target_p - cur_pitch) * 0.12f;
        }

        tick(g, keys, dyaw, dpitch, slot);

        for (int i = 0; i < 400 * 250; i++) {
            rgb[i * 3 + 0] = fb[i * 4 + 0];
            rgb[i * 3 + 1] = fb[i * 4 + 1];
            rgb[i * 3 + 2] = fb[i * 4 + 2];
        }
        fwrite(rgb, 1, 400 * 250 * 3, fv);
        fwrite(aud, sizeof(float), AUD_FLOATS, fa);
    }

    free(rgb);
    fclose(fv);
    fclose(fa);
    free(g);
    printf("Recorded %d ticks (16.0s @ 35fps), mined=%d, placed=%d\n", TOTAL_TICKS, mined, placed);
    return 0;
}
