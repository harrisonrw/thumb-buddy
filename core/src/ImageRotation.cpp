//
// Created by Robert Harrison on 12/3/26.
//

#include "ImageRotation.h"
#include <cstring>
#include <cstdint>

namespace thumbbuddy::detail {
    thumbbuddy::ImageBuffer rotate(const thumbbuddy::ImageBuffer &imageBuffer, Rotation rotation) {
        const bool quarterTurn = (rotation == Rotation::clockwise90 || rotation == Rotation::clockwise270);
        const std::uint32_t outputWidth = quarterTurn ? imageBuffer.height : imageBuffer.width;
        const std::uint32_t outputHeight = quarterTurn ? imageBuffer.width : imageBuffer.height;

        std::uint32_t outputStride = outputWidth * 4; // 4 Bytes Per Pixel

        ImageBuffer outputImageBuffer {
            .width = outputWidth,
            .height = outputHeight,
            .stride = outputStride,
            .pixelFormat = PixelFormat::RGBA8
        };

        // Resize the vector.
        outputImageBuffer.pixels.resize(outputStride * outputHeight);

        // Copy the pixels.

        const std::uint32_t W = imageBuffer.width;
        const std::uint32_t H = imageBuffer.height;

        for (std::uint32_t y = 0; y < H; y++) {
            for (std::uint32_t x = 0; x < W; x++) {
                std::uint32_t dx = x;
                std::uint32_t dy = y;

                switch (rotation) {
                    case Rotation::clockwise90: {
                        dx = H - 1 - y;
                        dy = x;
                        break;
                    }
                    case Rotation::clockwise180: {
                        dx = W - 1 - x;
                        dy = H - 1 - y;
                        break;
                    }
                    case Rotation::clockwise270: {
                        dx = y;
                        dy = W - 1 - x;
                        break;
                    }
                    case Rotation::none: {
                        break; // dx, dy already equal x, y
                    }
                }

                const std::uint8_t *src = imageBuffer.pixels.data() + y * imageBuffer.stride + x * 4;
                std::uint8_t *dst = outputImageBuffer.pixels.data() + dy * outputImageBuffer.stride + dx * 4;
                std::memcpy(dst, src, 4);
            }
        }

        return outputImageBuffer;
    }
}
