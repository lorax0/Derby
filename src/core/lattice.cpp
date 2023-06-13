#include "derby/lattice.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <stdexcept>
#include <utility>

namespace derby {

std::optional<std::string> LatticeParams::validate() const {
    if (width < 3 || width > 2000) {
        return std::format("width must be between 3 and 2000, got {}", width);
    }
    if (std::isnan(vacancy) || vacancy < 0.0 || vacancy >= 1.0) {
        return std::format("vacancy must be at least 0 and below 1, got {}", vacancy);
    }
    if (std::isnan(legiaShare) || legiaShare < 0.0 || legiaShare > 1.0) {
        return std::format("Legia share must be between 0 and 1, got {}", legiaShare);
    }
    if (radius < 1 || (2 * radius) + 1 > width) {
        return std::format("radius must be between 1 and {}, got {}", (width - 1) / 2, radius);
    }
    if (std::isnan(tolerance) || tolerance < 0.0 || tolerance > 1.0) {
        return std::format("tolerance must be between 0 and 1, got {}", tolerance);
    }
    return std::nullopt;
}

Lattice::Lattice(const LatticeParams& params, std::uint64_t seed) : params_(params), rng_(seed) {
    if (auto error = params_.validate()) {
        throw std::invalid_argument(*error);
    }
    const auto count =
        static_cast<std::size_t>(params_.width) * static_cast<std::size_t>(params_.width);
    const auto occupied = static_cast<std::size_t>(
        std::llround((1.0 - params_.vacancy) * static_cast<double>(count)));
    const auto legia =
        static_cast<std::size_t>(std::llround(params_.legiaShare * static_cast<double>(occupied)));
    cells_.assign(count, Cell::Empty);
    std::fill_n(cells_.begin(), occupied, Cell::Polonia);
    std::fill_n(cells_.begin(), legia, Cell::Legia);
    for (std::size_t i = count; i > 1; --i) {
        std::swap(cells_[i - 1], cells_[randomBelow(i)]);
    }
}

Lattice::Lattice(const LatticeParams& params, std::vector<Cell> cells, std::uint64_t seed)
    : params_(params), cells_(std::move(cells)), rng_(seed) {
    if (auto error = params_.validate()) {
        throw std::invalid_argument(*error);
    }
    const auto count =
        static_cast<std::size_t>(params_.width) * static_cast<std::size_t>(params_.width);
    if (cells_.size() != count) {
        throw std::invalid_argument(std::format("a {0} x {0} lattice needs {1} cells, got {2}",
                                                params_.width, count, cells_.size()));
    }
}

Cell Lattice::at(int x, int y) const {
    return cells_.at((static_cast<std::size_t>(y) * static_cast<std::size_t>(params_.width)) +
                     static_cast<std::size_t>(x));
}

std::size_t Lattice::randomBelow(std::size_t n) {
    return std::min(n - 1, static_cast<std::size_t>(rng_.uniform() * static_cast<double>(n)));
}

Neighbourhood Lattice::around(std::size_t cell, Cell club, std::size_t skip) const {
    const int w = params_.width;
    const int cx = static_cast<int>(cell % static_cast<std::size_t>(w));
    const int cy = static_cast<int>(cell / static_cast<std::size_t>(w));
    Neighbourhood hood;
    for (int dy = -params_.radius; dy <= params_.radius; ++dy) {
        for (int dx = -params_.radius; dx <= params_.radius; ++dx) {
            const auto other =
                (static_cast<std::size_t>((cy + dy + w) % w) * static_cast<std::size_t>(w)) +
                static_cast<std::size_t>((cx + dx + w) % w);
            if (other == cell || other == skip || cells_[other] == Cell::Empty) {
                continue;
            }
            if (cells_[other] == club) {
                ++hood.allies;
            } else {
                ++hood.rivals;
            }
        }
    }
    return hood;
}

std::vector<Neighbourhood> Lattice::survey() const {
    std::vector<Neighbourhood> result(cells_.size());
    for (std::size_t i = 0; i < cells_.size(); ++i) {
        if (cells_[i] != Cell::Empty) {
            result[i] = around(i, cells_[i], i);
        }
    }
    return result;
}

Stats Lattice::stats() const {
    return stats(survey());
}

Stats Lattice::stats(std::span<const Neighbourhood> survey) const {
    std::vector<Neighbourhood> occupied;
    occupied.reserve(cells_.size());
    for (std::size_t i = 0; i < cells_.size(); ++i) {
        if (cells_[i] != Cell::Empty) {
            occupied.push_back(survey[i]);
        }
    }
    return City::stats(occupied, params_.tolerance);
}

std::size_t Lattice::step() {
    return step(survey());
}

std::size_t Lattice::step(std::span<const Neighbourhood> survey) {
    if (survey.size() != cells_.size()) {
        throw std::invalid_argument(
            std::format("survey has {} entries for {} cells", survey.size(), cells_.size()));
    }
    std::vector<std::size_t> unhappy;
    std::vector<std::size_t> empty;
    for (std::size_t i = 0; i < cells_.size(); ++i) {
        if (cells_[i] == Cell::Empty) {
            empty.push_back(i);
        } else if (isUnhappy(survey[i], params_.tolerance)) {
            unhappy.push_back(i);
        }
    }
    for (std::size_t i = unhappy.size(); i > 1; --i) {
        std::swap(unhappy[i - 1], unhappy[randomBelow(i)]);
    }

    constexpr int kTries = 64;
    std::size_t moved = 0;
    for (const std::size_t from : unhappy) {
        if (empty.empty()) {
            break;
        }
        const Cell club = cells_[from];
        for (int attempt = 0; attempt < kTries; ++attempt) {
            const std::size_t pick = randomBelow(empty.size());
            const std::size_t to = empty[pick];
            if (isUnhappy(around(to, club, from), params_.tolerance)) {
                continue;
            }
            cells_[to] = club;
            cells_[from] = Cell::Empty;
            empty[pick] = from;
            ++moved;
            break;
        }
    }
    ++year_;
    return moved;
}

}  // namespace derby
