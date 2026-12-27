#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define SIZE 1877024
#define OUT_OFF 1610944
#define AUD_OFF 1866944
#define AUD_FLOATS 2520
#define KEY_DEMO 2048u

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

    const int TOTAL_TICKS = 560; // 16.0 seconds at 35 FPS
    for (int t = 0; t < TOTAL_TICKS; t++) {
        // Pulse KEY_DEMO on tick 0 to activate Cinematic Demo Camera
        uint32_t keys = (t == 0) ? KEY_DEMO : 0u;
        tick(g, keys, 0.0f, 0.0f, 0);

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
    printf("Recorded %d tech-demo ticks (16.0s @ 35fps)\n", TOTAL_TICKS);
    return 0;
}
