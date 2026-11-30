#pragma once

#include "rubric/add_criterion.hpp"
#include "rubric/change_criterion_settings.hpp"
#include "rubric/list_rubric_criteria.hpp"
#include "rubric/remove_criterion.hpp"
#include "rubric/rename_criterion.hpp"

#include <iosfwd>

namespace CLI { class App; }

namespace pos::infrastructure::cli {
    class CriterionCommands {
    public:
        CriterionCommands(application::rubric::AddCriterion add,
                          application::rubric::ListRubricCriteria list,
                          application::rubric::RenameCriterion rename,
                          application::rubric::ChangeCriterionSettings configure,
                          application::rubric::RemoveCriterion remove)
            : m_add(add), m_list(list), m_rename(rename), m_configure(configure), m_remove(remove) {}

        void registerWith(CLI::App& root, std::ostream& out);

    private:
        application::rubric::AddCriterion m_add;
        application::rubric::ListRubricCriteria m_list;
        application::rubric::RenameCriterion m_rename;
        application::rubric::ChangeCriterionSettings m_configure;
        application::rubric::RemoveCriterion m_remove;
        application::rubric::AddCriterionRequest m_add_request{};
        application::rubric::ListRubricCriteriaRequest m_list_request{};
        application::rubric::RenameCriterionRequest m_rename_request{};
        application::rubric::ChangeCriterionSettingsRequest m_configure_request{};
        application::rubric::RemoveCriterionRequest m_remove_request{};
    };
}
