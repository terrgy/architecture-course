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
        add.add_option("--fraction", m_add_request.fraction_method, "weighted (default) or equal");
        add.add_option("--scale", m_add_request.scale_method, "continuous (default), rounded or integer");
        addOptionalNumberOption(add, "--min", m_add_request.minimum, "Minimum mark (integer scale only)");
        add.add_option("--rounding", m_add_request.rounding, "floor, ceil or nearest (default for integer scales)");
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
                    << "\tmax " << formatScore(rubric.max_total_score)
                    << "\tfraction " << rubric.fraction.method << "\tscale " << rubric.scale.method;
                if (rubric.scale.minimum) out << "\tmin " << formatScore(*rubric.scale.minimum);
                if (rubric.scale.rounding) out << "\trounding " << *rubric.scale.rounding;
                out << '\n';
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

        auto& configure = *group.add_subcommand("configure", "Change the fraction method and/or total scale");
        addIdOption(configure, "--rubric", m_configure_id, "Rubric ID");
        configure.add_option("--fraction", m_fraction_method, "weighted or equal; replaces the complete weight set");
        configure.add_option("--weight", m_weights, "Criterion weight as ID:VALUE; repeat for every criterion");
        configure.add_option("--scale", m_scale_method, "continuous, rounded or integer; requires --max");
        addOptionalNumberOption(configure, "--max", m_maximum, "Maximum total score");
        addOptionalNumberOption(configure, "--min", m_minimum, "Minimum mark (integer scale only)");
        configure.add_option("--rounding", m_rounding, "floor, ceil or nearest (default for integer scales)");
        configure.callback([this, &out] {
            application::rubric::ConfigureRubricCalculationRequest request{m_configure_id, {}, {}};
            if (!m_fraction_method.empty()) {
                request.fraction = application::rubric::FractionSettings{m_fraction_method, {}};
                for (const auto& entry : m_weights) {
                    const auto colon = entry.find(':');
                    if (colon == std::string::npos) throw std::invalid_argument("Weight must be ID:VALUE");
                    std::uint64_t id;
                    double weight;
                    const auto id_result = std::from_chars(entry.data(), entry.data() + colon, id);
                    const auto weight_result = std::from_chars(entry.data() + colon + 1, entry.data() + entry.size(), weight);
                    if (id_result.ec != std::errc{} || id_result.ptr != entry.data() + colon
                        || weight_result.ec != std::errc{} || weight_result.ptr != entry.data() + entry.size())
                        throw std::invalid_argument("Weight must be ID:VALUE with a numeric weight");
                    request.fraction->weights.push_back({id, weight});
                }
            } else if (!m_weights.empty()) throw std::invalid_argument("--weight requires --fraction weighted");
            if (!m_scale_method.empty()) {
                if (!m_maximum) throw std::invalid_argument("--scale requires --max");
                request.scale = application::rubric::ScaleSettings{m_scale_method, *m_maximum, m_minimum, m_rounding};
            } else if (m_maximum || m_minimum || m_rounding) throw std::invalid_argument("Scale options require --scale");
            m_configure.execute(request);
            out << "Updated calculation for rubric " << m_configure_id << '\n';
        });

        auto& remove = *group.add_subcommand("remove", "Remove a rubric without recorded evaluations");
        addIdOption(remove, "--rubric", m_remove_request.rubric_id, "Rubric ID");
        remove.callback([this, &out] {
            m_remove.execute(m_remove_request);
            out << "Removed rubric " << m_remove_request.rubric_id << '\n';
        });
    }
}
