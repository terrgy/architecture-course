#pragma once

#include <cstdint>
#include <vector>
#include <string>
#include <optional>

#include "../transaction.hpp"

namespace pos::application::student_assessment {
    struct ListStudentEvaluationsInRubricRequest {
        std::uint64_t student_id;
        std::uint64_t rubric_id;
    };

    struct EvaluationSummary {
        std::uint64_t criterion_id;
        std::string criterion_name;
        double max_criterion_score;
        std::optional<double> score;
    };

    struct ListStudentEvaluationsInRubricResult {
        std::vector<EvaluationSummary> evaluations;
    };

    class ListStudentEvaluationsInRubric {
    public:
        explicit ListStudentEvaluationsInRubric(TransactionFactory& transactions) : m_transactions(transactions) {}
        [[nodiscard]] ListStudentEvaluationsInRubricResult execute(ListStudentEvaluationsInRubricRequest request);

    private:
        TransactionFactory& m_transactions;
    };
}
