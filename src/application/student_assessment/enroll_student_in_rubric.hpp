#pragma once

#include <cstdint>

#include "../transaction.hpp"

namespace pos::application::student_assessment {
    struct EnrollStudentInRubricRequest {
        std::uint64_t student_id;
        std::uint64_t rubric_id;
    };

    class EnrollStudentInRubric {
    public:
        explicit EnrollStudentInRubric(TransactionFactory& transactions) : m_transactions(transactions) {}
        void execute(EnrollStudentInRubricRequest request);

    private:
        TransactionFactory& m_transactions;
    };
}