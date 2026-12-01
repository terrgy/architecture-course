#include "calculation_codec.hpp"
#include "repository_fixture.hpp"
#include "support/rubric_fixtures.hpp"
#include "rubric/add_rubric.hpp"
#include "rubric/list_rubrics.hpp"
#include "student/add_student.hpp"
#include "student/list_students.hpp"
#include <limits>

namespace pos::infrastructure::repo::test {
    namespace {
        class UnsupportedFraction final : public domain::FractionStrategy {
        public:
            domain::Fraction calculate(const domain::Rubric&, const domain::StudentAssessment&) const override {
                return domain::Fraction{0};
            }
            void validateFor(std::span<const domain::Criterion>) const override {}
            std::unique_ptr<domain::FractionStrategy> clone() const override {
                return std::make_unique<UnsupportedFraction>(*this);
            }
        };
        class UnsupportedScale final : public domain::GradingScale {
        public:
            domain::Total apply(domain::Fraction fraction) const override {
                return domain::Total{domain::TotalScore{fraction.getValue()}, maximum()};
            }
            domain::MaxTotalScore maximum() const override { return domain::MaxTotalScore{1}; }
            std::unique_ptr<domain::GradingScale> clone() const override { return std::make_unique<UnsupportedScale>(*this); }
        };

        TEST(CalculationCodecTest, FractionRoundTripPreservesConcreteTypeAndExactWeights) {
            const FractionRecord record{"weighted", {{1, 1e308}, {9, std::numeric_limits<double>::denorm_min()}}};
            const auto strategy = FractionStrategyCodec{}.decode(record);
            const auto* weighted = dynamic_cast<const domain::WeightedAverageStrategy*>(&strategy.get());
            ASSERT_NE(weighted, nullptr);
            EXPECT_EQ(weighted->weights().at(domain::CriterionId{9}).getValue(), std::numeric_limits<double>::denorm_min());
            const auto encoded = FractionStrategyCodec{}.encode(strategy.get());
            EXPECT_EQ(encoded.method, record.method);
            EXPECT_EQ(encoded.weights, record.weights);
            const auto equal = FractionStrategyCodec{}.decode({"equal", {}});
            EXPECT_NE(dynamic_cast<const domain::EqualAverageStrategy*>(&equal.get()), nullptr);
        }

        TEST(CalculationCodecTest, RejectsInvalidWeightsAndIrrelevantConfiguration) {
            EXPECT_THROW((void)FractionStrategyCodec{}.decode({"weighted", {{1, 0}}}), std::invalid_argument);
            EXPECT_THROW((void)FractionStrategyCodec{}.decode({"equal", {{1, 2}}}), std::invalid_argument);
            EXPECT_THROW((void)FractionStrategyCodec{}.decode({"unknown", {}}), std::invalid_argument);
            EXPECT_THROW((void)GradingScaleCodec{}.decode({"continuous", 10, {}, "floor"}), std::invalid_argument);
            EXPECT_THROW((void)GradingScaleCodec{}.decode({"rounded", 10, {}, {}}), std::invalid_argument);
            EXPECT_THROW((void)GradingScaleCodec{}.decode({"integer", 10, {}, "nearest"}), std::invalid_argument);
            EXPECT_THROW((void)GradingScaleCodec{}.decode({"integer", 10, 11, "nearest"}), std::invalid_argument);
            EXPECT_THROW((void)GradingScaleCodec{}.decode({"unknown", 10, {}, {}}), std::invalid_argument);
        }

        TEST(CalculationCodecTest, IntegerScaleRoundTripPreservesBoundsAndRounding) {
            const auto scale = GradingScaleCodec{}.decode({"integer", 10, 2, "ceil"});
            EXPECT_EQ(scale.get().apply(domain::Fraction{0.61}).getScore().getValue(), 7);
            EXPECT_EQ(scale.get().apply(domain::Fraction{0}).getScore().getValue(), 2);
            const auto record = GradingScaleCodec{}.encode(scale.get());
            EXPECT_EQ(record.method, "integer");
            EXPECT_EQ(record.maximum, 10);
            EXPECT_EQ(record.minimum, 2);
            EXPECT_EQ(record.rounding, "ceil");
        }

        TEST(CalculationCodecTest, UnsupportedConcreteTypesFailExplicitly) {
            EXPECT_THROW((void)FractionStrategyCodec{}.encode(UnsupportedFraction{}), std::invalid_argument);
            EXPECT_THROW((void)GradingScaleCodec{}.encode(UnsupportedScale{}), std::invalid_argument);
        }

        using PolicyEncodingFailureTest = RepositoryFixture;
        TEST_P(PolicyEncodingFailureTest, EncodingFailureDoesNotPublishEarlierWrites) {
            auto factory = makeFactory();
            const auto student_id = application::student::AddStudent{*factory}.execute({"Ada"}).student_id;
            const auto rubric_id = application::rubric::AddRubric{*factory}.execute({"Course", 10}).rubric_id;
            EXPECT_THROW({
                auto scope = factory->begin();
                auto student = *scope->students().findById(domain::StudentId{student_id});
                student.rename(domain::Name{"Changed"});
                scope->students().update(student);
                auto rubric = *scope->rubrics().findById(domain::RubricId{rubric_id});
                rubric.changeFractionStrategy(domain::StrategyValue<domain::FractionStrategy>{std::make_unique<UnsupportedFraction>()});
                scope->rubrics().update(rubric);
                scope->commit();
            }, std::invalid_argument);
            EXPECT_EQ(application::student::ListStudents{*factory}.execute().students[0].name, "Ada");
            EXPECT_EQ(application::rubric::ListRubrics{*factory}.execute().rubrics[0].fraction.method, "weighted");
        }
        INSTANTIATE_TEST_SUITE_P(ConcreteAdapters, PolicyEncodingFailureTest,
            testing::Values(Backend::Csv, Backend::Sqlite), backendName);
    }
}
