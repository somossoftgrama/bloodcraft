#define _POSIX_C_SOURCE 199309L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifndef SIZE
#define SIZE 500740
#endif
#ifndef OUT_OFF
#define OUT_OFF 234660
#endif

extern void tick(void *g, uint32_t keys, float dyaw, float dpitch, uint32_t slot);

static double elapsed_ms(struct timespec a, struct timespec b) {
    return (double)(b.tv_sec - a.tv_sec) * 1000.0 + (double)(b.tv_nsec - a.tv_nsec) / 1e6;
}

int main(int argc, char **argv) {
    const char *dump_path = NULL;
    int ticks = 100;
    int bench = 0;

    if (argc >= 4 && strcmp(argv[1], "--dump") == 0) {
        dump_path = argv[2];
        ticks = atoi(argv[3]);
    } else if (argc >= 3 && strcmp(argv[1], "--bench") == 0) {
        bench = 1;
        ticks = atoi(argv[2]);
    } else if (argc == 1) {
        bench = 1;
    } else {
        fprintf(stderr, "Usage:\n  %s --dump <raw.bin> <N>\n  %s --bench <N>\n", argv[0], argv[0]);
        return 1;
    }

    if (ticks <= 0) {
        fprintf(stderr, "Tick count must be > 0\n");
        return 1;
    }

    void *g = calloc(1, SIZE);
    if (!g) {
        fprintf(stderr, "calloc(%d) failed\n", SIZE);
        return 1;
    }

    if (dump_path) {
        FILE *f = fopen(dump_path, "wb");
        if (!f) {
            fprintf(stderr, "Failed to open %s\n", dump_path);
            free(g);
            return 1;
        }
        uint8_t *rgb = (uint8_t *)malloc(320 * 200 * 3);
        if (!rgb) {
            fclose(f);
            free(g);
            return 1;
        }
        const uint8_t *fb = (const uint8_t *)g + OUT_OFF;
        for (int t = 0; t < ticks; t++) {
            tick(g, 0, 0.0f, 0.0f, 0);
            for (int i = 0; i < 320 * 200; i++) {
                rgb[i * 3 + 0] = fb[i * 4 + 0];
                rgb[i * 3 + 1] = fb[i * 4 + 1];
                rgb[i * 3 + 2] = fb[i * 4 + 2];
            }
            fwrite(rgb, 1, 320 * 200 * 3, f);
        }
        free(rgb);
        fclose(f);
        printf("Dumped %d RGB24 frames (320x200) to %s\n", ticks, dump_path);
    } else if (bench) {
        struct timespec t0, t1;
        clock_gettime(CLOCK_MONOTONIC, &t0);
        for (int t = 0; t < ticks; t++) {
            tick(g, 0, 0.0f, 0.0f, 0);
        }
        clock_gettime(CLOCK_MONOTONIC, &t1);
        double ms = elapsed_ms(t0, t1);
        printf("%d ticks in %.2f ms (%.3f ms/tick)\n", ticks, ms, ms / (double)ticks);
    }

    free(g);
    return 0;
}
