#include <stdexcept>

#include "student_assessment.hpp"

#include <ranges>

namespace pos::domain {
    StudentAssessment::StudentAssessment(const Rubric &rubric, const AssessmentState &state)
        : m_id(state.id), m_evaluations(state.evaluations) {
        m_id = state.id;
        validateRubric(rubric);
        for (const auto &[criterion_id, score]: state.evaluations) {
            auto& criterion = validateCriterion(rubric, criterion_id);
            validateScore(criterion, score);
        }
    }

    AssessmentState StudentAssessment::getState() const {
        return AssessmentState{
            .id = m_id,
            .evaluations = m_evaluations
        };
    }

    void StudentAssessment::recordEvaluation(const Rubric &rubric, const CriterionId criterion_id,
                                             EvaluationScore score) {
        validateRubric(rubric);

        auto& criterion = validateCriterion(rubric, criterion_id);
        validateScore(criterion, score);

        if (hasEvaluation(criterion_id)) {
            throw std::invalid_argument("Evaluation for this criterion already exists");
        }
        m_evaluations.emplace(criterion_id, score);
    }

    void StudentAssessment::correctEvaluation(const Rubric &rubric, const CriterionId criterion_id,
                                              EvaluationScore score) {
        validateRubric(rubric);

        auto& criterion = validateCriterion(rubric, criterion_id);
        validateScore(criterion, score);

        if (!hasEvaluation(criterion_id)) {
            throw std::invalid_argument("No existing evaluation for this criterion to correct");
        }
        m_evaluations.find(criterion_id)->second = score;
    }

    void StudentAssessment::cancelEvaluation(const Rubric &rubric, CriterionId criterion_id) {
        validateRubric(rubric);
        validateCriterion(rubric, criterion_id);

        if (!hasEvaluation(criterion_id)) {
            throw std::invalid_argument("No existing evaluation for this criterion to cancel");
        }
        m_evaluations.erase(criterion_id);
    }

    bool StudentAssessment::hasEvaluation(const Rubric &rubric, const CriterionId criterion_id) const {
        validateRubric(rubric);
        validateCriterion(rubric, criterion_id);
        return hasEvaluation(criterion_id);
    }

    std::optional<EvaluationScore> StudentAssessment::getEvaluation(const Rubric &rubric, const CriterionId criterion_id) const {
        if (!hasEvaluation(rubric, criterion_id)) {
            return std::nullopt;
        }
        return m_evaluations.at(criterion_id);
    }

    void StudentAssessment::validateRubric(const Rubric &rubric) const {
        if (rubric.getId() != m_id.rubric_id) {
            throw std::invalid_argument("Rubric ID does not match the StudentAssessment's rubric ID");
        }
    }

    const Criterion &StudentAssessment::validateCriterion(const Rubric &rubric, const CriterionId criterion_id) {
        auto criterion = rubric.findCriterion(criterion_id);
        if (!criterion) {
            throw std::invalid_argument("Criterion does not exist in the provided Rubric");
        }
        return *criterion;
    }

    void StudentAssessment::validateScore(const Criterion &criterion, EvaluationScore score) {
        if (score.getValue() > criterion.getMaxScore().getValue()) {
            throw std::invalid_argument("Score exceeds the maximum score for the given criterion");
        }
    }

    bool StudentAssessment::hasEvaluation(CriterionId criterion_id) const {
        return m_evaluations.contains(criterion_id);
    }
}
