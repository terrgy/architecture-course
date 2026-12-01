#include "evaluation_commands.hpp"

#include "../format_score.hpp"
#include "cli_options.hpp"

#include <iomanip>
#include <ostream>

namespace pos::infrastructure::cli {
    void EvaluationCommands::registerWith(CLI::App& root, std::ostream& out) {
        auto& group = addGroup(root, "evaluation", "Manage evaluations for enrolled students");

        auto& record = *group.add_subcommand("record", "Record an evaluation for a criterion");
        addIdOption(record, "--student", m_record_request.student_id, "Student ID");
        addIdOption(record, "--rubric", m_record_request.rubric_id, "Rubric ID");
        addIdOption(record, "--criterion", m_record_request.criterion_id, "Criterion ID within the rubric");
        addNumberOption(record, "--score", m_record_request.score, "Score");
        record.callback([this, &out] {
            m_record.execute(m_record_request);
            out << "Evaluation recorded.\n";
        });

        auto& list = *group.add_subcommand("list", "List a student's evaluations by criterion");
        addIdOption(list, "--student", m_list_request.student_id, "Student ID");
        addIdOption(list, "--rubric", m_list_request.rubric_id, "Rubric ID");
        list.callback([this, &out] {
            const auto result = m_list.execute(m_list_request);
            if (result.evaluations.empty()) {
                out << "No criteria.\n";
            }
            for (const auto& evaluation : result.evaluations) {
                out << evaluation.criterion_id << '\t' << std::quoted(evaluation.criterion_name) << '\t';
                if (evaluation.score) {
                    out << formatScore(*evaluation.score) << " / " << formatScore(evaluation.max_criterion_score) << '\n';
                } else {
                    out << "No evaluation (max " << formatScore(evaluation.max_criterion_score) << ")\n";
                }
            }
        });

        auto& correct = *group.add_subcommand("correct", "Correct a recorded evaluation");
        addIdOption(correct, "--student", m_correct_request.student_id, "Student ID");
        addIdOption(correct, "--rubric", m_correct_request.rubric_id, "Rubric ID");
        addIdOption(correct, "--criterion", m_correct_request.criterion_id, "Criterion ID within the rubric");
        addNumberOption(correct, "--score", m_correct_request.score, "New score");
        correct.callback([this, &out] {
            m_correct.execute(m_correct_request);
            out << "Evaluation corrected.\n";
        });

        auto& cancel = *group.add_subcommand("cancel", "Cancel a recorded evaluation");
        addIdOption(cancel, "--student", m_cancel_request.student_id, "Student ID");
        addIdOption(cancel, "--rubric", m_cancel_request.rubric_id, "Rubric ID");
        addIdOption(cancel, "--criterion", m_cancel_request.criterion_id, "Criterion ID within the rubric");
        cancel.callback([this, &out] {
            m_cancel.execute(m_cancel_request);
            out << "Evaluation canceled.\n";
        });
    }
}
