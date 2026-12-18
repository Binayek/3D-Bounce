#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Owns its pixel memory. Rows are stored bottom-to-top for straightforward
// upload to OpenGL; channels is either 3 (RGB) or 4 (RGBA).
struct Image {
    int width{0};
    int height{0};
    int channels{0};
    std::vector<std::uint8_t> pixels;
};

// Supports uncompressed 24-bit and 32-bit Windows BMP files.
// Returns false and fills error on unsupported/corrupt input.
bool loadBMP(const std::string& filename, Image& image, std::string& error);
