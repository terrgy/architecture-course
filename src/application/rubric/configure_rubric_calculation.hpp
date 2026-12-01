#pragma once
#include "../transaction.hpp"
#include "calculation_settings.hpp"

namespace pos::application::rubric {
    struct ConfigureRubricCalculationRequest {
        std::uint64_t rubric_id;
        std::optional<FractionSettings> fraction;
        std::optional<ScaleSettings> scale;
    };
    class ConfigureRubricCalculation {
    public:
        explicit ConfigureRubricCalculation(TransactionFactory& transactions) : m_transactions(transactions) {}
        void execute(ConfigureRubricCalculationRequest request);
    private:
        TransactionFactory& m_transactions;
    };
}
