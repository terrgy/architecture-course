#include <gtest/gtest.h>
#include "support/rubric_fixtures.hpp"

namespace pos::domain::test {
    namespace {
        class ThrowingClone final : public FractionStrategy {
        public:
            Fraction calculate(const Rubric&, const StudentAssessment&) const override { return Fraction{0}; }
            void validateFor(std::span<const Criterion>) const override {}
            std::unique_ptr<FractionStrategy> clone() const override { throw std::runtime_error("Clone failed"); }
        };
    }

    TEST(StrategyValueTest, NullOwnershipIsRejected) {
        EXPECT_THROW((StrategyValue<FractionStrategy>{nullptr}), std::invalid_argument);
    }

    TEST(StrategyValueTest, FailedCopyAssignmentPreservesTheExistingStrategy) {
        auto target = test_support::equal();
        StrategyValue<FractionStrategy> source{std::make_unique<ThrowingClone>()};
        EXPECT_THROW(target = source, std::runtime_error);
        EXPECT_NE(dynamic_cast<const EqualAverageStrategy*>(&target.get()), nullptr);
    }

    TEST(StrategyValueTest, MoveTransfersOwnershipAndTheSourceCanBeReassigned) {
        auto original = test_support::equal();
        const auto* address = &original.get();
        auto moved = std::move(original);
        EXPECT_EQ(&moved.get(), address);
        EXPECT_THROW((void)original.get(), std::logic_error);
        original = test_support::weighted();
        EXPECT_NE(dynamic_cast<const WeightedAverageStrategy*>(&original.get()), nullptr);
    }
}
