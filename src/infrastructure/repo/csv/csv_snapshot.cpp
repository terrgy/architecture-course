#include "csv_snapshot.hpp"

#include "../../format_score.hpp"
#include "csv_format.hpp"
#include "../calculation_codec.hpp"

#include <cerrno>
#include <charconv>
#include <chrono>
#include <cstdlib>
#include <fcntl.h>
#include <stdexcept>
#include <sys/file.h>
#include <system_error>
#include <thread>
#include <unistd.h>
#include <utility>
#include <set>

namespace pos::infrastructure::repo::csv {
    namespace {
        namespace fs = std::filesystem;
        using namespace domain;

        template <typename Number>
        Number parseNumber(const std::string& field) {
            Number value;
            const auto end = field.data() + field.size();
            const auto result = std::from_chars(field.data(), end, value);
            if (result.ec != std::errc{} || result.ptr != end) {
                throw std::runtime_error("Invalid numeric field in CSV snapshot");
            }
            return value;
        }

        const auto generation_prefix = std::string_view{"snapshot-"};

        fs::path readCurrent(const fs::path& directory) {
            const auto pointer = directory / "CURRENT";
            if (fs::symlink_status(pointer).type() == fs::file_type::not_found) {
                return {};
            }
            std::ifstream input(pointer, std::ios::binary);
            input.exceptions(std::ios::badbit);
            std::string generation;
            if (!std::getline(input, generation) || input.peek() != std::char_traits<char>::eof()
                || !generation.starts_with(generation_prefix)
                || generation.size() != generation_prefix.size() + 6
                || generation.find_first_not_of(
                    "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz",
                    generation_prefix.size()) != std::string::npos) {
                throw std::runtime_error("Invalid CSV snapshot pointer " + pointer.string());
            }
            return directory / generation;
        }

        void lockStore(int fd) {
            using namespace std::chrono_literals;
            const auto deadline = std::chrono::steady_clock::now() + 5s;
            while (::flock(fd, LOCK_EX | LOCK_NB) == -1) {
                const int error = errno;
                if (error == EINTR) {
                    continue;
                }
                if (error != EWOULDBLOCK || std::chrono::steady_clock::now() >= deadline) {
                    throw std::system_error(error, std::generic_category(), "Cannot lock CSV store");
                }
                std::this_thread::sleep_for(10ms);
            }
        }

        void readStudents(const fs::path& directory, Snapshot& snapshot) {
            CsvReader input(directory / "students.csv", {"student_id", "name"});
            CsvRow row;
            while (input.read(row)) {
                const StudentId id{parseNumber<std::uint64_t>(row[0])};
                if (id.value > snapshot.last_student_id
                    || !snapshot.students.emplace(id, Student{id, Name{row[1]}}).second) {
                    throw std::runtime_error("Invalid student ID in CSV snapshot");
                }
            }
        }

        void readRubrics(const fs::path& directory, Snapshot& snapshot) {
            CsvReader rubrics(directory / "rubrics.csv", {"rubric_id", "name", "maximum", "last_criterion_id"});
            struct PendingRubric {
                RubricId id;
                Name name;
                std::vector<Criterion> criteria;
                FractionRecord fraction;
                ScaleRecord scale;
            };
            std::map<RubricId, std::pair<PendingRubric, std::uint64_t>> states;
            CsvRow row;
            while (rubrics.read(row)) {
                const RubricId id{parseNumber<std::uint64_t>(row[0])};
                PendingRubric rubric{id, Name{row[1]}, {}, {"weighted", {}},
                    {"continuous", parseNumber<double>(row[2]), {}, {}}};
                if (id.value > snapshot.last_rubric_id
                    || !states.try_emplace(id, std::move(rubric), parseNumber<std::uint64_t>(row[3])).second) {
                    throw std::runtime_error("Invalid rubric ID in CSV snapshot");
                }
            }

            CsvReader criteria(directory / "criteria.csv", {"rubric_id", "criterion_id", "name", "maximum", "weight"});
            while (criteria.read(row)) {
                const auto rubric = states.find(RubricId{parseNumber<std::uint64_t>(row[0])});
                const CriterionId id{parseNumber<std::uint64_t>(row[1])};
                if (rubric == states.end() || id.value > rubric->second.second) {
                    throw std::runtime_error("Invalid criterion reference in CSV snapshot");
                }
                rubric->second.first.criteria.emplace_back(id, Name{row[2]},
                    MaxCriterionScore{parseNumber<double>(row[3])});
                if (!row[4].empty() && !rubric->second.first.fraction.weights.emplace(
                    id.value, parseNumber<double>(row[4])).second) {
                    throw std::runtime_error("Duplicate criterion weight in CSV snapshot");
                }
            }
            if (fs::exists(directory / "policies.csv")) {
                CsvReader policies(directory / "policies.csv", {"rubric_id", "fraction", "scale", "minimum", "rounding"});
                std::set<RubricId> seen;
                while (policies.read(row)) {
                    const RubricId id{parseNumber<std::uint64_t>(row[0])};
                    if (!states.contains(id) || !seen.insert(id).second)
                        throw std::runtime_error("Invalid rubric policy reference in CSV snapshot");
                    auto& state = states.at(id).first;
                    state.fraction.method = row[1];
                    state.scale.method = row[2];
                    state.scale.minimum = row[3].empty() ? std::nullopt : std::optional{parseNumber<double>(row[3])};
                    state.scale.rounding = row[4].empty() ? std::nullopt : std::optional{row[4]};
                }
                if (seen.size() != states.size()) throw std::runtime_error("Missing rubric policy in CSV snapshot");
            }
            for (const auto& [id, state] : states) {
                const auto& [rubric, last_criterion_id] = state;
                snapshot.rubrics.emplace(id, StoredRubric{Rubric{RubricState{rubric.id, rubric.name, rubric.criteria,
                    FractionStrategyCodec{}.decode(rubric.fraction), GradingScaleCodec{}.decode(rubric.scale)}}, last_criterion_id});
            }
        }

        StudentAssessmentId readAssessmentId(const CsvRow& row) {
            return {StudentId{parseNumber<std::uint64_t>(row[0])}, RubricId{parseNumber<std::uint64_t>(row[1])}};
        }

        void readAssessments(const fs::path& directory, Snapshot& snapshot) {
            CsvReader enrollments(directory / "enrollments.csv", {"student_id", "rubric_id"});
            CsvRow row;
            while (enrollments.read(row)) {
                const auto id = readAssessmentId(row);
                if (!snapshot.students.contains(id.student_id) || !snapshot.rubrics.contains(id.rubric_id)
                    || !snapshot.assessments.emplace(id, AssessmentState{id, {}}).second) {
                    throw std::runtime_error("Invalid enrollment in CSV snapshot");
                }
            }

            CsvReader evaluations(directory / "evaluations.csv", {"student_id", "rubric_id", "criterion_id", "score"});
            while (evaluations.read(row)) {
                const auto id = readAssessmentId(row);
                const auto assessment = snapshot.assessments.find(id);
                const CriterionId criterion_id{parseNumber<std::uint64_t>(row[2])};
                if (assessment == snapshot.assessments.end()
                    || !assessment->second.evaluations.try_emplace(criterion_id, parseNumber<double>(row[3])).second) {
                    throw std::runtime_error("Invalid evaluation in CSV snapshot");
                }
            }
            for (const auto& [id, assessment] : snapshot.assessments) {
                StudentAssessment validated{snapshot.rubrics.at(id.rubric_id).rubric, assessment};
            }
        }

        void writeSnapshot(const fs::path& directory, const Snapshot& snapshot) {
            CsvWriter counters(directory / "counters.csv");
            counters.write({"last_student_id", "last_rubric_id"});
            counters.write({std::to_string(snapshot.last_student_id), std::to_string(snapshot.last_rubric_id)});
            counters.close();

            CsvWriter students(directory / "students.csv");
            students.write({"student_id", "name"});
            for (const auto& [id, student] : snapshot.students) {
                students.write({std::to_string(id.value), student.getName().getValue()});
            }
            students.close();

            CsvWriter policies(directory / "policies.csv");
            policies.write({"rubric_id", "fraction", "scale", "minimum", "rounding"});
            CsvWriter rubrics(directory / "rubrics.csv");
            CsvWriter criteria(directory / "criteria.csv");
            rubrics.write({"rubric_id", "name", "maximum", "last_criterion_id"});
            criteria.write({"rubric_id", "criterion_id", "name", "maximum", "weight"});
            for (const auto& [id, stored] : snapshot.rubrics) {
                const auto rubric_id = std::to_string(id.value);
                rubrics.write({rubric_id, stored.rubric.getName().getValue(),
                    formatScore(stored.rubric.gradingScale().maximum().getValue()), std::to_string(stored.last_criterion_id)});
                const auto fraction = FractionStrategyCodec{}.encode(stored.rubric.fractionStrategy());
                const auto scale = GradingScaleCodec{}.encode(stored.rubric.gradingScale());
                policies.write({rubric_id, fraction.method, scale.method,
                    scale.minimum ? formatScore(*scale.minimum) : "", scale.rounding.value_or("")});
                for (const auto& criterion : stored.rubric.getCriteria()) {
                    const auto weight = fraction.weights.find(criterion.getId().value);
                    criteria.write({rubric_id, std::to_string(criterion.getId().value), criterion.getName().getValue(),
                        formatScore(criterion.getMaxScore().getValue()), weight != fraction.weights.end() ? formatScore(weight->second) : ""});
                }
            }
            policies.close();
            rubrics.close();
            criteria.close();

            CsvWriter enrollments(directory / "enrollments.csv");
            CsvWriter evaluations(directory / "evaluations.csv");
            enrollments.write({"student_id", "rubric_id"});
            evaluations.write({"student_id", "rubric_id", "criterion_id", "score"});
            for (const auto& [id, assessment] : snapshot.assessments) {
                const auto student_id = std::to_string(id.student_id.value);
                const auto rubric_id = std::to_string(id.rubric_id.value);
                enrollments.write({student_id, rubric_id});
                for (const auto& [criterion_id, score] : assessment.evaluations) {
                    evaluations.write({student_id, rubric_id, std::to_string(criterion_id.value), formatScore(score.getValue())});
                }
            }
            enrollments.close();
            evaluations.close();
        }

        void discardSnapshot(const fs::path& snapshot) noexcept {
            if (!snapshot.empty()) {
                std::error_code ignored;
                try {
                    fs::remove_all(snapshot, ignored);
                } catch (...) {
                    // A cleanup error cannot change the published snapshot.
                }
            }
        }
    }

    SnapshotStore::SnapshotStore(const std::filesystem::path& directory) : m_directory(directory) {
        fs::create_directories(m_directory);
        m_lock = ::open((m_directory / "store.lock").c_str(), O_CREAT | O_RDWR | O_CLOEXEC, 0600);
        if (m_lock == -1) {
            throw std::system_error(errno, std::generic_category(), "Cannot open CSV store lock");
        }
        try {
            lockStore(m_lock);
            m_current = readCurrent(m_directory);
        } catch (...) {
            close();
            throw;
        }
    }

    SnapshotStore::~SnapshotStore() {
        close();
    }

    void SnapshotStore::close() noexcept {
        if (m_lock != -1) {
            ::close(m_lock);
            m_lock = -1;
        }
    }

    Snapshot SnapshotStore::read() const {
        Snapshot snapshot;
        if (m_current.empty()) {
            return snapshot;
        }

        CsvReader counters(m_current / "counters.csv", {"last_student_id", "last_rubric_id"});
        CsvRow row;
        if (!counters.read(row)) {
            throw std::runtime_error("Missing counters in CSV snapshot");
        }
        snapshot.last_student_id = parseNumber<std::uint64_t>(row[0]);
        snapshot.last_rubric_id = parseNumber<std::uint64_t>(row[1]);
        if (counters.read(row)) {
            throw std::runtime_error("Duplicate counters in CSV snapshot");
        }

        readStudents(m_current, snapshot);
        readRubrics(m_current, snapshot);
        readAssessments(m_current, snapshot);
        return snapshot;
    }

    void SnapshotStore::publish(const Snapshot& snapshot) const {
        auto temporary_name = (m_directory / "snapshot-XXXXXX").string();
        if (::mkdtemp(temporary_name.data()) == nullptr) {
            throw std::system_error(errno, std::generic_category(), "Cannot stage new CSV snapshot");
        }
        const fs::path staged(temporary_name);
        try {
            writeSnapshot(staged, snapshot);
            const auto pointer = staged / "current.tmp";
            std::ofstream output;
            output.exceptions(std::ios::failbit | std::ios::badbit);
            output.open(pointer, std::ios::binary);
            output << staged.filename().string() << '\n';
            output.close();

            // All files are closed before replacing the sole published pointer.
            fs::rename(pointer, m_directory / "CURRENT");
        } catch (...) {
            discardSnapshot(staged);
            throw;
        }
        discardSnapshot(m_current);
    }
}
