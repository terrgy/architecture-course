#pragma once

#include "sqlite_connection.hpp"
#include "../id_counter.hpp"

#include <charconv>

namespace pos::infrastructure::repo::sqlite {
    // Decimal TEXT preserves every uint64_t value. Padding preserves numeric
    // ordering under SQLite's binary text collation.
    inline std::string encodeId(std::uint64_t id) {
        auto digits = std::to_string(id);
        digits.insert(0, 20 - digits.size(), '0');
        return digits;
    }

    inline std::uint64_t decodeId(std::string_view digits) {
        std::uint64_t id;
        const auto end = digits.data() + digits.size();
        const auto result = std::from_chars(digits.data(), end, id);
        if (digits.size() != 20 || result.ec != std::errc{} || result.ptr != end) {
            throw std::runtime_error("Invalid ID in SQLite store");
        }
        return id;
    }

    inline void advanceCounter(Connection& connection, std::string_view counter, std::uint64_t id) {
        auto update = connection.prepare("UPDATE id_counters SET last_id = max(last_id, ?2) WHERE kind = ?1");
        update.bindText(1, counter);
        update.bindText(2, encodeId(id));
        update.execute();
        if (connection.changes() != 1) {
            throw std::runtime_error("Missing ID counter in SQLite store");
        }
    }

    inline std::uint64_t reserveId(Connection& connection, std::string_view counter) {
        auto query = connection.prepare("SELECT last_id FROM id_counters WHERE kind = ?1");
        query.bindText(1, counter);
        if (!query.next()) {
            throw std::runtime_error("Missing ID counter in SQLite store");
        }
        const auto id = nextIdAfter(decodeId(query.text(0)));
        advanceCounter(connection, counter, id);
        return id;
    }
}
