#pragma once

#include "rubric/rubric_repository.hpp"
#include "student_assessment/student_assessment_repository.hpp"

namespace pos::infrastructure::repo::sqlite {
    class Connection;

    class SqliteAssessmentRepository final : public domain::StudentAssessmentRepository {
    public:
        SqliteAssessmentRepository(Connection& connection, const domain::RubricRepository& rubrics);

        bool hasEvaluationsFor(domain::RubricId rubric_id, domain::CriterionId criterion_id) const override;
        bool hasEvaluationsFor(domain::StudentId id) const override;
        bool hasEvaluationsFor(domain::RubricId id) const override;
        bool hasEvaluationsFor(domain::StudentAssessmentId id) const override;
        std::optional<domain::EvaluationScore> highestScoreFor(
            domain::RubricId rubric_id, domain::CriterionId criterion_id) const override;
        bool exists(domain::StudentAssessmentId id) const override;
        std::optional<domain::StudentAssessment> findById(domain::StudentAssessmentId id) const override;
        std::vector<domain::StudentAssessment> findAllByRubricId(domain::RubricId id) const override;
        void removeEmptyForStudent(domain::StudentId id) override;
        void removeEmptyForRubric(domain::RubricId id) override;
        void add(const domain::StudentAssessment& assessment) override;
        void remove(const domain::StudentAssessmentId& id) override;
        void update(const domain::StudentAssessment& assessment) override;

    private:
        domain::Rubric loadRubric(domain::RubricId id) const;
        void insertEvaluations(const domain::AssessmentState& state);

        Connection& m_connection;
        const domain::RubricRepository& m_rubrics;
    };
}
