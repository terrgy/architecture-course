#pragma once

#include <cstdint>
#include <string>

#include "../transaction.hpp"

namespace pos::application::total {
    struct GetTotalForStudentInRubricRequest {
        std::uint64_t student_id;
        std::uint64_t rubric_id;
    };

    struct TotalScores {
        double total_score;
        double max_total_score;
    };

    struct TotalSummary {
        std::uint64_t student_id;
        std::string student_name;
        std::uint64_t rubric_id;
        std::string rubric_name;

        std::optional<TotalScores> total_scores;
    };

    struct GetTotalForStudentInRubricResult {
        TotalSummary total;
    };

    class GetTotalForStudentInRubric {
    public:
        explicit GetTotalForStudentInRubric(TransactionFactory& transactions) : m_transactions(transactions) {}
        [[nodiscard]] GetTotalForStudentInRubricResult execute(GetTotalForStudentInRubricRequest request);

    private:
        TransactionFactory& m_transactions;
    };
}
