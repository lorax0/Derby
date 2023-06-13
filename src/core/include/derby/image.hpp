#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <ostream>
#include <span>
#include <vector>

#include "derby/city.hpp"
#include "derby/lattice.hpp"

namespace derby {

struct Rgb {
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;

    friend bool operator==(Rgb, Rgb) = default;
};

enum PaletteIndex : std::uint8_t { kBackground = 0, kLegia = 1, kPolonia = 2, kRiver = 3 };

using Palette = std::array<Rgb, 4>;

inline constexpr Palette kDefaultPalette{{
    {0xf4, 0xf0, 0xe6},
    {0x1f, 0x9d, 0x4b},
    {0x1d, 0x1b, 0x19},
    {0x9c, 0xc3, 0xd9},
}};

class Image {
public:
    Image(int width, int height);

    [[nodiscard]] int width() const { return width_; }
    [[nodiscard]] int height() const { return height_; }
    [[nodiscard]] std::uint8_t at(int x, int y) const { return pixels_[index(x, y)]; }
    void set(int x, int y, std::uint8_t value) { pixels_[index(x, y)] = value; }
    [[nodiscard]] std::span<const std::uint8_t> pixels() const { return pixels_; }

private:
    [[nodiscard]] std::size_t index(int x, int y) const {
        return (static_cast<std::size_t>(y) * static_cast<std::size_t>(width_)) +
               static_cast<std::size_t>(x);
    }

    int width_;
    int height_;
    std::vector<std::uint8_t> pixels_;
};

struct RenderOptions {
    int pixels = 512;
    int dotRadius = 3;
};

inline constexpr int kMaxPixels = 4096;
inline constexpr int kMaxDotRadius = 64;

Image render(std::span<const Fan> fans, const Params& params, const RenderOptions& options);
Image render(std::span<const Fan> fans, double mapSize, const RenderOptions& options);
Image render(const Lattice& lattice, const RenderOptions& options);

void writePpm(std::ostream& out, const Image& image, const Palette& palette = kDefaultPalette);

class GifWriter {
public:
    GifWriter(std::ostream& out, int width, int height, int delay,
              const Palette& palette = kDefaultPalette);
    GifWriter(const GifWriter&) = delete;
    GifWriter& operator=(const GifWriter&) = delete;
    ~GifWriter();

    void add(const Image& frame);
    void finish();

private:
    std::ostream& out_;
    int width_;
    int height_;
    int delay_;
    bool finished_ = false;
};

std::vector<std::uint8_t> gifLzw(std::span<const std::uint8_t> indices);

}  // namespace derby
