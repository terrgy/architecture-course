#pragma once

#include "student_assessment/cancel_evaluation.hpp"
#include "student_assessment/correct_evaluation.hpp"
#include "student_assessment/list_student_evaluations_in_rubric.hpp"
#include "student_assessment/record_evaluation.hpp"

#include <iosfwd>

namespace CLI { class App; }

namespace pos::infrastructure::cli {
    class EvaluationCommands {
    public:
        EvaluationCommands(application::student_assessment::RecordEvaluation record,
                           application::student_assessment::ListStudentEvaluationsInRubric list,
                           application::student_assessment::CorrectEvaluation correct,
                           application::student_assessment::CancelEvaluation cancel)
            : m_record(record), m_list(list), m_correct(correct), m_cancel(cancel) {}

        void registerWith(CLI::App& root, std::ostream& out);

    private:
        application::student_assessment::RecordEvaluation m_record;
        application::student_assessment::ListStudentEvaluationsInRubric m_list;
        application::student_assessment::CorrectEvaluation m_correct;
        application::student_assessment::CancelEvaluation m_cancel;
        application::student_assessment::RecordEvaluationRequest m_record_request{};
        application::student_assessment::ListStudentEvaluationsInRubricRequest m_list_request{};
        application::student_assessment::CorrectEvaluationRequest m_correct_request{};
        application::student_assessment::CancelEvaluationRequest m_cancel_request{};
    };
}
