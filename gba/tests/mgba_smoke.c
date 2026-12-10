#include <mgba/core/core.h>

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char** argv) {
    if(argc != 2) {
        fprintf(stderr, "usage: %s ROM.gba\n", argv[0]);
        return 2;
    }

    struct mCore* core = mCoreFind(argv[1]);
    if(!core || !core->init(core)) {
        fprintf(stderr, "mGBA could not initialize the ROM core\n");
        return 1;
    }

    unsigned width = 0;
    unsigned height = 0;
    core->baseVideoSize(core, &width, &height);
    mColor* pixels = calloc((size_t) width * height, sizeof(*pixels));
    if(!pixels) {
        core->deinit(core);
        return 1;
    }

    core->setVideoBuffer(core, pixels, width);
    if(!mCoreLoadFile(core, argv[1])) {
        fprintf(stderr, "mGBA could not load %s\n", argv[1]);
        free(pixels);
        core->deinit(core);
        return 1;
    }

    core->reset(core);
    for(int frame = 0; frame < 120; ++frame) {
        core->runFrame(core);
    }

    size_t visible_pixels = 0;
    for(size_t i = 0; i < (size_t) width * height; ++i) {
        visible_pixels += pixels[i] != 0;
    }

    printf("mGBA rendered %ux%u: %zu non-black pixels\n", width, height, visible_pixels);
    free(pixels);
    core->deinit(core);
    return width == 240 && height == 160 && visible_pixels > 100 ? 0 : 1;
}
