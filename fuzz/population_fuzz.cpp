#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string_view>

#include "derby/city.hpp"
#include "derby/population.hpp"

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    const std::string_view text(reinterpret_cast<const char*>(data), size);
    const auto fans = derby::parsePopulation(text, 100.0);
    if (!fans) {
        if (fans.error().line == 0 || fans.error().message.empty()) {
            std::abort();
        }
        return 0;
    }
    const auto again = derby::parsePopulation(derby::formatPopulation(*fans), 100.0);
    if (!again || *again != *fans) {
        std::abort();
    }
    derby::City city(derby::Params{}, *fans, 1);
    city.step();
    return 0;
}
