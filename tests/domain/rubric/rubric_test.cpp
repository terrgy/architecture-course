#include "support/rubric_fixtures.hpp"

namespace fixtures = pos::test_support;

#include <gtest/gtest.h>

#include <stdexcept>

#include "rubric/rubric.hpp"

namespace pos::domain::test {
    namespace {
        constexpr RubricId kRubricId{7};
        constexpr CriterionId kCriterionId{3};

        TEST(RubricTest, NewRubricStartsWithoutCriteria) {
            const Rubric rubric = fixtures::weightedRubric(kRubricId, Name{"Course"}, MaxTotalScore{30});

            EXPECT_EQ(rubric.getId(), kRubricId);
            EXPECT_EQ(rubric.getName().getValue(), "Course");
            EXPECT_DOUBLE_EQ(rubric.gradingScale().maximum().getValue(), 30);
            EXPECT_TRUE(rubric.getCriteria().empty());
            EXPECT_EQ(rubric.findCriterion(kCriterionId), nullptr);
        }

        TEST(RubricTest, ChangingNameAndMaximumPreservesIdentityAndCriteria) {
            Rubric rubric = fixtures::weightedRubric(kRubricId, Name{"Course"}, MaxTotalScore{30});
            fixtures::addWeightedCriterion(rubric, kCriterionId, Name{"Homework"}, MaxCriterionScore{10}, CriterionWeight{2});

            rubric.rename(Name{"Advanced Course"});
            rubric.changeGradingScale(fixtures::continuous(MaxTotalScore{50}));

            EXPECT_EQ(rubric.getId(), kRubricId);
            EXPECT_EQ(rubric.getName().getValue(), "Advanced Course");
            EXPECT_DOUBLE_EQ(rubric.gradingScale().maximum().getValue(), 50);
            const auto* criterion = rubric.findCriterion(kCriterionId);
            ASSERT_NE(criterion, nullptr);
            EXPECT_EQ(criterion->getName().getValue(), "Homework");
            EXPECT_DOUBLE_EQ(criterion->getMaxScore().getValue(), 10);
            EXPECT_DOUBLE_EQ(fixtures::weights(rubric).at(kCriterionId).getValue(), 2);
        }

        TEST(RubricTest, RenamingCriterionPreservesItsIdentityAndSettings) {
            Rubric rubric = fixtures::weightedRubric(kRubricId, Name{"Course"}, MaxTotalScore{30});
            fixtures::addWeightedCriterion(rubric, kCriterionId, Name{"Homework"}, MaxCriterionScore{10}, CriterionWeight{2});

            rubric.renameCriterion(kCriterionId, Name{"Written exercises"});

            const auto* criterion = rubric.findCriterion(kCriterionId);
            ASSERT_NE(criterion, nullptr);
            EXPECT_EQ(criterion->getId(), kCriterionId);
            EXPECT_EQ(criterion->getName().getValue(), "Written exercises");
            EXPECT_DOUBLE_EQ(criterion->getMaxScore().getValue(), 10);
            EXPECT_DOUBLE_EQ(fixtures::weights(rubric).at(kCriterionId).getValue(), 2);
        }

        TEST(RubricTest, RejectsRenamingUnknownCriterion) {
            Rubric rubric = fixtures::weightedRubric(kRubricId, Name{"Course"}, MaxTotalScore{30});

            EXPECT_THROW(rubric.renameCriterion(kCriterionId, Name{"Homework"}), std::invalid_argument);
            EXPECT_TRUE(rubric.getCriteria().empty());
        }

        TEST(RubricTest, RejectsDuplicateCriterionIdAndPreservesOriginalCriterion) {
            Rubric rubric = fixtures::weightedRubric(kRubricId, Name{"Course"}, MaxTotalScore{30});
            fixtures::addWeightedCriterion(rubric, kCriterionId, Name{"Homework"}, MaxCriterionScore{10}, CriterionWeight{2});

            EXPECT_THROW(
                fixtures::addWeightedCriterion(rubric, kCriterionId, Name{"Project"}, MaxCriterionScore{20}, CriterionWeight{3}),
                std::runtime_error);

            const auto criteria = rubric.getCriteria();
            ASSERT_EQ(criteria.size(), 1);
            EXPECT_EQ(criteria.front().getName().getValue(), "Homework");
            EXPECT_DOUBLE_EQ(criteria.front().getMaxScore().getValue(), 10);
            EXPECT_DOUBLE_EQ(fixtures::weights(rubric).at(kCriterionId).getValue(), 2);
        }

        TEST(RubricTest, CriterionIdsAreScopedToTheirRubric) {
            Rubric first = fixtures::weightedRubric(kRubricId, Name{"Mathematics"}, MaxTotalScore{30});
            Rubric second = fixtures::weightedRubric(RubricId{8}, Name{"Computing"}, MaxTotalScore{30});
            fixtures::addWeightedCriterion(first, kCriterionId, Name{"Written exercises"}, MaxCriterionScore{10}, CriterionWeight{2});
            fixtures::addWeightedCriterion(second, kCriterionId, Name{"Project"}, MaxCriterionScore{20}, CriterionWeight{3});

            const auto* first_criterion = first.findCriterion(kCriterionId);
            const auto* second_criterion = second.findCriterion(kCriterionId);
            ASSERT_NE(first_criterion, nullptr);
            ASSERT_NE(second_criterion, nullptr);
            EXPECT_EQ(first_criterion->getName().getValue(), "Written exercises");
            EXPECT_EQ(second_criterion->getName().getValue(), "Project");
        }

        TEST(RubricTest, SnapshotIsDetachedAndReconstructionPreservesState) {
            const CriterionId project_id{8};
            Rubric original = fixtures::weightedRubric(kRubricId, Name{"Course"}, MaxTotalScore{30});
            fixtures::addWeightedCriterion(original, kCriterionId, Name{"Homework"}, MaxCriterionScore{10}, CriterionWeight{2});
            fixtures::addWeightedCriterion(original, project_id, Name{"Project"}, MaxCriterionScore{20}, CriterionWeight{3});
            auto snapshot = original.getState();

            original.rename(Name{"Advanced Course"});
            original.changeGradingScale(fixtures::continuous(MaxTotalScore{50}));
            original.renameCriterion(kCriterionId, Name{"Written exercises"});
            const Rubric restored{snapshot};
            snapshot.criteria.clear();

            EXPECT_EQ(restored.getId(), kRubricId);
            EXPECT_EQ(restored.getName().getValue(), "Course");
            EXPECT_DOUBLE_EQ(restored.gradingScale().maximum().getValue(), 30);
            ASSERT_EQ(restored.getCriteria().size(), 2);
            const auto* homework = restored.findCriterion(kCriterionId);
            ASSERT_NE(homework, nullptr);
            EXPECT_EQ(homework->getName().getValue(), "Homework");
            EXPECT_DOUBLE_EQ(homework->getMaxScore().getValue(), 10);
            EXPECT_DOUBLE_EQ(fixtures::weights(restored).at(kCriterionId).getValue(), 2);
            const auto* project = restored.findCriterion(project_id);
            ASSERT_NE(project, nullptr);
            EXPECT_EQ(project->getName().getValue(), "Project");
            EXPECT_DOUBLE_EQ(project->getMaxScore().getValue(), 20);
            EXPECT_DOUBLE_EQ(fixtures::weights(restored).at(project_id).getValue(), 3);
        }

        TEST(RubricTest, ReconstructionRejectsDuplicateCriterionIds) {
            const RubricState snapshot{
                .id = kRubricId,
                .name = Name{"Course"},
                .criteria = {
                    Criterion{kCriterionId, Name{"Homework"}, MaxCriterionScore{10}},
                    Criterion{kCriterionId, Name{"Project"}, MaxCriterionScore{20}},
                },
                .fractionStrategy = fixtures::weighted({{kCriterionId, CriterionWeight{2}}}),
                .gradingScale = fixtures::continuous(MaxTotalScore{30}),
            };

            EXPECT_THROW(Rubric{snapshot}, std::invalid_argument);
        }
    }
}
