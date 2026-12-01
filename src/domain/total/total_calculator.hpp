#pragma once
#include <optional>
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
            if (criteria.empty()) return std::nullopt;
            return rubric.gradingScale().apply(rubric.fractionStrategy().calculate(rubric, assessment));
        }
    };
}
