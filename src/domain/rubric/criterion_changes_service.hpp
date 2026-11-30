#pragma once
#include "criterion_weight.hpp"
#include "../scores.hpp"
#include "../ids.hpp"
#include "rubric.hpp"
#include "../student_assessment//student_assessment_repository.hpp"

namespace pos::domain {
    class CriterionChangesService {
    public:
        explicit CriterionChangesService(const StudentAssessmentRepository& assessments)
        : m_assessments(assessments) {}

        void changeSettings(Rubric &rubric, CriterionId id, MaxCriterionScore new_max_score,
                            CriterionWeight new_weight) const;

        void remove(Rubric &rubric, CriterionId id) const;
    private:
        const StudentAssessmentRepository& m_assessments;
    };
}
