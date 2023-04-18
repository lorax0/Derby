#include "derby/image.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace derby {
namespace {

std::vector<std::uint8_t> lzwDecode(const std::vector<std::uint8_t>& data, int minCodeSize) {
    const int clear = 1 << minCodeSize;
    const int end = clear + 1;
    std::vector<std::vector<std::uint8_t>> table;
    auto reset = [&] {
        table.clear();
        for (int i = 0; i < clear + 2; ++i) {
            table.push_back({static_cast<std::uint8_t>(i)});
        }
    };
    reset();
    int codeSize = minCodeSize + 1;
    std::size_t bitPos = 0;
    auto read = [&]() -> int {
        int code = 0;
        for (int i = 0; i < codeSize; ++i, ++bitPos) {
            if (bitPos / 8 >= data.size()) {
                throw std::runtime_error("ran out of data");
            }
            code |= ((data[bitPos / 8] >> (bitPos % 8)) & 1) << i;
        }
        return code;
    };
    std::vector<std::uint8_t> out;
    int previous = -1;
    while (true) {
        const int code = read();
        if (code == clear) {
            reset();
            codeSize = minCodeSize + 1;
            previous = -1;
            continue;
        }
        if (code == end) {
            return out;
        }
        std::vector<std::uint8_t> entry;
        if (code < static_cast<int>(table.size())) {
            entry = table[static_cast<std::size_t>(code)];
        } else if (code == static_cast<int>(table.size()) && previous >= 0) {
            entry = table[static_cast<std::size_t>(previous)];
            entry.push_back(entry[0]);
        } else {
            throw std::runtime_error("bad code");
        }
        out.insert(out.end(), entry.begin(), entry.end());
        if (previous >= 0 && table.size() < 4096) {
            auto added = table[static_cast<std::size_t>(previous)];
            added.push_back(entry[0]);
            table.push_back(added);
            if (table.size() == (1U << codeSize) && codeSize < 12) {
                ++codeSize;
            }
        }
        previous = code;
    }
}

TEST(Render, DrawsDotsInClubColours) {
    const std::vector<Fan> fans{{{25.0, 25.0}, Club::Legia}, {{75.0, 75.0}, Club::Polonia}};
    const Image image = render(fans, 100.0, {.pixels = 100, .dotRadius = 2});
    EXPECT_EQ(image.at(25, 25), kLegia);
    EXPECT_EQ(image.at(27, 25), kLegia);
    EXPECT_EQ(image.at(28, 25), kBackground);
    EXPECT_EQ(image.at(75, 75), kPolonia);
    EXPECT_EQ(image.at(50, 50), kBackground);
}

TEST(Render, ScalesTheMapToThePicture) {
    const std::vector<Fan> fans{{{5.0, 2.5}, Club::Legia}};
    const Image image = render(fans, 10.0, {.pixels = 200, .dotRadius = 0});
    EXPECT_EQ(image.at(100, 50), kLegia);
    EXPECT_EQ(image.at(50, 100), kBackground);
}

TEST(Render, DotsWrapAroundTheEdge) {
    const std::vector<Fan> fans{{{0.0, 0.0}, Club::Polonia}};
    const Image image = render(fans, 100.0, {.pixels = 100, .dotRadius = 2});
    EXPECT_EQ(image.at(99, 0), kPolonia);
    EXPECT_EQ(image.at(0, 98), kPolonia);
    EXPECT_EQ(image.at(97, 0), kBackground);
}

TEST(Render, RejectsSillySizes) {
    EXPECT_THROW(render({}, 100.0, {.pixels = 0}), std::invalid_argument);
    EXPECT_THROW(render({}, 100.0, {.pixels = kMaxPixels + 1}), std::invalid_argument);
    EXPECT_THROW(render({}, 100.0, {.pixels = 10, .dotRadius = -1}), std::invalid_argument);
}

TEST(Ppm, WritesHeaderAndColours) {
    Image image(2, 1);
    image.set(1, 0, kLegia);
    std::ostringstream out;
    writePpm(out, image);
    const std::string bytes = out.str();
    const std::string header = "P6\n2 1\n255\n";
    ASSERT_EQ(bytes.size(), header.size() + 6);
    EXPECT_EQ(bytes.substr(0, header.size()), header);
    const Rgb legia = kDefaultPalette[kLegia];
    EXPECT_EQ(static_cast<std::uint8_t>(bytes[header.size() + 3]), legia.r);
    EXPECT_EQ(static_cast<std::uint8_t>(bytes[header.size() + 4]), legia.g);
    EXPECT_EQ(static_cast<std::uint8_t>(bytes[header.size() + 5]), legia.b);
}

class LzwRoundTrip : public ::testing::TestWithParam<std::size_t> {};

TEST_P(LzwRoundTrip, DecodesToTheSamePixels) {
    std::vector<std::uint8_t> pixels(GetParam());
    std::uint32_t state = 12345;
    for (std::size_t i = 0; i < pixels.size(); ++i) {
        state = state * 1103515245U + 12345U;
        pixels[i] = (i / 37) % 3 == 0 ? static_cast<std::uint8_t>((state >> 16U) % 3U)
                                      : static_cast<std::uint8_t>((i / 500) % 3);
    }
    EXPECT_EQ(lzwDecode(gifLzw(pixels), 2), pixels);
}

INSTANTIATE_TEST_SUITE_P(Sizes, LzwRoundTrip,
                         ::testing::Values(0, 1, 2, 5, 100, 4096, 70'000, 512 * 512));

TEST(Gif, WritesAValidFileStructure) {
    std::ostringstream out;
    {
        GifWriter gif(out, 4, 3, 10);
        Image frame(4, 3);
        frame.set(1, 1, kPolonia);
        gif.add(frame);
        gif.add(frame);
        EXPECT_THROW(gif.add(Image(3, 3)), std::invalid_argument);
    }
    const std::string bytes = out.str();
    EXPECT_EQ(bytes.substr(0, 6), "GIF89a");
    EXPECT_EQ(static_cast<unsigned char>(bytes[6]), 4);
    EXPECT_EQ(static_cast<unsigned char>(bytes[8]), 3);
    EXPECT_EQ(bytes.back(), '\x3b');
    EXPECT_NE(bytes.find("NETSCAPE2.0"), std::string::npos);
}

}  // namespace
}  // namespace derby
