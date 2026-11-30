#pragma once

#include "../student_assessment/student_assessment_repository.hpp"
#include "rubric_repository.hpp"

namespace pos::domain {
    class RubricLifecycleService {
    public:
        RubricLifecycleService(RubricRepository &rubric_repo,
                                StudentAssessmentRepository &assessment_repo)
            : m_rubric_repo(rubric_repo), m_assessment_repo(assessment_repo) {
        }

        [[nodiscard]] RubricId registerRubric(const Name& name, MaxTotalScore max_score) const;
        void removeRubric(RubricId id) const;

    private:
        RubricRepository &m_rubric_repo;
        StudentAssessmentRepository &m_assessment_repo;
    };
}