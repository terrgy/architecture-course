#pragma once

#include <map>
#include <optional>

#include "../ids.hpp"
#include "../rubric/rubric.hpp"

namespace pos::domain {
    struct AssessmentState {
        StudentAssessmentId id;
        std::map<CriterionId, EvaluationScore> evaluations;
    };

    class StudentAssessment {
    public:
        explicit StudentAssessment(StudentAssessmentId id) : m_id(id) {}
        explicit StudentAssessment(const Rubric& rubric, const AssessmentState& state);

        [[nodiscard]] StudentAssessmentId getId() const {
            return m_id;
        }

        [[nodiscard]] AssessmentState getState() const;

        void recordEvaluation(const Rubric& rubric, CriterionId criterion_id, EvaluationScore score);
        void correctEvaluation(const Rubric& rubric, CriterionId criterion_id, EvaluationScore score);
        void cancelEvaluation(const Rubric& rubric, CriterionId criterion_id);

        [[nodiscard]] bool hasEvaluation(const Rubric& rubric, CriterionId criterion_id) const;
        [[nodiscard]] std::optional<EvaluationScore> getEvaluation(const Rubric& rubric, CriterionId criterion_id) const;
    private:


        void validateRubric(const Rubric& rubric) const;
        static const Criterion& validateCriterion(const Rubric& rubric, CriterionId criterion_id);
        static void validateScore(const Criterion& criterion, EvaluationScore score);
        [[nodiscard]] bool hasEvaluation(CriterionId criterion_id) const;

        StudentAssessmentId m_id;
        std::map<CriterionId, EvaluationScore> m_evaluations;
    };
}