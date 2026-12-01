#pragma once

#include "rubric/add_rubric.hpp"
#include "rubric/configure_rubric_calculation.hpp"
#include "rubric/change_rubric_settings.hpp"
#include "rubric/list_rubrics.hpp"
#include "rubric/remove_rubric.hpp"
#include "rubric/rename_rubric.hpp"

#include <iosfwd>

namespace CLI { class App; }

namespace pos::infrastructure::cli {
    class RubricCommands {
    public:
        RubricCommands(application::rubric::AddRubric add,
                       application::rubric::ListRubrics list,
                       application::rubric::RenameRubric rename,
                       application::rubric::ChangeRubricSettings set_max,
                       application::rubric::RemoveRubric remove,
                       application::rubric::ConfigureRubricCalculation configure)
            : m_configure(configure), m_add(add), m_list(list), m_rename(rename), m_set_max(set_max), m_remove(remove) {}

        void registerWith(CLI::App& root, std::ostream& out);

    private:
        application::rubric::ConfigureRubricCalculation m_configure;
        std::uint64_t m_configure_id{};
        std::string m_fraction_method;
        std::string m_scale_method;
        std::vector<std::string> m_weights;
        std::optional<double> m_maximum;
        std::optional<double> m_minimum;
        std::optional<std::string> m_rounding;
        application::rubric::AddRubric m_add;
        application::rubric::ListRubrics m_list;
        application::rubric::RenameRubric m_rename;
        application::rubric::ChangeRubricSettings m_set_max;
        application::rubric::RemoveRubric m_remove;
        application::rubric::AddRubricRequest m_add_request{};
        application::rubric::RenameRubricRequest m_rename_request{};
        application::rubric::ChangeRubricSettingsRequest m_set_max_request{};
        application::rubric::RemoveRubricRequest m_remove_request{};
    };
}
