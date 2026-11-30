#pragma once

#include <cstdint>

#include "../transaction.hpp"

namespace pos::application::student_assessment {
    struct UnenrollStudentFromRubricRequest {
        std::uint64_t student_id;
        std::uint64_t rubric_id;
    };

    class UnenrollStudentFromRubric {
    public:
        explicit UnenrollStudentFromRubric(TransactionFactory& transactions) : m_transactions(transactions) {}
        void execute(UnenrollStudentFromRubricRequest request);

    private:
        TransactionFactory& m_transactions;
    };
}