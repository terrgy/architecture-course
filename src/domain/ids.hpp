#pragma once

#include <compare>
#include <cstdint>

namespace pos::domain {
    struct StudentId {
        std::uint64_t value;

        auto operator<=>(const StudentId &) const = default;
    };

    struct RubricId {
        std::uint64_t value;

        auto operator<=>(const RubricId &) const = default;
    };

    struct CriterionId {
        std::uint64_t value;

        auto operator<=>(const CriterionId &) const = default;
    };

    struct StudentAssessmentId {
        StudentId student_id;
        RubricId rubric_id;

        auto operator<=>(const StudentAssessmentId &) const = default;
    };
}
