#include "derby/image.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <stdexcept>

namespace derby {

Image::Image(int width, int height)
    : width_(width),
      height_(height),
      pixels_(static_cast<std::size_t>(width) * static_cast<std::size_t>(height), kBackground) {
    if (width <= 0 || height <= 0) {
        throw std::invalid_argument(
            std::format("image size must be positive, got {}x{}", width, height));
    }
}

Image render(std::span<const Fan> fans, double mapSize, const RenderOptions& options) {
    Params params;
    params.size = mapSize;
    return render(fans, params, options);
}

Image render(std::span<const Fan> fans, const Params& params, const RenderOptions& options) {
    if (options.pixels < 1 || options.pixels > kMaxPixels) {
        throw std::invalid_argument(
            std::format("image size must be between 1 and {}, got {}", kMaxPixels, options.pixels));
    }
    if (options.dotRadius < 0 || options.dotRadius > kMaxDotRadius) {
        throw std::invalid_argument(std::format("dot radius must be between 0 and {}, got {}",
                                                kMaxDotRadius, options.dotRadius));
    }
    const int n = options.pixels;
    const int r = std::min(options.dotRadius, (n - 1) / 2);
    const double scale = static_cast<double>(n) / params.size;
    Image image(n, n);

    const auto disc = [&](int cx, int cy, int outer, int inner, std::uint8_t colour) {
        const int reach = (outer * outer) + outer;
        const int hole = inner > 0 ? (inner * inner) - inner : -1;
        for (int dy = -outer; dy <= outer; ++dy) {
            for (int dx = -outer; dx <= outer; ++dx) {
                const int d = (dx * dx) + (dy * dy);
                if (d > reach || d <= hole) {
                    continue;
                }
                int x = cx + dx;
                int y = cy + dy;
                if (params.wraps) {
                    x = (x + n) % n;
                    y = (y + n) % n;
                } else if (x < 0 || x >= n || y < 0 || y >= n) {
                    continue;
                }
                image.set(x, y, colour);
            }
        }
    };
    const auto pixel = [&](double coordinate) {
        return std::clamp(static_cast<int>(coordinate * scale), 0, n - 1);
    };

    if (const auto& river = params.terrain.river) {
        for (int y = 0; y < n; ++y) {
            const Vec2 centre{river->centreAt((y + 0.5) / scale), (y + 0.5) / scale};
            for (int x = 0; x < n; ++x) {
                if (std::abs(((x + 0.5) / scale) - centre.x) < river->halfWidth) {
                    image.set(x, y, kRiver);
                }
            }
        }
    }
    for (const Fan& fan : fans) {
        disc(pixel(fan.position.x), pixel(fan.position.y), r, 0,
             fan.club == Club::Legia ? kLegia : kPolonia);
    }
    const int ring = std::max(5, 3 * r);
    for (const Stadium& stadium : params.terrain.stadiums) {
        const int cx = pixel(stadium.position.x);
        const int cy = pixel(stadium.position.y);
        disc(cx, cy, ring + 2, 0, kBackground);
        disc(cx, cy, ring, ring - 2, stadium.club == Club::Legia ? kLegia : kPolonia);
        disc(cx, cy, std::max(1, ring / 3), 0, stadium.club == Club::Legia ? kLegia : kPolonia);
    }
    return image;
}

Image render(const Lattice& lattice, const RenderOptions& options) {
    if (options.pixels < 1 || options.pixels > kMaxPixels) {
        throw std::invalid_argument(
            std::format("image size must be between 1 and {}, got {}", kMaxPixels, options.pixels));
    }
    const int n = options.pixels;
    const int w = lattice.params().width;
    Image image(n, n);
    for (int y = 0; y < n; ++y) {
        for (int x = 0; x < n; ++x) {
            const Cell cell = lattice.at(x * w / n, y * w / n);
            if (cell != Cell::Empty) {
                image.set(x, y, cell == Cell::Legia ? kLegia : kPolonia);
            }
        }
    }
    return image;
}

void writePpm(std::ostream& out, const Image& image, const Palette& palette) {
    out << "P6\n" << image.width() << ' ' << image.height() << "\n255\n";
    std::vector<char> bytes;
    bytes.reserve(image.pixels().size() * 3);
    for (const std::uint8_t index : image.pixels()) {
        const Rgb colour = palette.at(index);
        bytes.push_back(static_cast<char>(colour.r));
        bytes.push_back(static_cast<char>(colour.g));
        bytes.push_back(static_cast<char>(colour.b));
    }
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

namespace {

constexpr int kMinCodeSize = 2;
constexpr int kClear = 4;
constexpr int kEnd = kClear + 1;
constexpr int kMaxCodes = 4096;

class BitWriter {
public:
    explicit BitWriter(std::vector<std::uint8_t>& out) : out_(out) {}

    void write(int code, int width) {
        buffer_ |= static_cast<std::uint32_t>(code) << static_cast<unsigned>(bits_);
        bits_ += width;
        while (bits_ >= 8) {
            out_.push_back(static_cast<std::uint8_t>(buffer_ & 0xffU));
            buffer_ >>= 8U;
            bits_ -= 8;
        }
    }

    void flush() {
        if (bits_ > 0) {
            out_.push_back(static_cast<std::uint8_t>(buffer_ & 0xffU));
        }
        buffer_ = 0;
        bits_ = 0;
    }

private:
    std::vector<std::uint8_t>& out_;
    std::uint32_t buffer_ = 0;
    int bits_ = 0;
};

void writeWord(std::ostream& out, int value) {
    const auto word = static_cast<unsigned>(value);
    out.put(static_cast<char>(word & 0xffU));
    out.put(static_cast<char>((word >> 8U) & 0xffU));
}

}  // namespace

std::vector<std::uint8_t> gifLzw(std::span<const std::uint8_t> indices) {
    std::vector<std::uint8_t> out;
    BitWriter bits(out);
    std::vector<std::uint16_t> next(static_cast<std::size_t>(kMaxCodes) * 4, 0);
    int codeSize = kMinCodeSize + 1;
    int nextCode = kEnd + 1;

    bits.write(kClear, codeSize);
    if (indices.empty()) {
        bits.write(kEnd, codeSize);
        bits.flush();
        return out;
    }

    int prefix = static_cast<int>(indices[0] & 3U);
    for (std::size_t i = 1; i < indices.size(); ++i) {
        const int pixel = static_cast<int>(indices[i] & 3U);
        const auto key = (static_cast<std::size_t>(prefix) * 4) + static_cast<std::size_t>(pixel);
        if (next[key] != 0) {
            prefix = next[key];
            continue;
        }
        bits.write(prefix, codeSize);
        if (nextCode < kMaxCodes) {
            if (static_cast<unsigned>(nextCode) == (1U << static_cast<unsigned>(codeSize))) {
                ++codeSize;
            }
            next[key] = static_cast<std::uint16_t>(nextCode++);
        } else {
            bits.write(kClear, codeSize);
            std::ranges::fill(next, std::uint16_t{0});
            codeSize = kMinCodeSize + 1;
            nextCode = kEnd + 1;
        }
        prefix = pixel;
    }
    bits.write(prefix, codeSize);
    bits.write(kEnd, codeSize);
    bits.flush();
    return out;
}

GifWriter::GifWriter(std::ostream& out, int width, int height, int delay, const Palette& palette)
    : out_(out), width_(width), height_(height), delay_(std::clamp(delay, 0, 65535)) {
    if (width <= 0 || height <= 0 || width > 65535 || height > 65535) {
        throw std::invalid_argument(std::format("GIF size {}x{} is not allowed", width, height));
    }
    out_.write("GIF89a", 6);
    writeWord(out_, width_);
    writeWord(out_, height_);
    out_.put(static_cast<char>(0x91));
    out_.put(0);
    out_.put(0);
    for (const Rgb& colour : palette) {
        out_.put(static_cast<char>(colour.r));
        out_.put(static_cast<char>(colour.g));
        out_.put(static_cast<char>(colour.b));
    }
    out_.write("\x21\xff\x0bNETSCAPE2.0\x03\x01\x00\x00\x00", 19);
}

GifWriter::~GifWriter() {
    if (!finished_) {
        finish();
    }
}

void GifWriter::add(const Image& frame) {
    if (frame.width() != width_ || frame.height() != height_) {
        throw std::invalid_argument(std::format("frame is {}x{}, the GIF is {}x{}", frame.width(),
                                                frame.height(), width_, height_));
    }
    out_.write("\x21\xf9\x04\x00", 4);
    writeWord(out_, delay_);
    out_.write("\x00\x00", 2);
    out_.put(0x2c);
    writeWord(out_, 0);
    writeWord(out_, 0);
    writeWord(out_, width_);
    writeWord(out_, height_);
    out_.put(0);
    out_.put(kMinCodeSize);
    const std::vector<std::uint8_t> data = gifLzw(frame.pixels());
    for (std::size_t offset = 0; offset < data.size(); offset += 255) {
        const std::size_t length = std::min<std::size_t>(255, data.size() - offset);
        out_.put(static_cast<char>(length));
        out_.write(reinterpret_cast<const char*>(data.data() + offset),
                   static_cast<std::streamsize>(length));
    }
    out_.put(0);
}

void GifWriter::finish() {
    out_.put(0x3b);
    out_.flush();
    finished_ = true;
}

}  // namespace derby
