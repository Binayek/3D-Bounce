#include "loadBMP.h"

#include <algorithm>
#include <cstddef>
#include <fstream>
#include <limits>

namespace {
std::uint16_t readU16(const unsigned char* p) {
    return static_cast<std::uint16_t>(p[0] | (static_cast<unsigned int>(p[1]) << 8));
}

std::uint32_t readU32(const unsigned char* p) {
    return static_cast<std::uint32_t>(p[0]) |
           (static_cast<std::uint32_t>(p[1]) << 8) |
           (static_cast<std::uint32_t>(p[2]) << 16) |
           (static_cast<std::uint32_t>(p[3]) << 24);
}

std::int32_t readI32(const unsigned char* p) {
    return static_cast<std::int32_t>(readU32(p));
}
}

bool loadBMP(const std::string& filename, Image& image, std::string& error) {
    image = {};
    error.clear();

    std::ifstream file(filename, std::ios::binary);
    if (!file) {
        error = "Could not open BMP file: " + filename;
        return false;
    }

    unsigned char fileHeader[14]{};
    file.read(reinterpret_cast<char*>(fileHeader), sizeof(fileHeader));
    if (!file || fileHeader[0] != 'B' || fileHeader[1] != 'M') {
        error = "Invalid BMP file header: " + filename;
        return false;
    }

    const std::uint32_t pixelOffset = readU32(fileHeader + 10);
    unsigned char dibSizeBytes[4]{};
    file.read(reinterpret_cast<char*>(dibSizeBytes), 4);
    if (!file) {
        error = "Truncated BMP DIB header: " + filename;
        return false;
    }
    const std::uint32_t dibSize = readU32(dibSizeBytes);
    if (dibSize < 40) {
        error = "Only Windows BMP headers of at least 40 bytes are supported.";
        return false;
    }

    unsigned char dib[36]{};
    file.read(reinterpret_cast<char*>(dib), sizeof(dib));
    if (!file) {
        error = "Truncated BMP image information: " + filename;
        return false;
    }

    const std::int32_t signedWidth = readI32(dib + 0);
    const std::int32_t signedHeight = readI32(dib + 4);
    const std::uint16_t planes = readU16(dib + 8);
    const std::uint16_t bitsPerPixel = readU16(dib + 10);
    const std::uint32_t compression = readU32(dib + 12);

    if (signedWidth <= 0 || signedHeight == 0 || signedHeight == std::numeric_limits<std::int32_t>::min()) {
        error = "BMP dimensions are invalid.";
        return false;
    }
    if (planes != 1 || (bitsPerPixel != 24 && bitsPerPixel != 32) || compression != 0) {
        error = "BMP must be uncompressed 24-bit or 32-bit RGB.";
        return false;
    }

    const std::uint64_t width = static_cast<std::uint64_t>(signedWidth);
    const std::uint64_t height = static_cast<std::uint64_t>(signedHeight < 0 ? -signedHeight : signedHeight);
    const std::uint64_t bytesPerPixel = bitsPerPixel / 8;
    const std::uint64_t rowStride = ((width * bytesPerPixel + 3) / 4) * 4;
    const std::uint64_t outputSize = width * height * bytesPerPixel;
    if (width > 32768 || height > 32768 || outputSize > 1024ULL * 1024ULL * 1024ULL ||
        rowStride > std::numeric_limits<std::size_t>::max()) {
        error = "BMP dimensions are too large.";
        return false;
    }

    file.seekg(static_cast<std::streamoff>(pixelOffset), std::ios::beg);
    if (!file) {
        error = "Invalid BMP pixel-data offset.";
        return false;
    }

    std::vector<unsigned char> row(static_cast<std::size_t>(rowStride));
    image.width = static_cast<int>(width);
    image.height = static_cast<int>(height);
    image.channels = static_cast<int>(bytesPerPixel);
    image.pixels.resize(static_cast<std::size_t>(outputSize));

    const bool sourceIsBottomUp = signedHeight > 0;
    for (std::uint64_t outputY = 0; outputY < height; ++outputY) {
        file.read(reinterpret_cast<char*>(row.data()), static_cast<std::streamsize>(rowStride));
        if (!file) {
            image = {};
            error = "BMP pixel data is truncated.";
            return false;
        }
        const std::size_t destinationRow = static_cast<std::size_t>(outputY * width * bytesPerPixel);
        for (std::uint64_t x = 0; x < width; ++x) {
            const std::size_t source = static_cast<std::size_t>(x * bytesPerPixel);
            const std::size_t destination = destinationRow + static_cast<std::size_t>(x * bytesPerPixel);
            image.pixels[destination + 0] = row[source + 2]; // R
            image.pixels[destination + 1] = row[source + 1]; // G
            image.pixels[destination + 2] = row[source + 0]; // B
            // BI_RGB does not define a reliable alpha channel; make 32-bit RGB opaque.
            if (bytesPerPixel == 4) image.pixels[destination + 3] = 255;
        }
    }

    // Positive-height BMPs arrive bottom row first (already OpenGL order).
    // Negative-height BMPs arrive top row first; flip the normalized rows.
    if (!sourceIsBottomUp) {
        const std::size_t rowBytes = static_cast<std::size_t>(width * bytesPerPixel);
        for (std::size_t y = 0; y < static_cast<std::size_t>(height / 2); ++y) {
            auto first = image.pixels.begin() + static_cast<std::ptrdiff_t>(y * rowBytes);
            auto last = image.pixels.begin() + static_cast<std::ptrdiff_t>((height - 1 - y) * rowBytes);
            for (std::size_t i = 0; i < rowBytes; ++i) std::swap(first[i], last[i]);
        }
    }

    return true;
}
