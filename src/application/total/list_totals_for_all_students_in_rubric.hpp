#pragma once

#include <cstdint>
#include <vector>

#include "../transaction.hpp"
#include "get_total_for_student_in_rubric.hpp"

namespace pos::application::total {
    struct ListTotalsForAllStudentsInRubricRequest {
        std::uint64_t rubric_id;
    };

    struct ListTotalsForAllStudentsInRubricResult {
        std::vector<TotalSummary> totals;
    };

    class ListTotalsForAllStudentsInRubric {
    public:
        explicit ListTotalsForAllStudentsInRubric(TransactionFactory& transactions) : m_transactions(transactions) {}
        [[nodiscard]] ListTotalsForAllStudentsInRubricResult execute(ListTotalsForAllStudentsInRubricRequest request);

    private:
        TransactionFactory& m_transactions;
    };
}
