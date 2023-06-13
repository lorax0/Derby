#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "derby/city.hpp"
#include "derby/rng.hpp"

namespace derby {

enum class Cell : std::uint8_t { Empty, Legia, Polonia };

struct LatticeParams {
    int width = 60;
    double vacancy = 0.1;
    double legiaShare = 0.5;
    int radius = 1;
    double tolerance = 0.5;

    [[nodiscard]] std::optional<std::string> validate() const;
};

class Lattice {
public:
    Lattice(const LatticeParams& params, std::uint64_t seed);
    Lattice(const LatticeParams& params, std::vector<Cell> cells, std::uint64_t seed);

    [[nodiscard]] const LatticeParams& params() const { return params_; }
    [[nodiscard]] int year() const { return year_; }
    [[nodiscard]] std::span<const Cell> cells() const { return cells_; }
    [[nodiscard]] Cell at(int x, int y) const;

    [[nodiscard]] std::vector<Neighbourhood> survey() const;
    [[nodiscard]] Stats stats() const;
    [[nodiscard]] Stats stats(std::span<const Neighbourhood> survey) const;

    std::size_t step();
    std::size_t step(std::span<const Neighbourhood> survey);

private:
    [[nodiscard]] Neighbourhood around(std::size_t cell, Cell club, std::size_t skip) const;
    [[nodiscard]] std::size_t randomBelow(std::size_t n);

    LatticeParams params_;
    std::vector<Cell> cells_;
    Rng rng_;
    int year_ = 0;
};

}  // namespace derby
