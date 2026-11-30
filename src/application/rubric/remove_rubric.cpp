#include "remove_rubric.hpp"
#include "../../domain/rubric/rubric_lifecycle_service.hpp"

namespace pos::application::rubric {
    void RemoveRubric::execute(RemoveRubricRequest request) {
        const auto transaction = m_transactions.begin();

        domain::RubricLifecycleService service{
            transaction->rubrics(), transaction->assessments()
        };
        service.removeRubric(domain::RubricId(request.rubric_id));

        transaction->commit();
    }
}