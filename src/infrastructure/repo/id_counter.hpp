#pragma once

#include <cstdint>
#include <limits>
#include <stdexcept>

namespace pos::infrastructure::repo {
    inline std::uint64_t nextIdAfter(std::uint64_t last_id) {
        if (last_id == std::numeric_limits<std::uint64_t>::max()) {
            throw std::overflow_error("ID counter is exhausted");
        }
        return last_id + 1;
    }
}
