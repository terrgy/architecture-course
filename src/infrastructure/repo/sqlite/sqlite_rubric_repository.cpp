#include "sqlite_rubric_repository.hpp"

#include "sqlite_ids.hpp"

#include <algorithm>

namespace pos::infrastructure::repo::sqlite {
    using namespace domain;

    SqliteRubricRepository::SqliteRubricRepository(Connection& connection) : m_connection(connection) {}

    RubricId SqliteRubricRepository::nextId() {
        return RubricId{reserveId(m_connection, "rubric")};
    }

    CriterionId SqliteRubricRepository::nextCriterionId(RubricId rubric_id) {
        const auto key = encodeId(rubric_id.value);
        auto query = m_connection.prepare("SELECT last_criterion_id FROM rubrics WHERE id = ?1");
        query.bindText(1, key);
        if (!query.next()) {
            throw std::out_of_range("Cannot allocate a criterion ID for a missing rubric");
        }
        const auto id = nextIdAfter(decodeId(query.text(0)));
        auto update = m_connection.prepare("UPDATE rubrics SET last_criterion_id = ?2 WHERE id = ?1");
        update.bindText(1, key);
        update.bindText(2, encodeId(id));
        update.execute();
        return CriterionId{id};
    }

    bool SqliteRubricRepository::exists(RubricId id) const {
        auto query = m_connection.prepare("SELECT 1 FROM rubrics WHERE id = ?1");
        query.bindText(1, encodeId(id.value));
        return query.next();
    }

    std::optional<Rubric> SqliteRubricRepository::findById(RubricId id) const {
        auto query = m_connection.prepare("SELECT name, maximum FROM rubrics WHERE id = ?1");
        query.bindText(1, encodeId(id.value));
        if (!query.next()) {
            return std::nullopt;
        }
        return Rubric{RubricState{id, Name{query.text(0)}, MaxTotalScore{query.real(1)}, readCriteria(id)}};
    }

    std::vector<Rubric> SqliteRubricRepository::findAll() const {
        auto query = m_connection.prepare("SELECT id, name, maximum FROM rubrics ORDER BY id");
        std::vector<Rubric> rubrics;
        while (query.next()) {
            const RubricId id{decodeId(query.text(0))};
            rubrics.emplace_back(RubricState{id, Name{query.text(1)}, MaxTotalScore{query.real(2)}, readCriteria(id)});
        }
        return rubrics;
    }

    std::vector<Criterion> SqliteRubricRepository::readCriteria(RubricId rubric_id) const {
        auto query = m_connection.prepare(
            "SELECT id, name, maximum, weight FROM criteria WHERE rubric_id = ?1 ORDER BY id");
        query.bindText(1, encodeId(rubric_id.value));
        std::vector<Criterion> criteria;
        while (query.next()) {
            criteria.emplace_back(CriterionId{decodeId(query.text(0))}, Name{query.text(1)},
                MaxCriterionScore{query.real(2)}, CriterionWeight{query.real(3)});
        }
        return criteria;
    }

    void SqliteRubricRepository::saveCriteria(const RubricState& rubric) {
        if (rubric.criteria.empty()) {
            return;
        }

        auto upsert = m_connection.prepare(R"sql(
            INSERT INTO criteria (rubric_id, id, name, maximum, weight) VALUES (?1, ?2, ?3, ?4, ?5)
            ON CONFLICT (rubric_id, id) DO UPDATE SET
                name = excluded.name, maximum = excluded.maximum, weight = excluded.weight
        )sql");
        const auto rubric_id = encodeId(rubric.id.value);
        std::uint64_t last_criterion_id = 0;
        upsert.bindText(1, rubric_id);
        for (const auto& criterion : rubric.criteria) {
            upsert.bindText(2, encodeId(criterion.getId().value));
            upsert.bindText(3, criterion.getName().getValue());
            upsert.bindReal(4, criterion.getMaxScore().getValue());
            upsert.bindReal(5, criterion.getWeight().getValue());
            upsert.execute();
            upsert.reset();
            last_criterion_id = std::max(last_criterion_id, criterion.getId().value);
        }

        auto update = m_connection.prepare(
            "UPDATE rubrics SET last_criterion_id = max(last_criterion_id, ?2) WHERE id = ?1");
        update.bindText(1, rubric_id);
        update.bindText(2, encodeId(last_criterion_id));
        update.execute();
    }

    void SqliteRubricRepository::add(const Rubric& rubric) {
        const auto state = rubric.getState();
        m_connection.writeAtomically([&] {
            auto insert = m_connection.prepare(
                "INSERT INTO rubrics (id, name, maximum, last_criterion_id) VALUES (?1, ?2, ?3, ?4)");
            insert.bindText(1, encodeId(state.id.value));
            insert.bindText(2, state.name.getValue());
            insert.bindReal(3, state.max_total_score.getValue());
            insert.bindText(4, encodeId(0));
            insert.execute();
            saveCriteria(state);
            advanceCounter(m_connection, "rubric", state.id.value);
        });
    }

    void SqliteRubricRepository::remove(RubricId id) {
        auto erase = m_connection.prepare("DELETE FROM rubrics WHERE id = ?1");
        erase.bindText(1, encodeId(id.value));
        erase.execute();
    }

    void SqliteRubricRepository::update(const Rubric& rubric) {
        const auto state = rubric.getState();
        const auto rubric_id = encodeId(state.id.value);
        m_connection.writeAtomically([&] {
            auto update = m_connection.prepare("UPDATE rubrics SET name = ?2, maximum = ?3 WHERE id = ?1");
            update.bindText(1, rubric_id);
            update.bindText(2, state.name.getValue());
            update.bindReal(3, state.max_total_score.getValue());
            update.execute();
            if (m_connection.changes() != 1) {
                throw std::out_of_range("Cannot update a missing rubric");
            }

            auto erase = m_connection.prepare("DELETE FROM criteria WHERE rubric_id = ?1 AND id = ?2");
            erase.bindText(1, rubric_id);
            for (const auto& previous : readCriteria(state.id)) {
                if (!rubric.findCriterion(previous.getId())) {
                    erase.bindText(2, encodeId(previous.getId().value));
                    erase.execute();
                    erase.reset();
                }
            }
            saveCriteria(state);
        });
    }
}
