#ifndef SIM_BMP_H
#define SIM_BMP_H

#include <cstdint>
#include <string>
#include <vector>

namespace picross::sim {

// Palette-indexed picture with rows stored top-down.
struct IndexedImage {
    int width = 0;
    int height = 0;
    std::vector<uint8_t> indexes;
    std::vector<uint16_t> palette; // 256 BGR555 entries
};

// Loads an uncompressed 4 or 8 bpp BMP. Returns an error message, or an
// empty string on success.
std::string load_indexed_bmp(const std::string& path, IndexedImage& image);

} // namespace picross::sim

#endif
