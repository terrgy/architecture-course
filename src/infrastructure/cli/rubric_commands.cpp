#include "rubric_commands.hpp"

#include "../format_score.hpp"
#include "cli_options.hpp"

#include <iomanip>
#include <ostream>

namespace pos::infrastructure::cli {
    void RubricCommands::registerWith(CLI::App& root, std::ostream& out) {
        auto& group = addGroup(root, "rubric", "Manage rubrics");

        auto& add = *group.add_subcommand("add", "Add a rubric");
        add.add_option("--name", m_add_request.name, "Rubric name")->required();
        addNumberOption(add, "--max", m_add_request.max_total_score, "Maximum total score");
        add.callback([this, &out] {
            const auto result = m_add.execute(m_add_request);
            out << "Added rubric " << result.rubric_id << '\n';
        });

        auto& list = *group.add_subcommand("list", "List rubrics");
        list.callback([this, &out] {
            const auto result = m_list.execute();
            if (result.rubrics.empty()) {
                out << "No rubrics.\n";
            }
            for (const auto& rubric : result.rubrics) {
                out << rubric.rubric_id << '\t' << std::quoted(rubric.name)
                    << "\tmax " << formatScore(rubric.max_total_score) << '\n';
            }
        });

        auto& rename = *group.add_subcommand("rename", "Rename a rubric");
        addIdOption(rename, "--rubric", m_rename_request.rubric_id, "Rubric ID");
        rename.add_option("--name", m_rename_request.new_name, "New rubric name")->required();
        rename.callback([this, &out] {
            m_rename.execute(m_rename_request);
            out << "Renamed rubric " << m_rename_request.rubric_id << '\n';
        });

        auto& set_max = *group.add_subcommand("set-max", "Change a rubric's maximum total score");
        addIdOption(set_max, "--rubric", m_set_max_request.rubric_id, "Rubric ID");
        addNumberOption(set_max, "--max", m_set_max_request.new_max_score, "New maximum total score");
        set_max.callback([this, &out] {
            m_set_max.execute(m_set_max_request);
            out << "Updated maximum for rubric " << m_set_max_request.rubric_id << '\n';
        });

        auto& remove = *group.add_subcommand("remove", "Remove a rubric without recorded grades");
        addIdOption(remove, "--rubric", m_remove_request.rubric_id, "Rubric ID");
        remove.callback([this, &out] {
            m_remove.execute(m_remove_request);
            out << "Removed rubric " << m_remove_request.rubric_id << '\n';
        });
    }
}
