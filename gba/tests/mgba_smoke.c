// PATH_MAX (used by mGBA's public structs) needs POSIX/GNU extensions under -std=c11.
#define _GNU_SOURCE
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

// flags.h records how the packaged libmgba was built (struct layouts, color_t).
#if defined(__has_include)
#if __has_include(<mgba/flags.h>)
#include <mgba/flags.h>
#endif
#endif
#include <mgba/core/core.h>
#include <mgba/core/log.h>

static void log_errors(struct mLogger* logger, int category, enum mLogLevel level, const char* format, va_list args) {
    (void) logger;
    if(!(level & (mLOG_FATAL | mLOG_ERROR))) {
        return;
    }
    fprintf(stderr, "mgba: %s: ", mLogCategoryName(category));
    vfprintf(stderr, format, args);
    fputc('\n', stderr);
}

static struct mLogger quiet_logger = { log_errors, NULL };

static void destroy(struct mCore* core) {
    mCoreConfigDeinit(&core->config);
    core->deinit(core);
}

int main(int argc, char** argv) {
    if(argc != 2) {
        fprintf(stderr, "usage: %s ROM.gba\n", argv[0]);
        return 2;
    }
    mLogSetDefaultLogger(&quiet_logger);

    struct mCore* core = mCoreFind(argv[1]);
    if(!core || !core->init(core)) {
        fprintf(stderr, "mGBA could not initialize the ROM core\n");
        return 1;
    }
    mCoreInitConfig(core, NULL);

    unsigned width = 0;
    unsigned height = 0;
    core->desiredVideoDimensions(core, &width, &height);
    color_t* pixels = calloc((size_t) width * height, sizeof(*pixels));
    if(!pixels) {
        destroy(core);
        return 1;
    }

    core->setVideoBuffer(core, pixels, width);
    if(!mCoreLoadFile(core, argv[1])) {
        fprintf(stderr, "mGBA could not load %s\n", argv[1]);
        free(pixels);
        destroy(core);
        return 1;
    }

    core->reset(core);
    for(int frame = 0; frame < 120; ++frame) {
        core->runFrame(core);
    }

    size_t visible_pixels = 0;
    for(size_t i = 0; i < (size_t) width * height; ++i) {
        visible_pixels += (pixels[i] & M_COLOR_WHITE) != 0;
    }

    printf("mGBA rendered %ux%u: %zu non-black pixels\n", width, height, visible_pixels);
    free(pixels);
    destroy(core);
    return width == 240 && height == 160 && visible_pixels > 100 ? 0 : 1;
}
