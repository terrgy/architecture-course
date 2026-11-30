#include "sqlite_assessment_repository.hpp"

#include "sqlite_ids.hpp"

namespace pos::infrastructure::repo::sqlite {
    using namespace domain;

    namespace {
        void bindAssessmentId(Statement& statement, StudentAssessmentId id) {
            statement.bindText(1, encodeId(id.student_id.value));
            statement.bindText(2, encodeId(id.rubric_id.value));
        }
    }

    SqliteAssessmentRepository::SqliteAssessmentRepository(Connection& connection, const RubricRepository& rubrics)
        : m_connection(connection), m_rubrics(rubrics) {}

    bool SqliteAssessmentRepository::hasEvaluationsFor(RubricId rubric_id, CriterionId criterion_id) const {
        auto query = m_connection.prepare("SELECT 1 FROM evaluations WHERE rubric_id = ?1 AND criterion_id = ?2 LIMIT 1");
        query.bindText(1, encodeId(rubric_id.value));
        query.bindText(2, encodeId(criterion_id.value));
        return query.next();
    }

    bool SqliteAssessmentRepository::hasEvaluationsFor(StudentId id) const {
        auto query = m_connection.prepare("SELECT 1 FROM evaluations WHERE student_id = ?1 LIMIT 1");
        query.bindText(1, encodeId(id.value));
        return query.next();
    }

    bool SqliteAssessmentRepository::hasEvaluationsFor(RubricId id) const {
        auto query = m_connection.prepare("SELECT 1 FROM evaluations WHERE rubric_id = ?1 LIMIT 1");
        query.bindText(1, encodeId(id.value));
        return query.next();
    }

    bool SqliteAssessmentRepository::hasEvaluationsFor(StudentAssessmentId id) const {
        auto query = m_connection.prepare("SELECT 1 FROM evaluations WHERE student_id = ?1 AND rubric_id = ?2 LIMIT 1");
        bindAssessmentId(query, id);
        return query.next();
    }

    std::optional<EvaluationScore> SqliteAssessmentRepository::highestScoreFor(RubricId rubric_id, CriterionId criterion_id) const {
        auto query = m_connection.prepare("SELECT max(score) FROM evaluations WHERE rubric_id = ?1 AND criterion_id = ?2");
        query.bindText(1, encodeId(rubric_id.value));
        query.bindText(2, encodeId(criterion_id.value));
        if (!query.next() || query.isNull(0)) {
            return std::nullopt;
        }
        return EvaluationScore{query.real(0)};
    }

    bool SqliteAssessmentRepository::exists(StudentAssessmentId id) const {
        auto query = m_connection.prepare("SELECT 1 FROM enrollments WHERE student_id = ?1 AND rubric_id = ?2");
        bindAssessmentId(query, id);
        return query.next();
    }

    std::optional<StudentAssessment> SqliteAssessmentRepository::findById(StudentAssessmentId id) const {
        if (!exists(id)) {
            return std::nullopt;
        }
        auto query = m_connection.prepare(
            "SELECT criterion_id, score FROM evaluations WHERE student_id = ?1 AND rubric_id = ?2");
        bindAssessmentId(query, id);
        AssessmentState state{id, {}};
        while (query.next()) {
            state.evaluations.emplace(CriterionId{decodeId(query.text(0))}, EvaluationScore{query.real(1)});
        }
        return StudentAssessment{loadRubric(id.rubric_id), state};
    }

    std::vector<StudentAssessment> SqliteAssessmentRepository::findAllByRubricId(RubricId id) const {
        auto query = m_connection.prepare(R"sql(
            SELECT enrollment.student_id, evaluation.criterion_id, evaluation.score
            FROM enrollments AS enrollment
            LEFT JOIN evaluations AS evaluation USING (student_id, rubric_id)
            WHERE enrollment.rubric_id = ?1
            ORDER BY enrollment.student_id, evaluation.criterion_id
        )sql");
        query.bindText(1, encodeId(id.value));
        std::map<StudentId, AssessmentState> states;
        while (query.next()) {
            const StudentId student_id{decodeId(query.text(0))};
            const auto entry = states.try_emplace(student_id, StudentAssessmentId{student_id, id}).first;
            if (!query.isNull(1)) {
                entry->second.evaluations.emplace(CriterionId{decodeId(query.text(1))}, EvaluationScore{query.real(2)});
            }
        }

        std::vector<StudentAssessment> assessments;
        if (!states.empty()) {
            const auto rubric = loadRubric(id);
            for (const auto& entry : states) {
                assessments.emplace_back(rubric, entry.second);
            }
        }
        return assessments;
    }

    void SqliteAssessmentRepository::removeEmptyForStudent(StudentId id) {
        auto erase = m_connection.prepare(R"sql(
            DELETE FROM enrollments WHERE student_id = ?1 AND NOT EXISTS (
                SELECT 1 FROM evaluations
                WHERE student_id = enrollments.student_id AND rubric_id = enrollments.rubric_id
            )
        )sql");
        erase.bindText(1, encodeId(id.value));
        erase.execute();
    }

    void SqliteAssessmentRepository::removeEmptyForRubric(RubricId id) {
        auto erase = m_connection.prepare(R"sql(
            DELETE FROM enrollments WHERE rubric_id = ?1 AND NOT EXISTS (
                SELECT 1 FROM evaluations
                WHERE student_id = enrollments.student_id AND rubric_id = enrollments.rubric_id
            )
        )sql");
        erase.bindText(1, encodeId(id.value));
        erase.execute();
    }

    void SqliteAssessmentRepository::add(const StudentAssessment& assessment) {
        const auto state = assessment.getState();
        StudentAssessment validated{loadRubric(state.id.rubric_id), state};
        m_connection.writeAtomically([&] {
            auto insert = m_connection.prepare("INSERT INTO enrollments (student_id, rubric_id) VALUES (?1, ?2)");
            bindAssessmentId(insert, state.id);
            insert.execute();
            insertEvaluations(state);
        });
    }

    void SqliteAssessmentRepository::remove(const StudentAssessmentId& id) {
        auto erase = m_connection.prepare("DELETE FROM enrollments WHERE student_id = ?1 AND rubric_id = ?2");
        bindAssessmentId(erase, id);
        erase.execute();
    }

    void SqliteAssessmentRepository::update(const StudentAssessment& assessment) {
        const auto state = assessment.getState();
        if (!exists(state.id)) {
            throw std::out_of_range("Cannot update a missing enrollment");
        }
        StudentAssessment validated{loadRubric(state.id.rubric_id), state};
        m_connection.writeAtomically([&] {
            auto erase = m_connection.prepare("DELETE FROM evaluations WHERE student_id = ?1 AND rubric_id = ?2");
            bindAssessmentId(erase, state.id);
            erase.execute();
            insertEvaluations(state);
        });
    }

    Rubric SqliteAssessmentRepository::loadRubric(RubricId id) const {
        const auto rubric = m_rubrics.findById(id);
        if (!rubric) {
            throw std::runtime_error("Enrollment references a missing rubric");
        }
        return *rubric;
    }

    void SqliteAssessmentRepository::insertEvaluations(const AssessmentState& state) {
        if (state.evaluations.empty()) {
            return;
        }
        auto insert = m_connection.prepare(
            "INSERT INTO evaluations (student_id, rubric_id, criterion_id, score) VALUES (?1, ?2, ?3, ?4)");
        bindAssessmentId(insert, state.id);
        for (const auto& [id, score] : state.evaluations) {
            insert.bindText(3, encodeId(id.value));
            insert.bindReal(4, score.getValue());
            insert.execute();
            insert.reset();
        }
    }
}
