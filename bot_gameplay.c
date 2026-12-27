#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define SIZE 500740
#define OUT_OFF 234660
#define AUD_OFF 490660
#define AUD_FLOATS 2520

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

    uint8_t *rgb = (uint8_t *)malloc(320 * 200 * 3);
    const uint8_t *fb = (const uint8_t *)g + OUT_OFF;
    const float *aud = (const float *)((const uint8_t *)g + AUD_OFF);

    const int TOTAL_TICKS = 525; // 15 seconds at 35 FPS
    for (int t = 0; t < TOTAL_TICKS; t++) {
        uint32_t keys = 0;
        float dyaw = 0.0f;
        float dpitch = 0.0f;
        uint32_t slot = 0;

        if (t < 35) {
            // Look slightly right and walk out of shelter
            dyaw = 0.015f;
            keys = KEY_FWD;
        } else if (t < 90) {
            // Walk & jump across terrain
            keys = KEY_FWD | KEY_SPRINT;
            if (t == 50 || t == 75) keys |= KEY_JUMP;
            dyaw = -0.012f;
        } else if (t < 150) {
            // Pan around & approach ground/trees
            keys = KEY_FWD;
            dyaw = 0.02f;
            if (t < 115) dpitch = 0.012f; // look slightly down
        } else if (t < 220) {
            // Break blocks in front
            if (t % 12 == 0) keys |= KEY_BREAK;
            if (t > 180) dyaw = 0.01f;
        } else if (t < 310) {
            // Switch to cobble (slot 7) and torch (slot 8) and place blocks
            if (t == 221) slot = 7;
            if (t == 260) slot = 8;
            if (t == 235 || t == 250 || t == 275 || t == 290) keys |= KEY_PLACE;
            if (t > 240 && t < 280) dpitch = -0.006f;
            dyaw = -0.008f;
        } else if (t < 420) {
            // Toggle fly mode at t=310, fly up and pan over the world
            if (t == 310) keys |= KEY_FLY;
            keys |= KEY_JUMP | KEY_FWD;
            if (t < 350) dpitch = 0.008f;
            dyaw = 0.022f;
        } else {
            // Fast-forward to sunset/night while orbiting in the air
            keys = KEY_TIME | KEY_LEFT;
            dyaw = 0.025f;
        }

        tick(g, keys, dyaw, dpitch, slot);

        for (int i = 0; i < 320 * 200; i++) {
            rgb[i * 3 + 0] = fb[i * 4 + 0];
            rgb[i * 3 + 1] = fb[i * 4 + 1];
            rgb[i * 3 + 2] = fb[i * 4 + 2];
        }
        fwrite(rgb, 1, 320 * 200 * 3, fv);
        fwrite(aud, sizeof(float), AUD_FLOATS, fa);
    }

    free(rgb);
    fclose(fv);
    fclose(fa);
    free(g);
    printf("Recorded %d ticks (15.0s @ 35fps)\n", TOTAL_TICKS);
    return 0;
}
