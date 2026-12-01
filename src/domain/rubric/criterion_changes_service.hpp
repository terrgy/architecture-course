#pragma once
#include "../scores.hpp"
#include "../ids.hpp"
#include "rubric.hpp"
#include "../student_assessment/student_assessment_repository.hpp"

namespace pos::domain {
    class CriterionChangesService {
    public:
        explicit CriterionChangesService(const StudentAssessmentRepository& assessments)
        : m_assessments(assessments) {}

        void changeMaximum(Rubric& rubric, CriterionId id, MaxCriterionScore maximum) const;

        void remove(Rubric& rubric, CriterionId id, StrategyValue<FractionStrategy> resultingStrategy) const;
    private:
        const StudentAssessmentRepository& m_assessments;
    };
}
