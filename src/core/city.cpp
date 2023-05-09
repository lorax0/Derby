#include "derby/city.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <format>
#include <stdexcept>
#include <utility>

namespace derby {

namespace {

bool equalsIgnoringCase(std::string_view a, std::string_view b) {
    return std::ranges::equal(a, b, [](char x, char y) {
        return std::tolower(static_cast<unsigned char>(x)) ==
               std::tolower(static_cast<unsigned char>(y));
    });
}

class Grid {
public:
    struct Entry {
        Vec2 position;
        std::uint32_t index;
        Club club;
    };

    Grid(std::span<const Fan> fans, double size, double radius) {
        const double byRadius = std::floor(size / radius);
        const double byCount = 2.0 * std::ceil(std::sqrt(static_cast<double>(fans.size()))) + 1.0;
        cells_ = static_cast<int>(std::clamp(std::min(byRadius, byCount), 1.0, 4096.0));
        cellSide_ = size / cells_;

        const auto cellCount = static_cast<std::size_t>(cells_) * static_cast<std::size_t>(cells_);
        start_.assign(cellCount + 1, 0);
        std::vector<std::size_t> cellOf(fans.size());
        for (std::size_t i = 0; i < fans.size(); ++i) {
            cellOf[i] = cell(column(fans[i].position.x), column(fans[i].position.y));
            ++start_[cellOf[i] + 1];
        }
        for (std::size_t c = 0; c < cellCount; ++c) {
            start_[c + 1] += start_[c];
        }
        entries_.resize(fans.size());
        std::vector<std::size_t> fill(start_.begin(), start_.end() - 1);
        for (std::size_t i = 0; i < fans.size(); ++i) {
            entries_[fill[cellOf[i]]++] = {fans[i].position, static_cast<std::uint32_t>(i),
                                           fans[i].club};
        }
    }

    [[nodiscard]] std::span<const Entry> entries() const { return entries_; }

    template <typename Visit>
    void forEachNear(Vec2 point, Visit&& visit) const {
        if (cells_ < 3) {
            for (const Entry& entry : entries_) {
                visit(entry);
            }
            return;
        }
        const int cx = column(point.x);
        const int cy = column(point.y);
        for (int dy = -1; dy <= 1; ++dy) {
            for (int dx = -1; dx <= 1; ++dx) {
                const std::size_t c =
                    cell((cx + dx + cells_) % cells_, (cy + dy + cells_) % cells_);
                for (std::size_t k = start_[c]; k < start_[c + 1]; ++k) {
                    visit(entries_[k]);
                }
            }
        }
    }

private:
    [[nodiscard]] int column(double coordinate) const {
        return std::min(static_cast<int>(coordinate / cellSide_), cells_ - 1);
    }

    [[nodiscard]] std::size_t cell(int x, int y) const {
        return (static_cast<std::size_t>(y) * static_cast<std::size_t>(cells_)) +
               static_cast<std::size_t>(x);
    }

    int cells_ = 1;
    double cellSide_ = 1.0;
    std::vector<std::size_t> start_;
    std::vector<Entry> entries_;
};

bool inside(Vec2 p, double size) {
    return p.x >= 0.0 && p.x < size && p.y >= 0.0 && p.y < size;
}

}  // namespace

std::string_view name(Club club) {
    switch (club) {
        case Club::Legia:
            return "Legia";
        case Club::Polonia:
            return "Polonia";
    }
    return "?";
}

std::optional<Club> parseClub(std::string_view text) {
    if (equalsIgnoringCase(text, "Legia")) {
        return Club::Legia;
    }
    if (equalsIgnoringCase(text, "Polonia")) {
        return Club::Polonia;
    }
    return std::nullopt;
}

std::optional<std::string> Params::validate() const {
    if (!std::isfinite(size) || size <= 0.0 || size > 1e9) {
        return std::format("map size must be in (0, 1e9], got {}", size);
    }
    if (!std::isfinite(radius) || radius <= 0.0) {
        return std::format("radius must be greater than 0, got {}", radius);
    }
    if (!std::isfinite(step) || step < 0.0) {
        return std::format("step must be 0 or more, got {}", step);
    }
    if (std::isnan(tolerance) || tolerance < 0.0 || tolerance > 1.0) {
        return std::format("tolerance must be between 0 and 1, got {}", tolerance);
    }
    return std::nullopt;
}

bool isUnhappy(Neighbourhood neighbourhood, double tolerance) {
    if (neighbourhood.total() == 0) {
        return false;
    }
    return static_cast<double>(neighbourhood.allies) <
           tolerance * static_cast<double>(neighbourhood.total());
}

City::City(Params params, std::vector<Fan> fans, std::uint64_t seed)
    : params_(params), fans_(std::move(fans)), rng_(seed) {
    if (auto error = params_.validate()) {
        throw std::invalid_argument(*error);
    }
    if (fans_.size() > kMaxFans) {
        throw std::invalid_argument(
            std::format("at most {} fans are supported, got {}", kMaxFans, fans_.size()));
    }
    for (std::size_t i = 0; i < fans_.size(); ++i) {
        const Vec2 p = fans_[i].position;
        if (!inside(p, params_.size)) {
            throw std::invalid_argument(std::format("fan {} at ({}, {}) is outside the {} x {} map",
                                                    i, p.x, p.y, params_.size, params_.size));
        }
    }
}

City City::random(const Params& params, std::size_t count, double legiaShare, std::uint64_t seed) {
    if (std::isnan(legiaShare) || legiaShare < 0.0 || legiaShare > 1.0) {
        throw std::invalid_argument(
            std::format("Legia share must be between 0 and 1, got {}", legiaShare));
    }
    if (count > kMaxFans) {
        throw std::invalid_argument(
            std::format("at most {} fans are supported, got {}", kMaxFans, count));
    }
    City city(params, {}, seed);
    city.fans_.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        const double x = city.rng_.uniform() * params.size;
        const double y = city.rng_.uniform() * params.size;
        const Club club = city.rng_.uniform() < legiaShare ? Club::Legia : Club::Polonia;
        city.fans_.push_back({wrap(Vec2{x, y}, params.size), club});
    }
    return city;
}

std::vector<Neighbourhood> City::survey() const {
    std::vector<Neighbourhood> result(fans_.size());
    const Grid grid(fans_, params_.size, params_.radius);
    for (const Grid::Entry& fan : grid.entries()) {
        Neighbourhood& hood = result[fan.index];
        grid.forEachNear(fan.position, [&](const Grid::Entry& other) {
            if (other.index == fan.index) {
                return;
            }
            if (!withinRadius(fan.position, other.position, params_.radius, params_.size,
                              params_.metric)) {
                return;
            }
            if (other.club == fan.club) {
                ++hood.allies;
            } else {
                ++hood.rivals;
            }
        });
    }
    return result;
}

Stats City::stats() const {
    return stats(survey(), params_.tolerance);
}

Stats City::stats(std::span<const Neighbourhood> survey, double tolerance) {
    Stats stats;
    stats.fans = survey.size();
    double shareSum = 0.0;
    double scoreSum = 0.0;
    for (const Neighbourhood& hood : survey) {
        scoreSum += static_cast<double>(hood.allies) - static_cast<double>(hood.rivals);
        if (hood.total() == 0) {
            ++stats.alone;
            continue;
        }
        shareSum += static_cast<double>(hood.allies) / static_cast<double>(hood.total());
        if (isUnhappy(hood, tolerance)) {
            ++stats.unhappy;
        }
    }
    const std::size_t withNeighbours = stats.fans - stats.alone;
    if (withNeighbours > 0) {
        stats.segregation = shareSum / static_cast<double>(withNeighbours);
    }
    if (stats.fans > 0) {
        stats.meanScore = scoreSum / static_cast<double>(stats.fans);
    }
    return stats;
}

std::size_t City::step() {
    return step(survey());
}

std::size_t City::step(std::span<const Neighbourhood> survey) {
    if (survey.size() != fans_.size()) {
        throw std::invalid_argument(
            std::format("survey has {} entries for {} fans", survey.size(), fans_.size()));
    }
    std::size_t moved = 0;
    for (std::size_t i = 0; i < fans_.size(); ++i) {
        if (isUnhappy(survey[i], params_.tolerance)) {
            move(fans_[i]);
            ++moved;
        }
    }
    ++year_;
    return moved;
}

void City::move(Fan& fan) {
    double dx = 0.0;
    double dy = 0.0;
    double lengthSquared = 0.0;
    do {
        dx = (2.0 * rng_.uniform()) - 1.0;
        dy = (2.0 * rng_.uniform()) - 1.0;
        lengthSquared = (dx * dx) + (dy * dy);
    } while (lengthSquared > 1.0 || lengthSquared < 1e-12);
    const double scale = params_.step / std::sqrt(lengthSquared);
    fan.position =
        wrap(Vec2{fan.position.x + (dx * scale), fan.position.y + (dy * scale)}, params_.size);
}

}  // namespace derby
