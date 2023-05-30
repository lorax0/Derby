#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "derby/geometry.hpp"
#include "derby/rng.hpp"
#include "derby/terrain.hpp"

namespace derby {

enum class Club : std::uint8_t { Legia, Polonia };

std::string_view name(Club club);
std::optional<Club> parseClub(std::string_view text);

struct Fan {
    Vec2 position;
    Club club = Club::Legia;

    friend bool operator==(const Fan&, const Fan&) = default;
};

inline constexpr std::size_t kMaxFans = 1'000'000;

struct Params {
    double size = 100.0;
    double radius = 5.0;
    double step = 5.0;
    double tolerance = 0.5;
    Metric metric = Metric::Circle;
    bool wraps = true;
    Terrain terrain;

    [[nodiscard]] std::optional<std::string> validate() const;
};

struct Neighbourhood {
    std::uint32_t allies = 0;
    std::uint32_t rivals = 0;

    [[nodiscard]] std::uint32_t total() const { return allies + rivals; }
    friend bool operator==(const Neighbourhood&, const Neighbourhood&) = default;
};

bool isUnhappy(Neighbourhood neighbourhood, double tolerance);

struct Stats {
    std::size_t fans = 0;
    std::size_t unhappy = 0;
    std::size_t alone = 0;
    double segregation = 0.0;
    double meanScore = 0.0;
};

class City {
public:
    City(Params params, std::vector<Fan> fans, std::uint64_t seed);

    static City random(const Params& params, std::size_t count, double legiaShare,
                       std::uint64_t seed);

    [[nodiscard]] const Params& params() const { return params_; }
    [[nodiscard]] std::span<const Fan> fans() const { return fans_; }
    [[nodiscard]] int year() const { return year_; }

    [[nodiscard]] std::vector<Neighbourhood> survey() const;
    [[nodiscard]] Stats stats() const;
    static Stats stats(std::span<const Neighbourhood> survey, double tolerance);

    std::size_t step();
    std::size_t step(std::span<const Neighbourhood> survey);

private:
    bool move(Fan& fan);
    [[nodiscard]] bool livable(Vec2 point) const;

    Params params_;
    std::vector<Fan> fans_;
    Rng rng_;
    int year_ = 0;
};

}  // namespace derby
