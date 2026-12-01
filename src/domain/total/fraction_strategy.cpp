#include "weighted_average_strategy.hpp"
#include "equal_average_strategy.hpp"
#include "../rubric/rubric.hpp"
#include "../student_assessment/student_assessment.hpp"
#include <algorithm>
#include <set>

namespace pos::domain {
    namespace {
        std::vector<Criterion> calculationCriteria(const Rubric &rubric, const StudentAssessment &assessment) {
            if (assessment.getId().rubric_id != rubric.getId()) {
                throw std::invalid_argument("Assessment does not belong to the provided rubric");
            }
            auto criteria = rubric.getCriteria();
            if (criteria.empty()) throw std::invalid_argument("Cannot average an empty rubric");
            return criteria;
        }

        double earnedFraction(const Rubric &rubric, const StudentAssessment &assessment, const Criterion &criterion) {
            const auto evaluation = assessment.getEvaluation(rubric, criterion.getId());
            return evaluation ? evaluation->getValue() / criterion.getMaxScore().getValue() : 0;
        }
    }

    WeightedAverageStrategy::WeightedAverageStrategy(Weights weights) : m_weights(std::move(weights)) {
    }

    Fraction WeightedAverageStrategy::calculate(const Rubric &rubric, const StudentAssessment &assessment) const {
        const auto criteria = calculationCriteria(rubric, assessment);
        validateFor(criteria);
        double largest = 0;
        for (const auto &[id, weight]: m_weights) largest = std::max(largest, weight.getValue());
        long double numerator = 0, denominator = 0;
        for (const auto &criterion: criteria) {
            const long double weight = static_cast<long double>(m_weights.at(criterion.getId()).getValue()) / largest;
            numerator += weight * earnedFraction(rubric, assessment, criterion);
            denominator += weight;
        }
        return Fraction{static_cast<double>(numerator / denominator)};
    }

    void WeightedAverageStrategy::validateFor(std::span<const Criterion> criteria) const {
        if (criteria.size() != m_weights.size()) throw
                std::invalid_argument("Provide exactly one weight per criterion");
        std::set<CriterionId> seen;
        for (const auto &criterion: criteria) {
            if (!seen.insert(criterion.getId()).second) throw std::invalid_argument("Duplicate criterion ID");
            if (!m_weights.contains(criterion.getId())) throw std::invalid_argument("Missing criterion weight");
        }
    }

    std::unique_ptr<FractionStrategy> WeightedAverageStrategy::clone() const {
        return std::make_unique<WeightedAverageStrategy>(*this);
    }

    Fraction EqualAverageStrategy::calculate(const Rubric &rubric, const StudentAssessment &assessment) const {
        const auto criteria = calculationCriteria(rubric, assessment);
        long double sum = 0;
        for (const auto &criterion: criteria) sum += earnedFraction(rubric, assessment, criterion);
        return Fraction{static_cast<double>(sum / criteria.size())};
    }

    std::unique_ptr<FractionStrategy> EqualAverageStrategy::clone() const {
        return std::make_unique<EqualAverageStrategy>(*this);
    }
}
