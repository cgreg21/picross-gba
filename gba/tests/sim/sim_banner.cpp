#include "sim_banner.h"

#include <cstdlib>

#include "sim_bmp.h"

namespace picross::sim {
namespace {

constexpr int PICTURE_WIDTH = 144;
constexpr int PICTURE_HEIGHT = 54;
constexpr int SLICE_WIDTH = 48;
constexpr int SLICE_X = 8;
constexpr int SLICE_Y = 5;

constexpr uint16_t rgb(int r, int g, int b) {
    return static_cast<uint16_t>(r >> 3 | (g >> 3) << 5 | (b >> 3) << 10);
}

void plot_line(std::vector<uint16_t>& picture, int x0, int y0, int x1, int y1, int thickness, uint16_t color) {
    int steps = std::abs(x1 - x0) > std::abs(y1 - y0) ? std::abs(x1 - x0) : std::abs(y1 - y0);
    for (int step = 0; step <= steps; ++step) {
        int x = x0 + (x1 - x0) * step / (steps ? steps : 1);
        int y = y0 + (y1 - y0) * step / (steps ? steps : 1);
        for (int dy = 0; dy < thickness; ++dy) {
            for (int dx = 0; dx < thickness; ++dx) {
                if (x + dx < PICTURE_WIDTH && y + dy < PICTURE_HEIGHT) {
                    picture[(y + dy) * PICTURE_WIDTH + x + dx] = color;
                }
            }
        }
    }
}

} // namespace

std::string load_banner(const std::string& path, Banner& banner) {
    IndexedImage image;
    std::string error = load_indexed_bmp(path, image);
    if (!error.empty()) return error;
    bool wide = image.width >= image.height;
    int frame_size = wide ? image.height : image.width;
    int frames = (wide ? image.width : image.height) / Banner::FRAME_SIZE;
    if (frame_size != Banner::FRAME_SIZE || frames < Banner::FRAMES) {
        return path + ": expected three 64x64 frames, got " + std::to_string(image.width) + "x" +
               std::to_string(image.height);
    }
    banner.pixels.assign(Banner::FRAMES * Banner::FRAME_SIZE * Banner::FRAME_SIZE, Banner::TRANSPARENT);
    for (int frame = 0; frame < Banner::FRAMES; ++frame) {
        int left = wide ? frame * Banner::FRAME_SIZE : 0;
        int top = wide ? 0 : frame * Banner::FRAME_SIZE;
        for (int y = 0; y < Banner::FRAME_SIZE; ++y) {
            for (int x = 0; x < Banner::FRAME_SIZE; ++x) {
                uint8_t index = image.indexes[(top + y) * image.width + left + x];
                if (index != 0) {
                    banner.pixels[(frame * Banner::FRAME_SIZE + y) * Banner::FRAME_SIZE + x] = image.palette[index];
                }
            }
        }
    }
    return "";
}

void placeholder_banner(Banner& banner) {
    std::vector<uint16_t> picture(PICTURE_WIDTH * PICTURE_HEIGHT, rgb(88, 58, 30));
    uint16_t gold = rgb(232, 184, 72);
    for (int x = 0; x < PICTURE_WIDTH; ++x) {
        picture[x] = gold;
        picture[(PICTURE_HEIGHT - 1) * PICTURE_WIDTH + x] = gold;
    }
    for (int y = 0; y < PICTURE_HEIGHT; ++y) {
        picture[y * PICTURE_WIDTH] = gold;
        picture[y * PICTURE_WIDTH + PICTURE_WIDTH - 1] = gold;
    }
    plot_line(picture, 52, 46, 84, 14, 3, rgb(176, 120, 64)); // handle
    plot_line(picture, 70, 4, 98, 26, 3, rgb(200, 200, 212)); // head

    banner.pixels.assign(Banner::FRAMES * Banner::FRAME_SIZE * Banner::FRAME_SIZE, Banner::TRANSPARENT);
    for (int frame = 0; frame < Banner::FRAMES; ++frame) {
        for (int y = 0; y < PICTURE_HEIGHT; ++y) {
            for (int x = 0; x < SLICE_WIDTH; ++x) {
                int target = (frame * Banner::FRAME_SIZE + SLICE_Y + y) * Banner::FRAME_SIZE + SLICE_X + x;
                banner.pixels[target] = picture[y * PICTURE_WIDTH + frame * SLICE_WIDTH + x];
            }
        }
    }
}

} // namespace picross::sim
