#include "support/rubric_fixtures.hpp"

#include "repository_fixture.hpp"
#include "rubric/add_rubric.hpp"
#include "rubric/add_criterion.hpp"
#include "rubric/change_criterion_settings.hpp"
#include "rubric/change_rubric_settings.hpp"
#include "rubric/configure_rubric_calculation.hpp"
#include "rubric/list_rubrics.hpp"
#include "rubric/list_rubric_criteria.hpp"
#include "rubric/remove_criterion.hpp"
#include "student/add_student.hpp"
#include "student_assessment/enroll_student_in_rubric.hpp"
#include "student_assessment/record_evaluation.hpp"
#include "total/get_total_for_student_in_rubric.hpp"

namespace pos::infrastructure::repo::test {
    namespace {
        using namespace application;
        using CalculationPersistenceTest = RepositoryFixture;

        TEST_P(CalculationPersistenceTest, PoliciesSurviveReopeningAndChangeExistingTotals) {
            auto factory = makeFactory();
            auto& storage = *factory;
            const auto student = student::AddStudent{storage}.execute({"Ada"}).student_id;
            const auto rubric = rubric::AddRubric{storage}.execute({"Course", 100}).rubric_id;
            const auto first = rubric::AddCriterion{storage}.execute({rubric, "Homework", 10, 1}).criterion_id;
            const auto second = rubric::AddCriterion{storage}.execute({rubric, "Exam", 100, 3}).criterion_id;
            student_assessment::EnrollStudentInRubric{storage}.execute({student, rubric});
            student_assessment::RecordEvaluation{storage}.execute({student, rubric, first, 5});
            student_assessment::RecordEvaluation{storage}.execute({student, rubric, second, 90});
            EXPECT_DOUBLE_EQ((total::GetTotalForStudentInRubric{storage}.execute({student, rubric}).total.total_scores->total_score), 80);
            rubric::ConfigureRubricCalculation{storage}.execute({rubric, rubric::FractionSettings{"equal", {}},
                rubric::ScaleSettings{"integer", 10, 2, "nearest"}});
            factory = makeFactory();
            auto summaries = rubric::ListRubrics{*factory}.execute().rubrics;
            ASSERT_EQ(summaries.size(), 1);
            EXPECT_EQ(summaries[0].fraction.method, "equal");
            EXPECT_EQ(summaries[0].scale.minimum, 2);
            EXPECT_EQ(summaries[0].scale.rounding, "nearest");
            auto criteria = rubric::ListRubricCriteria{*factory}.execute({rubric}).criteria;
            EXPECT_FALSE(criteria[0].weight);
            EXPECT_FALSE(criteria[1].weight);
            EXPECT_EQ((total::GetTotalForStudentInRubric{*factory}.execute({student, rubric}).total.total_scores->total_score), 7);
            rubric::ConfigureRubricCalculation{*factory}.execute({rubric,
                rubric::FractionSettings{"weighted", {{first, 1}, {second, 3}}}, std::nullopt});
            EXPECT_EQ((total::GetTotalForStudentInRubric{*factory}.execute({student, rubric}).total.total_scores->total_score), 8);
            for (const auto& rounding : {"floor", "ceil", "nearest"}) {
                rubric::ConfigureRubricCalculation{*factory}.execute({rubric, std::nullopt,
                    rubric::ScaleSettings{"rounded", 10, std::nullopt, rounding}});
                factory = makeFactory();
                EXPECT_EQ(rubric::ListRubrics{*factory}.execute().rubrics[0].scale.rounding, rounding);
            }
        }

        TEST_P(CalculationPersistenceTest, FailedChangesPreservePolicyEvaluationsAndCriterionAllocation) {
            auto factory = makeFactory();
            auto& storage = *factory;
            const auto rubric = rubric::AddRubric{storage}.execute({"Course", 10, "equal", "integer", 2, "floor"}).rubric_id;
            EXPECT_THROW((void)(rubric::AddCriterion{storage}.execute({rubric, "Bad", 10, 1})), std::invalid_argument);
            const auto first = rubric::AddCriterion{storage}.execute({rubric, "Homework", 10, std::nullopt}).criterion_id;
            EXPECT_EQ(first, 1);
            EXPECT_THROW((rubric::ConfigureRubricCalculation{storage}.execute({rubric,
                rubric::FractionSettings{"weighted", {}}, rubric::ScaleSettings{"continuous", 100, {}, {}}})), std::invalid_argument);
            EXPECT_THROW((rubric::ChangeCriterionSettings{storage}.execute({rubric, first, 20, 1})), std::invalid_argument);
            EXPECT_THROW((rubric::ChangeRubricSettings{storage}.execute({rubric, 1})), std::invalid_argument);
            const auto summary = rubric::ListRubrics{storage}.execute().rubrics[0];
            EXPECT_EQ(summary.fraction.method, "equal");
            EXPECT_EQ(summary.scale.method, "integer");
            EXPECT_EQ(summary.scale.maximum, 10);
            const auto criterion = rubric::ListRubricCriteria{storage}.execute({rubric}).criteria[0];
            EXPECT_EQ(criterion.max_criterion_score, 10);
            EXPECT_FALSE(criterion.weight);
        }

        TEST_P(CalculationPersistenceTest, UncommittedPolicyWriteIsDiscarded) {
            auto factory = makeFactory();
            const auto id = rubric::AddRubric{*factory}.execute({"Course", 100}).rubric_id;
            {
                auto scope = factory->begin();
                auto rubric = *scope->rubrics().findById(domain::RubricId{id});
                rubric.changeFractionStrategy(test_support::equal());
                rubric.changeTotalScale(test_support::integer(domain::MaxTotalScore{10}, domain::TotalScore{2}, domain::RoundingMode::Nearest));
                scope->rubrics().update(rubric);
                // Destruction without commit must discard both policy changes.
            }
            const auto summary = rubric::ListRubrics{*factory}.execute().rubrics[0];
            EXPECT_EQ(summary.fraction.method, "weighted");
            EXPECT_EQ(summary.scale.method, "continuous");
            EXPECT_EQ(summary.scale.maximum, 100);
        }

        TEST_P(CalculationPersistenceTest, EqualAverageCriteriaCanBeUpdatedRemovedAndAllocatedPerRubric) {
            auto factory = makeFactory();
            const auto first = rubric::AddRubric{*factory}.execute({"First", 100, "equal"}).rubric_id;
            const auto second = rubric::AddRubric{*factory}.execute({"Second", 100, "equal"}).rubric_id;
            EXPECT_EQ((rubric::AddCriterion{*factory}.execute({first, "Exam", 10, {}}).criterion_id), 1);
            EXPECT_EQ((rubric::AddCriterion{*factory}.execute({second, "Exam", 10, {}}).criterion_id), 1);
            rubric::ChangeCriterionSettings{*factory}.execute({first, 1, 20, {}});
            EXPECT_EQ((rubric::ListRubricCriteria{*factory}.execute({first}).criteria[0].max_criterion_score), 20);
            rubric::RemoveCriterion{*factory}.execute({first, 1});
            EXPECT_EQ((rubric::AddCriterion{*factory}.execute({first, "New", 10, {}}).criterion_id), 2);
            EXPECT_EQ((rubric::ListRubricCriteria{*factory}.execute({second}).criteria.size()), 1);
        }

        INSTANTIATE_TEST_SUITE_P(ConcreteAdapters, CalculationPersistenceTest,
            testing::Values(Backend::Csv, Backend::Sqlite), backendName);
    }
}
