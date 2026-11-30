#pragma once

#include "rubric/rubric.hpp"
#include "student/student.hpp"
#include "student_assessment/student_assessment.hpp"

#include <filesystem>
#include <map>

namespace pos::infrastructure::repo::csv {
    struct StoredRubric {
        domain::Rubric rubric;
        std::uint64_t last_criterion_id;
    };

    struct Snapshot {
        std::map<domain::StudentId, domain::Student> students;
        std::map<domain::RubricId, StoredRubric> rubrics;
        std::map<domain::StudentAssessmentId, domain::AssessmentState> assessments;
        std::uint64_t last_student_id = 0;
        std::uint64_t last_rubric_id = 0;
    };

    class SnapshotStore {
    public:
        explicit SnapshotStore(const std::filesystem::path& directory);
        ~SnapshotStore();

        SnapshotStore(const SnapshotStore&) = delete;
        SnapshotStore& operator=(const SnapshotStore&) = delete;

        Snapshot read() const;
        void publish(const Snapshot& snapshot) const;
        void close() noexcept;

    private:
        std::filesystem::path m_directory;
        std::filesystem::path m_current;
        int m_lock = -1;
    };
}
