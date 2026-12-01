#include "repository_fixture.hpp"

#include "rubric/add_criterion.hpp"
#include "rubric/add_rubric.hpp"
#include "rubric/change_criterion_settings.hpp"
#include "rubric/change_rubric_settings.hpp"
#include "rubric/list_rubric_criteria.hpp"
#include "rubric/list_rubrics.hpp"
#include "rubric/remove_criterion.hpp"
#include "rubric/remove_rubric.hpp"
#include "rubric/rename_criterion.hpp"
#include "rubric/rename_rubric.hpp"
#include "student/add_student.hpp"
#include "student/list_students.hpp"
#include "student/remove_student.hpp"
#include "student/rename_student.hpp"
#include "student_assessment/cancel_evaluation.hpp"
#include "student_assessment/correct_evaluation.hpp"
#include "student_assessment/enroll_student_in_rubric.hpp"
#include "student_assessment/list_student_evaluations_in_rubric.hpp"
#include "student_assessment/record_evaluation.hpp"
#include "student_assessment/unenroll_student_from_rubric.hpp"
#include "total/get_total_for_student_in_rubric.hpp"
#include "total/list_totals_for_all_students_in_rubric.hpp"

namespace pos::infrastructure::repo::test {
    namespace {
        using namespace application;
        using ApplicationWorkflowTest = RepositoryFixture;

        TEST_P(ApplicationWorkflowTest, EnrollmentEvaluationsAndTotalsThroughTheSameHandlers) {
            auto factory = makeFactory();
            auto& storage = *factory;
            const auto ada = student::AddStudent{storage}.execute({"Ada"}).student_id;
            const auto grace = student::AddStudent{storage}.execute({"Grace"}).student_id;
            const auto lab = rubric::AddRubric{storage}.execute({"Lab", 30}).rubric_id;
            student_assessment::EnrollStudentInRubric{storage}.execute({ada, lab});
            student_assessment::EnrollStudentInRubric{storage}.execute({grace, lab});

            total::GetTotalForStudentInRubric get_total{storage};
            EXPECT_FALSE(get_total.execute({ada, lab}).total.total_scores);

            const auto theory = rubric::AddCriterion{storage}.execute({lab, "Theory", 10, 1}).criterion_id;
            const auto practice = rubric::AddCriterion{storage}.execute({lab, "Practice", 20, 3}).criterion_id;
            const auto total_without_evaluations = get_total.execute({ada, lab}).total.total_scores;
            ASSERT_TRUE(total_without_evaluations);
            EXPECT_EQ(total_without_evaluations->total_score, 0);

            student_assessment::RecordEvaluation{storage}.execute({ada, lab, theory, 0});
            auto evaluations = student_assessment::ListStudentEvaluationsInRubric{storage}.execute({ada, lab}).evaluations;
            ASSERT_EQ(evaluations.size(), 2u);
            EXPECT_EQ(evaluations[0].score, 0);
            EXPECT_FALSE(evaluations[1].score);
            EXPECT_THROW((rubric::RemoveCriterion{storage}.execute({lab, theory})), std::domain_error);
            EXPECT_THROW((student::RemoveStudent{storage}.execute({ada})), std::domain_error);
            EXPECT_THROW((rubric::RemoveRubric{storage}.execute({lab})), std::domain_error);
            EXPECT_THROW((student_assessment::UnenrollStudentFromRubric{storage}.execute({ada, lab})), std::domain_error);

            student_assessment::CorrectEvaluation{storage}.execute({ada, lab, theory, 10});
            student_assessment::RecordEvaluation{storage}.execute({ada, lab, practice, 20});
            EXPECT_THROW((rubric::ChangeCriterionSettings{storage}.execute({lab, theory, 9.5, 2})), std::domain_error);
            rubric::ChangeCriterionSettings{storage}.execute({lab, theory, 10, 2});

            auto reopened = makeFactory();
            auto result = total::ListTotalsForAllStudentsInRubric{*reopened}.execute({lab});
            ASSERT_EQ(result.totals.size(), 2u);
            EXPECT_EQ(result.totals[0].student_id, ada);
            ASSERT_TRUE(result.totals[0].total_scores);
            EXPECT_EQ(result.totals[0].total_scores->total_score, 30);
            EXPECT_EQ(result.totals[1].student_id, grace);
            ASSERT_TRUE(result.totals[1].total_scores);
            EXPECT_EQ(result.totals[1].total_scores->total_score, 0);

            student_assessment::CancelEvaluation{storage}.execute({ada, lab, theory});
            student_assessment::CancelEvaluation{storage}.execute({ada, lab, practice});
            EXPECT_EQ(total::ListTotalsForAllStudentsInRubric{storage}.execute({lab}).totals.size(), 2u);
            rubric::RemoveCriterion{storage}.execute({lab, theory});
            student_assessment::UnenrollStudentFromRubric{storage}.execute({ada, lab});
            EXPECT_EQ(total::ListTotalsForAllStudentsInRubric{storage}.execute({lab}).totals.size(), 1u);
        }

        TEST_P(ApplicationWorkflowTest, UpdatesAndDeletesAggregatesWithEmptyEnrollments) {
            auto factory = makeFactory();
            auto& storage = *factory;
            const auto ada = student::AddStudent{storage}.execute({"Ada"}).student_id;
            const auto lab = rubric::AddRubric{storage}.execute({"Lab", 30}).rubric_id;
            const auto exam = rubric::AddRubric{storage}.execute({"Exam", 100}).rubric_id;
            const auto criterion = rubric::AddCriterion{storage}.execute({lab, "Theory", 10, 1}).criterion_id;
            const auto exam_criterion = rubric::AddCriterion{storage}.execute({exam, "Questions", 20, 1}).criterion_id;
            EXPECT_EQ(criterion, exam_criterion);
            student_assessment::EnrollStudentInRubric{storage}.execute({ada, lab});
            student_assessment::EnrollStudentInRubric{storage}.execute({ada, exam});

            student::RenameStudent{storage}.execute({ada, "Ada Lovelace"});
            rubric::RenameRubric{storage}.execute({lab, "Algorithms"});
            rubric::ChangeRubricSettings{storage}.execute({lab, 40});
            rubric::RenameCriterion{storage}.execute({lab, criterion, "Complexity"});
            const auto students = student::ListStudents{storage}.execute().students;
            ASSERT_EQ(students.size(), 1u);
            EXPECT_EQ(students[0].name, "Ada Lovelace");
            const auto rubrics = rubric::ListRubrics{storage}.execute().rubrics;
            ASSERT_EQ(rubrics.size(), 2u);
            EXPECT_EQ(rubrics[0].name, "Algorithms");
            EXPECT_EQ(rubrics[0].max_total_score, 40);
            const auto criteria = rubric::ListRubricCriteria{storage}.execute({lab}).criteria;
            ASSERT_EQ(criteria.size(), 1u);
            EXPECT_EQ(criteria[0].name, "Complexity");

            rubric::RemoveRubric{storage}.execute({lab});
            student::RemoveStudent{storage}.execute({ada});
            auto scope = storage.begin();
            EXPECT_FALSE(scope->rubrics().exists(domain::RubricId{lab}));
            EXPECT_TRUE(scope->rubrics().exists(domain::RubricId{exam}));
            EXPECT_TRUE(scope->assessments().findAllByRubricId(domain::RubricId{lab}).empty());
            EXPECT_TRUE(scope->assessments().findAllByRubricId(domain::RubricId{exam}).empty());
            EXPECT_FALSE(scope->students().exists(domain::StudentId{ada}));
        }

        INSTANTIATE_TEST_SUITE_P(StorageBackends, ApplicationWorkflowTest,
            testing::Values(Backend::Csv, Backend::Sqlite), backendName);
    }
}
