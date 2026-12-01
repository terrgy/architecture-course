#pragma once
#include <memory>
#include <stdexcept>
#include <utility>

namespace pos::domain {
    // Owns a polymorphic strategy with independent copies and read-only access.
    template<class T>
    class StrategyValue {
    public:
        explicit StrategyValue(std::unique_ptr<T> value) : m_value(std::move(value)) {
            if (!m_value) throw std::invalid_argument("A strategy value cannot be null");
        }

        StrategyValue(const StrategyValue& other) : StrategyValue(other.get().clone()) {}
        StrategyValue& operator=(const StrategyValue& other) {
            if (this != &other) {
                StrategyValue copy(other);
                m_value.swap(copy.m_value);
            }
            return *this;
        }
        StrategyValue(StrategyValue&&) noexcept = default;
        StrategyValue& operator=(StrategyValue&&) noexcept = default;

        const T& get() const {
            if (!m_value) throw std::logic_error("Access to a moved-from strategy value");
            return *m_value;
        }

    private:
        std::unique_ptr<T> m_value;
    };
}
