#pragma once

#include <optional>

#include <algorithm>

#include "../rubric/rubric.hpp"
#include "../student_assessment/student_assessment.hpp"
#include "total.hpp"

namespace pos::domain {
    class TotalCalculator {
    public:
        static std::optional<Total> calculateTotalScore(const Rubric& rubric, const StudentAssessment& assessment) {
            if (assessment.getId().rubric_id != rubric.getId()) {
                throw std::invalid_argument("Assessment does not belong to the provided rubric");
            }

            const auto criteria = rubric.getCriteria();
            if (criteria.empty()) {
                return std::nullopt; // No criteria, no total score
            }

            double max_weight = 0.0;
            for (const auto& criterion : criteria) {
                max_weight = std::max(max_weight, criterion.getWeight().getValue());
            }

            double weight_sum = 0.0;
            double weighted_score_sum = 0.0;

            for (const auto& criterion : criteria) {
                const auto evaluation = assessment.getEvaluation(rubric, criterion.getId());
                double evaluation_score = 0.0; // default score for missing evaluations
                if (evaluation.has_value()) {
                    evaluation_score = evaluation->getValue();
                }

                const double normalized_weight = criterion.getWeight().getValue() / max_weight;
                weight_sum += normalized_weight;
                weighted_score_sum += evaluation_score / criterion.getMaxScore().getValue() * normalized_weight;
            }

            const double earnedFraction = weighted_score_sum / weight_sum;
            const TotalScore total_score{
                rubric.getMaxTotalScore().getValue() * earnedFraction
            };
            return {Total{total_score, rubric.getMaxTotalScore()}};
        }
    };
}