#include "criterion_commands.hpp"

#include "../format_score.hpp"
#include "cli_options.hpp"

#include <iomanip>
#include <ostream>

namespace pos::infrastructure::cli {
    void CriterionCommands::registerWith(CLI::App& root, std::ostream& out) {
        auto& group = addGroup(root, "criterion", "Manage the criteria in a rubric");

        auto& add = *group.add_subcommand("add", "Add a criterion to a rubric");
        addIdOption(add, "--rubric", m_add_request.rubric_id, "Rubric ID");
        add.add_option("--name", m_add_request.name, "Criterion name")->required();
        addNumberOption(add, "--max", m_add_request.max_criterion_score, "Maximum criterion score");
        addOptionalNumberOption(add, "--weight", m_add_request.weight, "Relative weight");
        add.callback([this, &out] {
            const auto result = m_add.execute(m_add_request);
            out << "Added criterion " << result.criterion_id << " to rubric " << m_add_request.rubric_id << '\n';
        });

        auto& list = *group.add_subcommand("list", "List a rubric's criteria");
        addIdOption(list, "--rubric", m_list_request.rubric_id, "Rubric ID");
        list.callback([this, &out] {
            const auto result = m_list.execute(m_list_request);
            if (result.criteria.empty()) {
                out << "No criteria.\n";
            }
            for (const auto& criterion : result.criteria) {
                out << criterion.criterion_id << '\t' << std::quoted(criterion.name)
                    << "\tmax " << formatScore(criterion.max_criterion_score)
                    << "\tweight " << (criterion.weight ? formatScore(*criterion.weight) : "n/a (equal average)") << '\n';
            }
        });

        auto& rename = *group.add_subcommand("rename", "Rename a criterion");
        addIdOption(rename, "--rubric", m_rename_request.rubric_id, "Rubric ID");
        addIdOption(rename, "--criterion", m_rename_request.criterion_id, "Criterion ID within the rubric");
        rename.add_option("--name", m_rename_request.new_name, "New criterion name")->required();
        rename.callback([this, &out] {
            m_rename.execute(m_rename_request);
            out << "Renamed criterion " << m_rename_request.criterion_id << '\n';
        });

        auto& configure = *group.add_subcommand("configure", "Set a criterion's maximum and weight together");
        addIdOption(configure, "--rubric", m_configure_request.rubric_id, "Rubric ID");
        addIdOption(configure, "--criterion", m_configure_request.criterion_id, "Criterion ID within the rubric");
        addNumberOption(configure, "--max", m_configure_request.new_max_criterion_score, "New maximum score");
        addOptionalNumberOption(configure, "--weight", m_configure_request.new_weight, "New relative weight");
        configure.callback([this, &out] {
            m_configure.execute(m_configure_request);
            out << "Updated settings for criterion " << m_configure_request.criterion_id << '\n';
        });

        auto& remove = *group.add_subcommand("remove", "Remove a criterion without recorded evaluations");
        addIdOption(remove, "--rubric", m_remove_request.rubric_id, "Rubric ID");
        addIdOption(remove, "--criterion", m_remove_request.criterion_id, "Criterion ID within the rubric");
        remove.callback([this, &out] {
            m_remove.execute(m_remove_request);
            out << "Removed criterion " << m_remove_request.criterion_id << '\n';
        });
    }
}
