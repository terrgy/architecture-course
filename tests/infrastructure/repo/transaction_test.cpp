#include "support/rubric_fixtures.hpp"

namespace fixtures = pos::test_support;

#include "repository_fixture.hpp"

#include <chrono>
#include <future>
#include <limits>

namespace pos::infrastructure::repo::test {
    namespace {
        using namespace domain;
        using TransactionTest = RepositoryFixture;
        namespace fs = std::filesystem;

        TEST_P(TransactionTest, PersistsExactValuesAndEnrollmentWithoutEvaluations) {
            constexpr auto max_id = std::numeric_limits<std::uint64_t>::max();
            constexpr auto small = std::numeric_limits<double>::denorm_min();
            const StudentAssessmentId empty_id{StudentId{0}, RubricId{max_id}};
            const StudentAssessmentId evaluated_assessment_id{StudentId{max_id}, empty_id.rubric_id};
            const CriterionId criterion_id{max_id - 1};
            const Name name{"Анна, \"A\"\r\n" + std::string("a\0b", 3)};

            {
                auto factory = makeFactory();
                auto scope = factory->begin();
                scope->students().add(Student{empty_id.student_id, name});
                scope->students().add(Student{evaluated_assessment_id.student_id, name});
                Rubric rubric = fixtures::weightedRubric(empty_id.rubric_id, name, MaxTotalScore{1e308});
                fixtures::addWeightedCriterion(rubric, criterion_id, name, MaxCriterionScore{small}, CriterionWeight{small});
                scope->rubrics().add(rubric);
                scope->assessments().add(StudentAssessment{empty_id});
                StudentAssessment assessment_with_evaluation{evaluated_assessment_id};
                assessment_with_evaluation.recordEvaluation(rubric, criterion_id, EvaluationScore{small});
                scope->assessments().add(assessment_with_evaluation);
                scope->commit();
                EXPECT_THROW(scope->students(), std::logic_error);
            }

            auto factory = makeFactory();
            auto scope = factory->begin();
            const auto students = scope->students().findAllByIds(
                {evaluated_assessment_id.student_id, StudentId{42}, empty_id.student_id, evaluated_assessment_id.student_id});
            ASSERT_EQ(students.size(), 2u);
            EXPECT_EQ(students.at(evaluated_assessment_id.student_id).getName().getValue(), name.getValue());
            const auto rubric = scope->rubrics().findById(empty_id.rubric_id);
            ASSERT_TRUE(rubric);
            EXPECT_EQ(rubric->getName().getValue(), name.getValue());
            EXPECT_EQ(rubric->totalScale().maximum().getValue(), 1e308);
            ASSERT_NE(rubric->findCriterion(criterion_id), nullptr);
            EXPECT_EQ(rubric->findCriterion(criterion_id)->getMaxScore().getValue(), small);
            EXPECT_EQ(fixtures::weights(*rubric).at(criterion_id).getValue(), small);

            const auto assessments = scope->assessments().findAllByRubricId(empty_id.rubric_id);
            ASSERT_EQ(assessments.size(), 2u);
            EXPECT_EQ(assessments[0].getId(), empty_id);
            EXPECT_TRUE(assessments[0].getState().evaluations.empty());
            EXPECT_EQ(assessments[1].getId(), evaluated_assessment_id);
            EXPECT_EQ(assessments[1].getState().evaluations.at(criterion_id).getValue(), small);
            EXPECT_THROW(static_cast<void>(scope->students().nextId()), std::overflow_error);
            EXPECT_THROW(static_cast<void>(scope->rubrics().nextId()), std::overflow_error);
            EXPECT_EQ(scope->rubrics().nextCriterionId(empty_id.rubric_id), CriterionId{max_id});
            EXPECT_THROW(static_cast<void>(scope->rubrics().nextCriterionId(empty_id.rubric_id)), std::overflow_error);
        }

        TEST_P(TransactionTest, AllocationSurvivesDeletionAndRollsBackWithScope) {
            auto factory = makeFactory();
            const RubricId first_id{10};
            const RubricId second_id{20};
            {
                auto scope = factory->begin();
                const auto student_id = scope->students().nextId();
                scope->students().add(Student{student_id, Name{"Ada"}});
                scope->students().remove(student_id);
                for (const auto id : {first_id, second_id}) {
                    scope->rubrics().add(fixtures::weightedRubric(id, Name{"Lab"}, MaxTotalScore{10}));
                }
                EXPECT_EQ(scope->rubrics().nextCriterionId(first_id), CriterionId{1});
                EXPECT_EQ(scope->rubrics().nextCriterionId(second_id), CriterionId{1});
                EXPECT_EQ(scope->rubrics().nextCriterionId(first_id), CriterionId{2});
                scope->commit();
            }

            {
                auto scope = factory->begin();
                EXPECT_EQ(scope->students().nextId(), StudentId{2});
                EXPECT_EQ(scope->rubrics().nextId(), RubricId{21});
                EXPECT_EQ(scope->rubrics().nextCriterionId(first_id), CriterionId{3});
                EXPECT_EQ(scope->rubrics().nextCriterionId(second_id), CriterionId{2});
                scope->rubrics().remove(first_id);
            }

            auto scope = factory->begin();
            EXPECT_TRUE(scope->rubrics().exists(first_id));
            EXPECT_EQ(scope->students().nextId(), StudentId{2});
            EXPECT_EQ(scope->rubrics().nextId(), RubricId{21});
            EXPECT_EQ(scope->rubrics().nextCriterionId(first_id), CriterionId{3});
            EXPECT_EQ(scope->rubrics().nextCriterionId(second_id), CriterionId{2});
        }

        TEST_P(TransactionTest, RepositoriesRequireInsertionOrUpdateExplicitly) {
            auto factory = makeFactory();
            auto scope = factory->begin();
            const Student student{StudentId{1}, Name{"Ada"}};
            const Rubric rubric = fixtures::weightedRubric(RubricId{1}, Name{"Lab"}, MaxTotalScore{10});
            const StudentAssessment assessment{{student.getId(), rubric.getId()}};

            EXPECT_THROW(scope->students().update(student), std::out_of_range);
            EXPECT_THROW(scope->rubrics().update(rubric), std::out_of_range);
            EXPECT_FALSE(scope->students().exists(student.getId()));
            EXPECT_FALSE(scope->rubrics().exists(rubric.getId()));
            EXPECT_THROW(scope->assessments().add(assessment), std::exception);

            scope->students().add(student);
            scope->rubrics().add(rubric);
            EXPECT_THROW(scope->assessments().update(assessment), std::out_of_range);
            EXPECT_FALSE(scope->assessments().exists(assessment.getId()));
            scope->assessments().add(assessment);
            EXPECT_THROW(scope->assessments().add(assessment), std::runtime_error);
            EXPECT_THROW(scope->rubrics().add(rubric), std::runtime_error);

            auto loaded = scope->students().findById(student.getId());
            ASSERT_TRUE(loaded);
            loaded->rename(Name{"Ada Lovelace"});
            EXPECT_THROW(scope->students().add(*loaded), std::runtime_error);
            EXPECT_EQ(scope->students().findById(student.getId())->getName().getValue(), "Ada");
            scope->students().update(*loaded);
            EXPECT_EQ(scope->students().findById(student.getId())->getName().getValue(), "Ada Lovelace");
            scope->commit();
        }

        TEST_P(TransactionTest, RollsBackFirstDeletionWhenTheSecondWriteFails) {
            auto factory = makeFactory();
            const StudentId student_id{1};
            const Rubric empty_rubric = fixtures::weightedRubric(RubricId{1}, Name{"Lab"}, MaxTotalScore{10});
            Rubric exam_rubric = fixtures::weightedRubric(RubricId{2}, Name{"Exam"}, MaxTotalScore{10});
            const CriterionId criterion_id{1};
            fixtures::addWeightedCriterion(exam_rubric, criterion_id, Name{"Question"}, MaxCriterionScore{10}, CriterionWeight{1});
            const StudentAssessmentId empty_id{student_id, empty_rubric.getId()};
            const StudentAssessmentId evaluated_assessment_id{student_id, exam_rubric.getId()};
            {
                auto scope = factory->begin();
                scope->students().add(Student{student_id, Name{"Ada"}});
                scope->rubrics().add(empty_rubric);
                scope->rubrics().add(exam_rubric);
                scope->assessments().add(StudentAssessment{empty_id});
                StudentAssessment assessment_with_evaluation{evaluated_assessment_id};
                assessment_with_evaluation.recordEvaluation(exam_rubric, criterion_id, EvaluationScore{0});
                scope->assessments().add(assessment_with_evaluation);
                scope->commit();
            }

            const auto remove = [&] {
                auto scope = factory->begin();
                scope->assessments().removeEmptyForStudent(student_id);
                EXPECT_FALSE(scope->assessments().exists(empty_id));
                EXPECT_TRUE(scope->assessments().exists(evaluated_assessment_id));
                scope->students().remove(student_id);
                scope->commit();
            };
            EXPECT_THROW(remove(), std::runtime_error);

            auto scope = factory->begin();
            EXPECT_TRUE(scope->students().exists(student_id));
            EXPECT_TRUE(scope->assessments().exists(empty_id));
            EXPECT_TRUE(scope->assessments().hasEvaluationsFor(evaluated_assessment_id));
        }

        TEST_P(TransactionTest, AFailedRubricUpdateCanBeCaughtWithoutSavingItsPartialWrites) {
            auto factory = makeFactory();
            const StudentId student_id{1};
            const RubricId rubric_id{1};
            const CriterionId criterion_id{1};
            const StudentAssessmentId assessment_id{student_id, rubric_id};
            Rubric original = fixtures::weightedRubric(rubric_id, Name{"Original"}, MaxTotalScore{10});
            fixtures::addWeightedCriterion(original, criterion_id, Name{"Question"}, MaxCriterionScore{10}, CriterionWeight{1});
            StudentAssessment assessment{assessment_id};
            assessment.recordEvaluation(original, criterion_id, EvaluationScore{0});
            {
                auto scope = factory->begin();
                scope->students().add(Student{student_id, Name{"Before"}});
                scope->rubrics().add(original);
                scope->assessments().add(assessment);
                scope->commit();
            }

            {
                auto scope = factory->begin();
                scope->students().update(Student{student_id, Name{"After"}});
                const Rubric replacement = fixtures::weightedRubric(rubric_id, Name{"Replacement"}, MaxTotalScore{20});
                EXPECT_THROW(scope->rubrics().update(replacement), std::runtime_error);
                scope->commit();
            }

            auto scope = factory->begin();
            const auto rubric = scope->rubrics().findById(rubric_id);
            ASSERT_TRUE(rubric);
            EXPECT_EQ(rubric->getName().getValue(), "Original");
            EXPECT_EQ(rubric->totalScale().maximum().getValue(), 10);
            EXPECT_NE(rubric->findCriterion(criterion_id), nullptr);
            EXPECT_TRUE(scope->assessments().hasEvaluationsFor(assessment_id));
            const auto student = scope->students().findById(student_id);
            ASSERT_TRUE(student);
            EXPECT_EQ(student->getName().getValue(), "After");
        }

        TEST_P(TransactionTest, SerializesAllocationAcrossFactoryInstances) {
            using namespace std::chrono_literals;
            auto first = makeFactory();
            auto second = makeFactory();
            auto scope = first->begin();
            const auto first_id = scope->students().nextId();
            scope->students().add(Student{first_id, Name{"First"}});

            std::promise<void> started;
            auto ready = started.get_future();
            auto other = std::async(std::launch::async, [&] {
                started.set_value();
                auto competing = second->begin();
                const auto id = competing->students().nextId();
                competing->students().add(Student{id, Name{"Second"}});
                competing->commit();
                return id;
            });
            ready.get();
            EXPECT_EQ(other.wait_for(50ms), std::future_status::timeout);
            scope->commit();

            EXPECT_EQ(first_id, StudentId{1});
            EXPECT_EQ(other.get(), StudentId{2});
            EXPECT_EQ(first->begin()->students().findAll().size(), 2u);
        }

        TEST(CsvPublicationTest, AFailedRenameLeavesTheCommittedSnapshotReadable) {
            TemporaryDirectory directory;
            CsvTransactionFactory factory{directory.path()};
            const StudentId existing_id{1};
            {
                auto scope = factory.begin();
                scope->students().add(Student{existing_id, Name{"Committed"}});
                scope->commit();
            }

            const auto pointer = directory.path() / "CURRENT";
            const auto backup = directory.path() / "original-pointer";
            {
                auto scope = factory.begin();
                scope->students().update(Student{existing_id, Name{"Unpublished"}});
                fs::rename(pointer, backup);
                fs::create_directory(pointer);
                EXPECT_THROW(scope->commit(), fs::filesystem_error);
                fs::remove(pointer);
                fs::rename(backup, pointer);
            }

            const auto student = factory.begin()->students().findById(existing_id);
            ASSERT_TRUE(student);
            EXPECT_EQ(student->getName().getValue(), "Committed");
        }

        INSTANTIATE_TEST_SUITE_P(StorageBackends, TransactionTest,
            testing::Values(Backend::Csv, Backend::Sqlite), backendName);
    }
}
