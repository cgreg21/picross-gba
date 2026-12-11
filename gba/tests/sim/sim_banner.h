#ifndef SIM_BANNER_H
#define SIM_BANNER_H

#include <cstdint>
#include <string>
#include <vector>

namespace picross::sim {

// The title banner: three 64x64 sprite frames, each holding a 48x54 slice of
// the 144x54 picture at offset (8, 5). Pixels are BGR555 or TRANSPARENT.
struct Banner {
    static constexpr int FRAMES = 3;
    static constexpr int FRAME_SIZE = 64;
    static constexpr uint16_t TRANSPARENT = 0x8000;

    std::vector<uint16_t> pixels; // frame-major, rows top-down

    uint16_t pixel(int frame, int x, int y) const {
        return pixels[(frame * FRAME_SIZE + y) * FRAME_SIZE + x];
    }
};

// Loads graphics/picross_banner.bmp (frames side by side or stacked).
// Returns an error message and leaves `banner` untouched on failure.
std::string load_banner(const std::string& path, Banner& banner);
// Dark bronze plate with a gold border and a pick-axe.
void placeholder_banner(Banner& banner);

} // namespace picross::sim

#endif
