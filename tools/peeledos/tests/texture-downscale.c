// libctru homebrew regression test. Build as the main.c of a 3DS application.
#include <3ds.h>
#include <stdio.h>

static unsigned tiled_index(unsigned x, unsigned y, unsigned width) {
    unsigned offset = 0;
    for (unsigned bit = 0; bit < 3; ++bit) {
        offset |= ((x >> bit) & 1u) << (2 * bit);
        offset |= ((y >> bit) & 1u) << (2 * bit + 1);
    }
    return ((y / 8) * (width / 8) + x / 8) * 64 + offset;
}

static unsigned input_value(unsigned index) {
    const unsigned block = index / 4;
    const unsigned tap = index % 4;
    // The four sums cover all remainders modulo four. A rounded average differs
    // from the integer box filter even when both sample the correct four texels.
    return block % 61 + tap * 32 + (tap == 3 ? block % 4 : 0);
}

static unsigned check_transfer(u32* src, u32* dst, unsigned src_width, unsigned src_height,
                               bool downscale, bool flip) {
    const unsigned width = downscale ? src_width / 2 : src_width;
    const unsigned height = downscale ? src_height / 2 : src_height;
    const u32 dimensions = GX_BUFFER_DIM(src_width, src_height);
    // GX bit 5 keeps tiled input tiled, so the output can be sampled as a texture.
    const u32 flags = (1u << 5) | GX_TRANSFER_FLIP_VERT(flip) |
                      GX_TRANSFER_SCALING(downscale ? GX_TRANSFER_SCALE_XY : GX_TRANSFER_SCALE_NO);
    if (R_FAILED(GX_DisplayTransfer(src, dimensions, dst, dimensions, flags)))
        return width * height;
    gspWaitForPPF();
    GSPGPU_InvalidateDataCache(dst, width * height * sizeof(*dst));

    unsigned wrong = 0;
    for (unsigned y = 0; y < height; ++y) {
        for (unsigned x = 0; x < width; ++x) {
            const unsigned index =
                tiled_index(downscale ? 2 * x : x, downscale ? 2 * y : y, src_width);
            // The additional 0..3 in the last tap drops out in an integer average.
            const unsigned value = downscale ? (index / 4) % 61 + 48 : input_value(index);
            const unsigned output = tiled_index(x, flip ? height - 1 - y : y, width);
            wrong += dst[output] != value * 0x01010101u;
        }
    }
    return wrong;
}

int main(void) {
    gfxInitDefault();
    consoleInit(GFX_TOP, NULL);
    const unsigned pixels = 128 * 256;
    u32* src = linearAlloc(pixels * sizeof(*src));
    u32* dst = linearAlloc(pixels * sizeof(*dst));
    if (!src || !dst) return 1;
    for (unsigned i = 0; i < pixels; ++i) {
        src[i] = input_value(i) * 0x01010101u;
    }
    GSPGPU_FlushDataCache(src, pixels * sizeof(*src));
    GSPGPU_FlushDataCache(dst, pixels * sizeof(*dst));

    const unsigned rectangular = check_transfer(src, dst, 128, 256, true, false);
    const unsigned normal = check_transfer(src, dst, 64, 64, true, false);
    const unsigned flipped = check_transfer(src, dst, 64, 64, true, true);
    const unsigned plain = check_transfer(src, dst, 64, 64, false, false);
    const unsigned in_place = check_transfer(src, src, 64, 64, true, false);
    char report[160];
    snprintf(report, sizeof(report),
             "Incorrect texels\n128x256 to 64x128 %u/8192\ndownscale %u/1024\nflipped %u/1024\n"
             "copy %u/4096\nin-place %u/1024\n", rectangular, normal, flipped, plain, in_place);
    printf("%s", report);
    FILE* log = fopen("sdmc:/texture-downscale.txt", "w");
    if (log) {
        fputs(report, log);
        fclose(log);
    }
    while (aptMainLoop()) {
        hidScanInput();
        if (hidKeysDown() & KEY_START) break;
        gspWaitForVBlank();
    }
    linearFree(dst);
    linearFree(src);
    gfxExit();
    return 0;
}
