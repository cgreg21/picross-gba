#include "sim_bmp.h"

#include <fstream>
#include <iterator>

namespace picross::sim {
namespace {

uint32_t read_u32(const std::vector<uint8_t>& data, size_t offset) {
    return data[offset] | data[offset + 1] << 8 | data[offset + 2] << 16 |
           static_cast<uint32_t>(data[offset + 3]) << 24;
}

int read_u16(const std::vector<uint8_t>& data, size_t offset) {
    return data[offset] | data[offset + 1] << 8;
}

} // namespace

std::string load_indexed_bmp(const std::string& path, IndexedImage& image) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return "cannot open " + path;
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (data.size() < 54 || data[0] != 'B' || data[1] != 'M') return path + ": not a BMP file";

    size_t pixel_offset = read_u32(data, 10);
    size_t header_size = read_u32(data, 14);
    long width = static_cast<int32_t>(read_u32(data, 18));
    long height = static_cast<int32_t>(read_u32(data, 22));
    int bpp = read_u16(data, 28);
    uint32_t colors = read_u32(data, 46);
    if (header_size < 40) return path + ": unsupported BMP header";
    if (bpp != 4 && bpp != 8) return path + ": " + std::to_string(bpp) + " bpp, expected an indexed 4 or 8 bpp BMP";
    if (read_u32(data, 30) != 0) return path + ": compressed BMP files are not supported";
    bool top_down = height < 0;
    if (top_down) height = -height;
    if (width <= 0 || height <= 0 || width > 4096 || height > 4096) return path + ": bad BMP dimensions";
    if (colors == 0 || colors > (1u << bpp)) colors = 1u << bpp;

    size_t palette_offset = 14 + header_size;
    size_t stride = (static_cast<size_t>(width) * bpp + 31) / 32 * 4;
    if (palette_offset + colors * 4 > data.size() || pixel_offset + stride * height > data.size()) {
        return path + ": truncated BMP file";
    }

    image.width = static_cast<int>(width);
    image.height = static_cast<int>(height);
    image.palette.assign(256, 0);
    for (uint32_t index = 0; index < colors; ++index) {
        const uint8_t* entry = &data[palette_offset + index * 4]; // B, G, R, reserved
        image.palette[index] = static_cast<uint16_t>(entry[2] >> 3 | (entry[1] >> 3) << 5 | (entry[0] >> 3) << 10);
    }
    image.indexes.assign(static_cast<size_t>(width) * height, 0);
    for (long y = 0; y < height; ++y) {
        const uint8_t* row = &data[pixel_offset + stride * (top_down ? y : height - 1 - y)];
        for (long x = 0; x < width; ++x) {
            uint8_t value = bpp == 8 ? row[x] : (x % 2 == 0 ? row[x / 2] >> 4 : row[x / 2] & 0x0F);
            image.indexes[y * width + x] = value;
        }
    }
    return "";
}

} // namespace picross::sim
