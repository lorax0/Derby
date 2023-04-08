#pragma once

#include <array>
#include <cstdint>

namespace derby {

class Rng {
public:
    explicit Rng(std::uint64_t seed);

    std::uint64_t next();

    double uniform();

private:
    std::array<std::uint64_t, 4> state_{};
};

}  // namespace derby
