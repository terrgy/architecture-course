#include "csv_transaction_factory.hpp"

#include "csv_snapshot.hpp"
#include "../id_counter.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace pos::infrastructure::repo {
    namespace {
        using namespace domain;
        using csv::Snapshot;

        struct WorkingSnapshot {
            Snapshot data;
            bool dirty = false;
        };

        class CsvStudentRepository final : public StudentRepository {
        public:
            explicit CsvStudentRepository(WorkingSnapshot& working) : m_working(working) {}

            StudentId nextId() override {
                auto& last_id = m_working.data.last_student_id;
                last_id = nextIdAfter(last_id);
                m_working.dirty = true;
                return StudentId{last_id};
            }

            bool exists(StudentId id) const override {
                return m_working.data.students.contains(id);
            }

            std::optional<Student> findById(StudentId id) const override {
                const auto student = m_working.data.students.find(id);
                if (student == m_working.data.students.end()) {
                    return std::nullopt;
                }
                return student->second;
            }

            std::vector<Student> findAll() const override {
                std::vector<Student> students;
                for (const auto& entry : m_working.data.students) {
                    students.push_back(entry.second);
                }
                return students;
            }

            std::map<StudentId, Student> findAllByIds(const std::vector<StudentId>& ids) const override {
                std::map<StudentId, Student> students;
                for (const auto id : ids) {
                    if (const auto student = findById(id)) {
                        students.try_emplace(id, *student);
                    }
                }
                return students;
            }

            void add(const Student& student) override {
                const auto id = student.getId();
                if (!m_working.data.students.try_emplace(id, student).second) {
                    throw std::runtime_error("Student ID already exists");
                }
                auto& last_id = m_working.data.last_student_id;
                last_id = std::max(last_id, id.value);
                m_working.dirty = true;
            }

            void remove(StudentId id) override {
                const auto& assessments = m_working.data.assessments;
                const auto first = assessments.lower_bound({id, RubricId{0}});
                if (first != assessments.end() && first->first.student_id == id) {
                    throw std::runtime_error("Cannot remove a student referenced by an enrollment");
                }
                if (m_working.data.students.erase(id)) {
                    m_working.dirty = true;
                }
            }

            void update(const Student& student) override {
                m_working.data.students.at(student.getId()) = student;
                m_working.dirty = true;
            }

        private:
            WorkingSnapshot& m_working;
        };

        std::uint64_t lastCriterionId(const Rubric& rubric) {
            std::uint64_t last_id = 0;
            for (const auto& criterion : rubric.getCriteria()) {
                last_id = std::max(last_id, criterion.getId().value);
            }
            return last_id;
        }

        class CsvRubricRepository final : public RubricRepository {
        public:
            explicit CsvRubricRepository(WorkingSnapshot& working) : m_working(working) {}

            RubricId nextId() override {
                auto& last_id = m_working.data.last_rubric_id;
                last_id = nextIdAfter(last_id);
                m_working.dirty = true;
                return RubricId{last_id};
            }

            CriterionId nextCriterionId(RubricId id) override {
                auto& last_id = m_working.data.rubrics.at(id).last_criterion_id;
                last_id = nextIdAfter(last_id);
                m_working.dirty = true;
                return CriterionId{last_id};
            }

            bool exists(RubricId id) const override {
                return m_working.data.rubrics.contains(id);
            }

            std::optional<Rubric> findById(RubricId id) const override {
                const auto rubric = m_working.data.rubrics.find(id);
                if (rubric == m_working.data.rubrics.end()) {
                    return std::nullopt;
                }
                return rubric->second.rubric;
            }

            std::vector<Rubric> findAll() const override {
                std::vector<Rubric> rubrics;
                for (const auto& entry : m_working.data.rubrics) {
                    rubrics.push_back(entry.second.rubric);
                }
                return rubrics;
            }

            void add(const Rubric& rubric) override {
                const auto id = rubric.getId();
                if (!m_working.data.rubrics.try_emplace(id, rubric, lastCriterionId(rubric)).second) {
                    throw std::runtime_error("Rubric ID already exists");
                }
                auto& last_id = m_working.data.last_rubric_id;
                last_id = std::max(last_id, id.value);
                m_working.dirty = true;
            }

            void remove(RubricId id) override {
                if (std::ranges::any_of(m_working.data.assessments,
                    [id](const auto& entry) { return entry.first.rubric_id == id; })) {
                    throw std::runtime_error("Cannot remove a rubric referenced by an enrollment");
                }
                if (m_working.data.rubrics.erase(id)) {
                    m_working.dirty = true;
                }
            }

            void update(const Rubric& rubric) override {
                const auto id = rubric.getId();
                auto& stored = m_working.data.rubrics.at(id);
                for (const auto& [assessment_id, assessment] : m_working.data.assessments) {
                    if (assessment_id.rubric_id != id) {
                        continue;
                    }
                    for (const auto& evaluation : assessment.evaluations) {
                        if (!rubric.findCriterion(evaluation.first)) {
                            throw std::runtime_error("Cannot remove a criterion referenced by an evaluation");
                        }
                    }
                }
                const auto last_id = std::max(stored.last_criterion_id, lastCriterionId(rubric));
                stored = csv::StoredRubric{rubric, last_id};
                m_working.dirty = true;
            }

        private:
            WorkingSnapshot& m_working;
        };

        class CsvAssessmentRepository final : public StudentAssessmentRepository {
        public:
            explicit CsvAssessmentRepository(WorkingSnapshot& working) : m_working(working) {}

            bool hasEvaluationsFor(RubricId rubric_id, CriterionId criterion_id) const override {
                return std::ranges::any_of(m_working.data.assessments, [=](const auto& entry) {
                    return entry.first.rubric_id == rubric_id && entry.second.evaluations.contains(criterion_id);
                });
            }

            bool hasEvaluationsFor(StudentId id) const override {
                return std::ranges::any_of(m_working.data.assessments, [id](const auto& entry) {
                    return entry.first.student_id == id && !entry.second.evaluations.empty();
                });
            }

            bool hasEvaluationsFor(RubricId id) const override {
                return std::ranges::any_of(m_working.data.assessments, [id](const auto& entry) {
                    return entry.first.rubric_id == id && !entry.second.evaluations.empty();
                });
            }

            bool hasEvaluationsFor(StudentAssessmentId id) const override {
                const auto assessment = m_working.data.assessments.find(id);
                return assessment != m_working.data.assessments.end() && !assessment->second.evaluations.empty();
            }

            std::optional<EvaluationScore> highestScoreFor(RubricId rubric_id, CriterionId criterion_id) const override {
                std::optional<EvaluationScore> highest;
                for (const auto& [id, assessment] : m_working.data.assessments) {
                    if (id.rubric_id != rubric_id) {
                        continue;
                    }
                    const auto score = assessment.evaluations.find(criterion_id);
                    if (score != assessment.evaluations.end()
                        && (!highest || score->second.getValue() > highest->getValue())) {
                        highest = score->second;
                    }
                }
                return highest;
            }

            bool exists(StudentAssessmentId id) const override {
                return m_working.data.assessments.contains(id);
            }

            std::optional<StudentAssessment> findById(StudentAssessmentId id) const override {
                const auto assessment = m_working.data.assessments.find(id);
                if (assessment == m_working.data.assessments.end()) {
                    return std::nullopt;
                }
                return StudentAssessment{rubric(id.rubric_id), assessment->second};
            }

            std::vector<StudentAssessment> findAllByRubricId(RubricId id) const override {
                std::vector<StudentAssessment> assessments;
                for (const auto& [assessment_id, assessment] : m_working.data.assessments) {
                    if (assessment_id.rubric_id == id) {
                        assessments.emplace_back(rubric(id), assessment);
                    }
                }
                return assessments;
            }

            void removeEmptyForStudent(StudentId id) override {
                if (std::erase_if(m_working.data.assessments, [id](const auto& entry) {
                    return entry.first.student_id == id && entry.second.evaluations.empty();
                })) {
                    m_working.dirty = true;
                }
            }

            void removeEmptyForRubric(RubricId id) override {
                if (std::erase_if(m_working.data.assessments, [id](const auto& entry) {
                    return entry.first.rubric_id == id && entry.second.evaluations.empty();
                })) {
                    m_working.dirty = true;
                }
            }

            void add(const StudentAssessment& assessment) override {
                const auto id = assessment.getId();
                if (!m_working.data.students.contains(id.student_id)) {
                    throw std::runtime_error("Enrollment references a missing student");
                }
                auto state = assessment.getState();
                StudentAssessment validated{rubric(id.rubric_id), state};
                if (!m_working.data.assessments.try_emplace(id, std::move(state)).second) {
                    throw std::runtime_error("Enrollment already exists");
                }
                m_working.dirty = true;
            }

            void remove(const StudentAssessmentId& id) override {
                if (hasEvaluationsFor(id)) {
                    throw std::runtime_error("Cannot remove an enrollment referenced by evaluations");
                }
                if (m_working.data.assessments.erase(id)) {
                    m_working.dirty = true;
                }
            }

            void update(const StudentAssessment& assessment) override {
                auto state = assessment.getState();
                const auto id = state.id;
                StudentAssessment validated{rubric(id.rubric_id), state};
                m_working.data.assessments.at(id) = std::move(state);
                m_working.dirty = true;
            }

        private:
            const Rubric& rubric(RubricId id) const {
                return m_working.data.rubrics.at(id).rubric;
            }

            WorkingSnapshot& m_working;
        };

        class CsvTransaction final : public application::Transaction {
        public:
            explicit CsvTransaction(const std::filesystem::path& directory)
                : m_store(directory), m_working{m_store.read()},
                  m_students(m_working), m_rubrics(m_working), m_assessments(m_working) {}

            StudentRepository& students() override {
                requireActive();
                return m_students;
            }

            RubricRepository& rubrics() override {
                requireActive();
                return m_rubrics;
            }

            StudentAssessmentRepository& assessments() override {
                requireActive();
                return m_assessments;
            }

            void commit() override {
                requireActive();
                if (m_working.dirty) {
                    m_store.publish(m_working.data);
                }
                m_store.close();
                m_active = false;
            }

        private:
            void requireActive() const {
                if (!m_active) {
                    throw std::logic_error("CSV transaction has ended");
                }
            }

            csv::SnapshotStore m_store;
            WorkingSnapshot m_working;
            CsvStudentRepository m_students;
            CsvRubricRepository m_rubrics;
            CsvAssessmentRepository m_assessments;
            bool m_active = true;
        };
    }

    CsvTransactionFactory::CsvTransactionFactory(std::filesystem::path directory)
        : m_directory(std::filesystem::absolute(directory)) {}

    std::unique_ptr<application::Transaction> CsvTransactionFactory::begin() {
        return std::make_unique<CsvTransaction>(m_directory);
    }
}
