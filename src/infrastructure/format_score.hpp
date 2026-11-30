#pragma once

#include <charconv>
#include <stdexcept>
#include <string>

namespace pos::infrastructure {
    inline std::string formatScore(double value) {
        char buffer[64];
        const auto result = std::to_chars(buffer, buffer + sizeof(buffer), value);
        if (result.ec != std::errc{}) {
            throw std::runtime_error("Cannot format score");
        }
        return {buffer, result.ptr};
    }
}
