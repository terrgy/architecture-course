#include <gmock/gmock.h>
#include "total/total_calculator.hpp"
#include "rubric/criterion_changes_service.hpp"
#include "support/mock_student_assessment_repository.hpp"
#include "support/rubric_fixtures.hpp"

namespace pos::domain::test {
    namespace {
        namespace fixtures = pos::test_support;
        const CriterionId first{1}, second{2};

        Rubric makeRubric() {
            auto rubric = fixtures::weightedRubric(RubricId{1}, Name{"Course"}, MaxTotalScore{100});
            fixtures::addWeightedCriterion(rubric, first, Name{"Homework"}, MaxCriterionScore{10}, CriterionWeight{1});
            fixtures::addWeightedCriterion(rubric, second, Name{"Exam"}, MaxCriterionScore{100}, CriterionWeight{3});
            return rubric;
        }
        StudentAssessment makeAssessment(const Rubric& rubric) {
            StudentAssessment assessment{{StudentId{1}, rubric.getId()}};
            assessment.recordEvaluation(rubric, first, EvaluationScore{5});
            assessment.recordEvaluation(rubric, second, EvaluationScore{90});
            return assessment;
        }

        // Deliberately unknown to production factories/codecs: domain extensibility
        // requires only the approved three virtual operations, with no weight API.
        class LimitedCriterionStrategy final : public FractionStrategy {
        public:
            Fraction calculate(const Rubric&, const StudentAssessment&) const override { return Fraction{0.25}; }
            void validateFor(std::span<const Criterion> criteria) const override {
                for (const auto& criterion : criteria) {
                    if (criterion.getMaxScore().getValue() > 20) throw std::invalid_argument("Maximum above 20");
                }
            }
            std::unique_ptr<FractionStrategy> clone() const override {
                return std::make_unique<LimitedCriterionStrategy>(*this);
            }
        };
        class FixedTenScale final : public GradingScale {
        public:
            Total apply(Fraction fraction) const override { return Total{TotalScore{10 * fraction.getValue()}, maximum()}; }
            MaxTotalScore maximum() const override { return MaxTotalScore{10}; }
            std::unique_ptr<GradingScale> clone() const override { return std::make_unique<FixedTenScale>(*this); }
        };
    }

    TEST(CalculationPolicyTest, SwitchingToEqualAverageUsesNormalizedScores) {
        auto rubric = makeRubric();
        const auto assessment = makeAssessment(rubric);
        EXPECT_DOUBLE_EQ(TotalCalculator::calculateTotalScore(rubric, assessment)->getScore().getValue(), 80);
        rubric.changeFractionStrategy(fixtures::equal());
        EXPECT_DOUBLE_EQ(TotalCalculator::calculateTotalScore(rubric, assessment)->getScore().getValue(), 70);
        EXPECT_NE(dynamic_cast<const EqualAverageStrategy*>(&rubric.fractionStrategy()), nullptr);
    }

    TEST(CalculationPolicyTest, WeightedStrategyRequiresExactlyOneWeightPerCriterion) {
        auto rubric = makeRubric();
        rubric.changeFractionStrategy(fixtures::equal());
        EXPECT_THROW(rubric.changeFractionStrategy(fixtures::weighted({{first, CriterionWeight{2}}})), std::invalid_argument);
        EXPECT_THROW(rubric.changeFractionStrategy(fixtures::weighted({{first, CriterionWeight{2}}, {CriterionId{99}, CriterionWeight{1}}})), std::invalid_argument);
        EXPECT_NE(dynamic_cast<const EqualAverageStrategy*>(&rubric.fractionStrategy()), nullptr);
        rubric.changeFractionStrategy(fixtures::weighted({{first, CriterionWeight{2}}, {second, CriterionWeight{1}}}));
        EXPECT_EQ(fixtures::weights(rubric).at(first).getValue(), 2);
    }

    TEST(CalculationPolicyTest, AddingCriterionRequiresCompatibleReplacementAndCommitsBothTogether) {
        auto rubric = makeRubric();
        const CriterionId third{3};
        EXPECT_THROW(rubric.addCriterion(Criterion{third, Name{"Extra"}, MaxCriterionScore{10}},
            StrategyValue<FractionStrategy>{rubric.fractionStrategy().clone()}), std::invalid_argument);
        EXPECT_EQ(rubric.findCriterion(third), nullptr);
        EXPECT_EQ(fixtures::weights(rubric).size(), 2);
        auto weights = fixtures::weights(rubric);
        weights.emplace(third, CriterionWeight{5});
        rubric.addCriterion(Criterion{third, Name{"Extra"}, MaxCriterionScore{10}}, fixtures::weighted(std::move(weights)));
        EXPECT_NE(rubric.findCriterion(third), nullptr);
        EXPECT_EQ(fixtures::weights(rubric).at(third).getValue(), 5);
    }

    TEST(CalculationPolicyTest, RemovingCriterionRequiresCompatibleReplacementAndPreservesStateOnFailure) {
        auto rubric = makeRubric();
        testing::NiceMock<MockStudentAssessmentRepository> assessments;
        CriterionChangesService service{assessments};
        EXPECT_THROW(service.remove(rubric, second,
            StrategyValue<FractionStrategy>{rubric.fractionStrategy().clone()}), std::invalid_argument);
        EXPECT_NE(rubric.findCriterion(second), nullptr);
        EXPECT_EQ(fixtures::weights(rubric).size(), 2);
        service.remove(rubric, second, fixtures::weighted({{first, CriterionWeight{1}}}));
        EXPECT_EQ(rubric.findCriterion(second), nullptr);
        EXPECT_EQ(fixtures::weights(rubric).size(), 1);
    }

    TEST(CalculationPolicyTest, EqualAverageSupportsCriterionEditsWithoutAnyParameters) {
        auto rubric = makeRubric();
        rubric.changeFractionStrategy(fixtures::equal());
        testing::NiceMock<MockStudentAssessmentRepository> assessments;
        CriterionChangesService service{assessments};
        service.remove(rubric, second, fixtures::equal());
        service.changeMaximum(rubric, first, MaxCriterionScore{20});
        rubric.addCriterion(Criterion{second, Name{"New exam"}, MaxCriterionScore{50}}, fixtures::equal());
        EXPECT_EQ(rubric.findCriterion(first)->getMaxScore().getValue(), 20);
        EXPECT_EQ(rubric.getCriteria().size(), 2);
    }

    TEST(CalculationPolicyTest, MissingEvaluationsRemainZeroAndMinimumMarkDoesNotCreateAGrade) {
        auto rubric = makeRubric();
        rubric.changeFractionStrategy(fixtures::equal());
        StudentAssessment assessment{{StudentId{1}, rubric.getId()}};
        assessment.recordEvaluation(rubric, first, EvaluationScore{10});
        EXPECT_EQ(TotalCalculator::calculateTotalScore(rubric, assessment)->getScore().getValue(), 50);
        assessment.cancelEvaluation(rubric, first);
        rubric.changeGradingScale(fixtures::integer(MaxTotalScore{10}, TotalScore{2}, RoundingMode::Nearest));
        EXPECT_EQ(TotalCalculator::calculateTotalScore(rubric, assessment)->getScore().getValue(), 2);
        EXPECT_TRUE(assessment.getState().evaluations.empty());
        Rubric empty{rubric.getId(), Name{"Empty"}, fixtures::equal(), StrategyValue<GradingScale>{rubric.gradingScale().clone()}};
        EXPECT_FALSE(TotalCalculator::calculateTotalScore(empty, assessment));
    }

    TEST(CalculationPolicyTest, CopiesAndSnapshotsOwnIndependentConcretePolicies) {
        auto original = makeRubric();
        auto copy = original;
        auto snapshot = original.getState();
        EXPECT_NE(&copy.fractionStrategy(), &original.fractionStrategy());
        EXPECT_NE(&snapshot.fractionStrategy.get(), &original.fractionStrategy());
        EXPECT_NE(&snapshot.gradingScale.get(), &original.gradingScale());
        copy.changeFractionStrategy(fixtures::equal());
        snapshot.fractionStrategy = fixtures::weighted({{first, CriterionWeight{7}}, {second, CriterionWeight{3}}});
        const Rubric restored{snapshot};
        EXPECT_EQ(fixtures::weights(original).at(first).getValue(), 1);
        EXPECT_EQ(fixtures::weights(restored).at(first).getValue(), 7);
        original = copy;
        EXPECT_NE(&copy.fractionStrategy(), &original.fractionStrategy());
        EXPECT_NE(dynamic_cast<const EqualAverageStrategy*>(&original.fractionStrategy()), nullptr);
    }

    TEST(CalculationPolicyTest, ReconstructionRejectsMismatchedPolicyState) {
        auto state = makeRubric().getState();
        state.fractionStrategy = fixtures::weighted({{second, CriterionWeight{3}}});
        EXPECT_THROW((void)Rubric{state}, std::invalid_argument);
    }

    TEST(CalculationPolicyTest, UnknownConcreteStrategiesWorkAndSurviveDomainSnapshots) {
        Rubric rubric{RubricId{1}, Name{"Course"},
            StrategyValue<FractionStrategy>{std::make_unique<LimitedCriterionStrategy>()},
            StrategyValue<GradingScale>{std::make_unique<FixedTenScale>()}};
        rubric.addCriterion(Criterion{first, Name{"Homework"}, MaxCriterionScore{10}},
            StrategyValue<FractionStrategy>{rubric.fractionStrategy().clone()});
        const Rubric restored{rubric.getState()};
        const StudentAssessment assessment{{StudentId{1}, rubric.getId()}};
        EXPECT_EQ(TotalCalculator::calculateTotalScore(restored, assessment)->getScore().getValue(), 2.5);
        EXPECT_NE(dynamic_cast<const LimitedCriterionStrategy*>(&restored.fractionStrategy()), nullptr);
        EXPECT_NE(dynamic_cast<const FixedTenScale*>(&restored.gradingScale()), nullptr);
        testing::NiceMock<MockStudentAssessmentRepository> assessments;
        CriterionChangesService service{assessments};
        EXPECT_THROW(service.changeMaximum(rubric, first, MaxCriterionScore{30}), std::invalid_argument);
        EXPECT_EQ(rubric.findCriterion(first)->getMaxScore().getValue(), 10);
    }

    TEST(CalculationPolicyTest, DirectCalculationRejectsEmptyOrUnrelatedAssessment) {
        auto rubric = fixtures::weightedRubric(RubricId{1}, Name{"Empty"}, MaxTotalScore{10});
        StudentAssessment assessment{{StudentId{1}, rubric.getId()}};
        EXPECT_THROW((void)rubric.fractionStrategy().calculate(rubric, assessment), std::invalid_argument);
        EXPECT_THROW((void)EqualAverageStrategy{}.calculate(rubric, assessment), std::invalid_argument);
        fixtures::addWeightedCriterion(rubric, first, Name{"Work"}, MaxCriterionScore{10}, CriterionWeight{1});
        StudentAssessment other{{StudentId{1}, RubricId{2}}};
        EXPECT_THROW((void)rubric.fractionStrategy().calculate(rubric, other), std::invalid_argument);
        EXPECT_THROW((void)EqualAverageStrategy{}.calculate(rubric, other), std::invalid_argument);
    }
}
