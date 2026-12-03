//
// Created by Robert Harrison on 10/12/26.
//

#include <thumbbuddy/FrameExtractor.h>
#include <thumbbuddy/Frame.h>
#include "ImageRotation.h"
#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <vector>
#include <optional>
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <span>
#include <string>

namespace {
    // FNV-1a (64-bit) hashing function to detect any changed bytes.
    std::uint64_t fnv1a(std::span<const std::uint8_t> bytes, std::uint64_t hash = 0xcbf29ce484222325) {
        for (std::uint8_t byte : bytes) {
            hash = (hash ^ byte) * 0x100000001b3;
        }
        return hash;
    }

    std::uint64_t hashFrames(const std::vector<thumbbuddy::Frame> &frames) {
        std::uint64_t hash = fnv1a({});
        for (const thumbbuddy::Frame &frame : frames) {
            hash = fnv1a(frame.image.pixels, hash);
        }
        return hash;
    }

    // Mean absolute difference per byte between two images of the same size.
    double meanAbsoluteDifference(const thumbbuddy::ImageBuffer &a, const thumbbuddy::ImageBuffer &b) {
        EXPECT_EQ(a.pixels.size(), b.pixels.size());
        const std::size_t size = std::min(a.pixels.size(), b.pixels.size());
        if (size == 0) {
            return 0.0;
        }
        double total = 0.0;
        for (std::size_t i = 0; i < size; i++) {
            total += std::abs(static_cast<int>(a.pixels[i]) - static_cast<int>(b.pixels[i]));
        }
        return total / static_cast<double>(size);
    }

    std::optional<std::vector<thumbbuddy::Frame>> extractFixtureFrames(const char *name, double interval, std::string &error) {
        const std::filesystem::path path = std::filesystem::path { THUMBBUDDY_FIXTURES_DIR } / name;

        std::optional<thumbbuddy::FrameExtractor> extractor = thumbbuddy::FrameExtractor::open(path, &error);
        if (!extractor) {
            return std::nullopt;
        }

        return extractor.value().extractFrames(interval, &error);
    }
}

TEST(FrameExtractor, NonExistentPathReturnsNoExtractor) {
    const std::filesystem::path path = std::filesystem::temp_directory_path() / "thumbbuddy-no-such-file.mp4";
    std::string error;
    const std::optional<thumbbuddy::FrameExtractor> extractor = thumbbuddy::FrameExtractor::open(path, &error);

    EXPECT_FALSE(extractor.has_value());
    EXPECT_FALSE(error.empty());
}

TEST(FrameExtractor, EmptyFileReturnsNoExtractor) {
    const std::filesystem::path path = std::filesystem::temp_directory_path() / "thumbbuddy-empty-file.mp4";
    { const std::ofstream file { path }; }

    std::string error;
    const std::optional<thumbbuddy::FrameExtractor> extractor = thumbbuddy::FrameExtractor::open(path, &error);
    std::filesystem::remove(path);

    EXPECT_FALSE(extractor.has_value());
    EXPECT_FALSE(error.empty());
}

TEST(FrameExtractor, Fixture8BitPixelHash) {
    std::string error;
    std::optional<std::vector<thumbbuddy::Frame>> frames = extractFixtureFrames("fixture-8bit.mp4", 0.5, error);
    ASSERT_TRUE(frames.has_value()) << error;
    ASSERT_EQ(frames.value().size(), 2u);

    const thumbbuddy::Frame &frameZero = (*frames)[0];
    EXPECT_DOUBLE_EQ(frameZero.timestamp, 0.0);
    EXPECT_EQ(frameZero.image.width, 320u);
    EXPECT_EQ(frameZero.image.height, 240u);

    EXPECT_EQ(hashFrames(*frames), 16241136530502737322ull) << "fixture-8bit.mp4 pixels changed: swscale output differs on this platform";
}

TEST(FrameExtractor, Fixture10BitPixelHash) {
    std::string error;
    std::optional<std::vector<thumbbuddy::Frame>> frames = extractFixtureFrames("fixture-10bit.mp4", 0.5, error);
    ASSERT_TRUE(frames.has_value()) << error;
    ASSERT_EQ(frames.value().size(), 2u);

    const thumbbuddy::Frame &frameZero = (*frames)[0];
    EXPECT_DOUBLE_EQ(frameZero.timestamp, 0.0);
    EXPECT_EQ(frameZero.image.width, 320u);
    EXPECT_EQ(frameZero.image.height, 240u);

    EXPECT_EQ(hashFrames(*frames), 8868152357443850592ull) << "fixture-10bit.mp4 pixels changed: swscale output differs on this platform";
}

TEST(FrameExtractor, Fixture8BitTimestamps) {
    std::string error;
    std::optional<std::vector<thumbbuddy::Frame>> frames = extractFixtureFrames("fixture-8bit.mp4", 0.5, error);
    ASSERT_TRUE(frames.has_value()) << error;
    ASSERT_EQ(frames.value().size(), 2u);

    EXPECT_DOUBLE_EQ((*frames)[0].timestamp, 0.0);
    EXPECT_DOUBLE_EQ((*frames)[1].timestamp, 0.48);
}

TEST(FrameExtractor, FixtureSAR) {
    std::string error;
    std::optional<std::vector<thumbbuddy::Frame>> frames = extractFixtureFrames("fixture-sar.mp4", 0.5, error);
    ASSERT_TRUE(frames.has_value()) << error;
    ASSERT_EQ(frames.value().size(), 2u);

    EXPECT_EQ((*frames)[0].image.width, 640u);
    EXPECT_EQ((*frames)[0].image.height, 240u);

    EXPECT_EQ(hashFrames(*frames), 16015479410296126177ull) << "fixture-sar.mp4 pixels changed: swscale output differs on this platform";
}

TEST(FrameExtractor, FixtureSARUnknown) {
    std::string error;
    std::optional<std::vector<thumbbuddy::Frame>> frames = extractFixtureFrames("fixture-sar-unknown.mp4", 0.5, error);
    ASSERT_TRUE(frames.has_value()) << error;
    ASSERT_EQ(frames.value().size(), 2u);

    EXPECT_EQ((*frames)[0].image.width, 360u);
    EXPECT_EQ((*frames)[0].image.height, 240u);

    EXPECT_EQ(hashFrames(*frames), 9300760838351494198ull) << "fixture-sar-unknown.mp4 pixels changed: swscale output differs on this platform";
}

TEST(FrameExtractor, FixtureSAROdd) {
    std::string error;
    std::optional<std::vector<thumbbuddy::Frame>> frames = extractFixtureFrames("fixture-sar-odd.mp4", 0.5, error);
    ASSERT_TRUE(frames.has_value()) << error;
    ASSERT_EQ(frames.value().size(), 2u);

    EXPECT_EQ((*frames)[0].image.width, 482u);
    EXPECT_EQ((*frames)[0].image.height, 240u);

    EXPECT_EQ(hashFrames(*frames), 171048779443449084ull) << "fixture-sar-odd.mp4 pixels changed: swscale output differs on this platform";
}

TEST(FrameExtractor, FixtureRotated) {
    // fixture-rotated.mp4 stores the same frames as fixture-8bit.mp4, with a display matrix that rotates them
    // 90 degrees counterclockwise (270 clockwise).
    std::string error;
    std::optional<std::vector<thumbbuddy::Frame>> frames = extractFixtureFrames("fixture-rotated.mp4", 0.5, error);
    ASSERT_TRUE(frames.has_value()) << error;
    ASSERT_EQ(frames.value().size(), 2u);

    EXPECT_EQ((*frames)[0].image.width, 240u);
    EXPECT_EQ((*frames)[0].image.height, 320u);

    // Each frame must be the matching 8-bit frame turned 270 clockwise. This checks the direction, which a hash
    // recorded from this code's own output cannot.
    std::optional<std::vector<thumbbuddy::Frame>> unrotated = extractFixtureFrames("fixture-8bit.mp4", 0.5, error);
    ASSERT_TRUE(unrotated.has_value()) << error;
    ASSERT_EQ(unrotated.value().size(), frames.value().size());
    for (std::size_t i = 0; i < frames->size(); i++) {
        const thumbbuddy::ImageBuffer expected =
            thumbbuddy::detail::rotate((*unrotated)[i].image, thumbbuddy::detail::Rotation::clockwise270);
        EXPECT_EQ((*frames)[i].image.pixels, expected.pixels) << "frame " << i;
    }

    EXPECT_EQ(hashFrames(*frames), 12200905051299851930ull) << "fixture-rotated.mp4 pixels changed: swscale output differs on this platform";
}

TEST(FrameExtractor, FixtureRotatedUpright) {
    // fixture-rotated-upright.mp4 stores sideways 240x320 frames, like a phone's portrait video, with a display
    // matrix that turns them upright.
    std::string error;
    std::optional<std::vector<thumbbuddy::Frame>> frames = extractFixtureFrames("fixture-rotated-upright.mp4", 0.5, error);
    ASSERT_TRUE(frames.has_value()) << error;
    ASSERT_EQ(frames.value().size(), 2u);

    EXPECT_EQ((*frames)[0].image.width, 320u);
    EXPECT_EQ((*frames)[0].image.height, 240u);

    // The frames were re-encoded after being turned, so they can't match fixture-8bit.mp4 exactly, but they
    // should be close. Upright, the mean difference is about 2 levels per byte. Upside down, it is about 170.
    std::optional<std::vector<thumbbuddy::Frame>> upright = extractFixtureFrames("fixture-8bit.mp4", 0.5, error);
    ASSERT_TRUE(upright.has_value()) << error;
    ASSERT_EQ(upright.value().size(), frames.value().size());
    for (std::size_t i = 0; i < frames->size(); i++) {
        EXPECT_LT(meanAbsoluteDifference((*frames)[i].image, (*upright)[i].image), 8.0) << "frame " << i;
    }

    EXPECT_EQ(hashFrames(*frames), 4389466216455409163ull) << "fixture-rotated-upright.mp4 pixels changed: swscale output differs on this platform";
}
