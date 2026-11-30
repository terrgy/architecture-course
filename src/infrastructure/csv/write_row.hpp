#pragma once

#include <initializer_list>
#include <ostream>
#include <string_view>

namespace pos::infrastructure::csv {
    inline void writeRow(std::ostream& output, std::initializer_list<std::string_view> row) {
        bool first = true;
        for (const auto field : row) {
            if (!first) {
                output.put(',');
            }
            first = false;
            if (field.find_first_of(",\"\r\n") == std::string_view::npos) {
                output << field;
                continue;
            }
            output.put('"');
            for (const auto character : field) {
                if (character == '"') {
                    output.put('"');
                }
                output.put(character);
            }
            output.put('"');
        }
        output << "\r\n";
    }
}
