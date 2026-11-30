#pragma once

#include <string>
#include <stdexcept>

namespace pos::domain {
    class Name {
    public:
        explicit Name(std::string name) : m_name(std::move(name)) {
            if (m_name.empty()) {
                throw std::invalid_argument("Name cannot be empty");
            }
        }

        Name(const Name&) = default;
        Name& operator=(const Name&) = default;

        [[nodiscard]] const std::string &getValue() const {
            return m_name;
        }

    private:
        std::string m_name;
    };
}
