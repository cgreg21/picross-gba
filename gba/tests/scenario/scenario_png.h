#ifndef SCENARIO_PNG_H
#define SCENARIO_PNG_H

#include <cstdint>
#include <string>

namespace picross::scenario {

// Writes an 8-bit RGB PNG (row-major RGB24 input) using stored deflate
// blocks, so no compression library is needed. Returns false on I/O error.
bool write_png(const std::string& path, const uint8_t* rgb, int width, int height);

} // namespace picross::scenario

#endif
