//
// Created by Robert Harrison on 12/3/26.
//

#include "ImageRotation.h"
#include <gtest/gtest.h>
#include <cstdint>
#include <utility>
#include <vector>

namespace {
    using thumbbuddy::detail::Rotation;
    using Coordinates = std::pair<std::uint32_t, std::uint32_t>;

    constexpr std::uint32_t kBytesPerPixel = 4;

    // Each pixel stores its own source coordinates: R = x, G = y. After rotating, a pixel's R and G
    // say which source pixel landed there. `padding` adds unused bytes to the end of every row.
    thumbbuddy::ImageBuffer makeTestImageBuffer(const std::uint32_t width, const std::uint32_t height,
                                                const std::uint32_t padding = 0) {
        const std::uint32_t stride = width * kBytesPerPixel + padding;
        std::vector<std::uint8_t> pixels(stride * height);

        for (std::uint32_t y = 0; y < height; y++) {
            for (std::uint32_t x = 0; x < width; x++) {
                const std::size_t offset = y * stride + x * kBytesPerPixel;
                pixels[offset] = static_cast<std::uint8_t>(x);
                pixels[offset + 1] = static_cast<std::uint8_t>(y);
                pixels[offset + 2] = 0;
                pixels[offset + 3] = 255;
            }
        }

        return { width, height, stride, thumbbuddy::PixelFormat::RGBA8, std::move(pixels) };
    }

    // The source coordinates stored in each pixel, row by row.
    std::vector<Coordinates> readCoordinates(const thumbbuddy::ImageBuffer &imageBuffer) {
        std::vector<Coordinates> coordinates;
        for (std::uint32_t y = 0; y < imageBuffer.height; y++) {
            for (std::uint32_t x = 0; x < imageBuffer.width; x++) {
                const std::size_t offset = y * imageBuffer.stride + x * kBytesPerPixel;
                coordinates.emplace_back(imageBuffer.pixels[offset], imageBuffer.pixels[offset + 1]);
            }
        }
        return coordinates;
    }

    void expectLayout(const thumbbuddy::ImageBuffer &imageBuffer, const std::uint32_t width,
                      const std::uint32_t height) {
        EXPECT_EQ(imageBuffer.width, width);
        EXPECT_EQ(imageBuffer.height, height);
        EXPECT_EQ(imageBuffer.stride, width * kBytesPerPixel);
        EXPECT_EQ(imageBuffer.pixelFormat, thumbbuddy::PixelFormat::RGBA8);
        EXPECT_EQ(imageBuffer.pixels.size(), width * height * kBytesPerPixel);
    }
}

// The source is 3x2, so a swapped width and height can't go unnoticed:
//   (0,0) (1,0) (2,0)
//   (0,1) (1,1) (2,1)
// The expected layouts are written out by hand, not computed from the mapping in rotate().

TEST(ImageRotation, None) {
    const thumbbuddy::ImageBuffer source = makeTestImageBuffer(3, 2);
    const thumbbuddy::ImageBuffer rotated = thumbbuddy::detail::rotate(source, Rotation::none);

    expectLayout(rotated, 3, 2);
    EXPECT_EQ(rotated.pixels, source.pixels);
}

TEST(ImageRotation, Clockwise90) {
    const thumbbuddy::ImageBuffer rotated = thumbbuddy::detail::rotate(makeTestImageBuffer(3, 2), Rotation::clockwise90);

    // The bottom-left pixel moves to the top-left.
    expectLayout(rotated, 2, 3);
    const std::vector<Coordinates> expected {
        {0, 1}, {0, 0},
        {1, 1}, {1, 0},
        {2, 1}, {2, 0},
    };
    EXPECT_EQ(readCoordinates(rotated), expected);
}

TEST(ImageRotation, Clockwise180) {
    const thumbbuddy::ImageBuffer rotated = thumbbuddy::detail::rotate(makeTestImageBuffer(3, 2), Rotation::clockwise180);

    // The bottom-right pixel moves to the top-left.
    expectLayout(rotated, 3, 2);
    const std::vector<Coordinates> expected {
        {2, 1}, {1, 1}, {0, 1},
        {2, 0}, {1, 0}, {0, 0},
    };
    EXPECT_EQ(readCoordinates(rotated), expected);
}

TEST(ImageRotation, Clockwise270) {
    const thumbbuddy::ImageBuffer rotated = thumbbuddy::detail::rotate(makeTestImageBuffer(3, 2), Rotation::clockwise270);

    // The top-right pixel moves to the top-left.
    expectLayout(rotated, 2, 3);
    const std::vector<Coordinates> expected {
        {2, 0}, {2, 1},
        {1, 0}, {1, 1},
        {0, 0}, {0, 1},
    };
    EXPECT_EQ(readCoordinates(rotated), expected);
}

TEST(ImageRotation, ReadsSourceUsingStride) {
    // 8 unused bytes at the end of each source row. rotate() must step rows by stride, not width * 4.
    const thumbbuddy::ImageBuffer padded = makeTestImageBuffer(3, 2, 8);
    const thumbbuddy::ImageBuffer rotated = thumbbuddy::detail::rotate(padded, Rotation::clockwise90);

    expectLayout(rotated, 2, 3);
    EXPECT_EQ(readCoordinates(rotated), readCoordinates(thumbbuddy::detail::rotate(makeTestImageBuffer(3, 2), Rotation::clockwise90)));
}

TEST(ImageRotation, FourQuarterTurnsRestoreTheImage) {
    const thumbbuddy::ImageBuffer source = makeTestImageBuffer(3, 2);
    thumbbuddy::ImageBuffer rotated = source;
    for (int turn = 0; turn < 4; turn++) {
        rotated = thumbbuddy::detail::rotate(rotated, Rotation::clockwise90);
    }

    expectLayout(rotated, 3, 2);
    EXPECT_EQ(rotated.pixels, source.pixels);
}
