#include "sqlite_rubric_repository.hpp"

#include "sqlite_ids.hpp"

#include <algorithm>
#include "../calculation_codec.hpp"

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
        auto query = m_connection.prepare("SELECT name, maximum, fraction_method, scale_method, minimum, rounding FROM rubrics WHERE id = ?1");
        query.bindText(1, encodeId(id.value));
        if (!query.next()) {
            return std::nullopt;
        }
        return readRubric(id, query.text(0), query.real(1), query.text(2), query.text(3),
            query.isNull(4) ? std::nullopt : std::optional{query.real(4)},
            query.isNull(5) ? std::nullopt : std::optional{query.text(5)});
    }

    std::vector<Rubric> SqliteRubricRepository::findAll() const {
        auto query = m_connection.prepare("SELECT id, name, maximum, fraction_method, scale_method, minimum, rounding FROM rubrics ORDER BY id");
        std::vector<Rubric> rubrics;
        while (query.next()) {
            const RubricId id{decodeId(query.text(0))};
            rubrics.push_back(readRubric(id, query.text(1), query.real(2), query.text(3), query.text(4),
                query.isNull(5) ? std::nullopt : std::optional{query.real(5)},
                query.isNull(6) ? std::nullopt : std::optional{query.text(6)}));
        }
        return rubrics;
    }

    std::vector<Criterion> SqliteRubricRepository::readCriteria(RubricId rubric_id) const {
        auto query = m_connection.prepare(
            "SELECT id, name, maximum FROM criteria WHERE rubric_id = ?1 ORDER BY id");
        query.bindText(1, encodeId(rubric_id.value));
        std::vector<Criterion> criteria;
        while (query.next()) {
            criteria.emplace_back(CriterionId{decodeId(query.text(0))}, Name{query.text(1)},
                MaxCriterionScore{query.real(2)});
        }
        return criteria;
    }

    Rubric SqliteRubricRepository::readRubric(RubricId id, const std::string& name, double maximum,
        const std::string& fraction, const std::string& scale, std::optional<double> minimum,
        std::optional<std::string> rounding) const {
        FractionRecord settings{fraction, {}};
        auto query = m_connection.prepare("SELECT id, weight FROM criteria WHERE rubric_id = ?1");
        query.bindText(1, encodeId(id.value));
        while (query.next()) {
            if (!query.isNull(1)) settings.weights.emplace(decodeId(query.text(0)), query.real(1));
        }
        if (scale != "continuous" && !rounding) throw std::runtime_error("Missing persisted rounding mode");
        return Rubric{RubricState{id, Name{name}, readCriteria(id), FractionStrategyCodec{}.decode(settings),
            GradingScaleCodec{}.decode(ScaleRecord{scale, maximum, minimum, rounding})}};
    }

    namespace {
        void bindPolicy(Statement& statement, const RubricState& state, int first) {
            const auto fraction = FractionStrategyCodec{}.encode(state.fractionStrategy.get());
            const auto scale = GradingScaleCodec{}.encode(state.gradingScale.get());
            statement.bindText(first, fraction.method);
            statement.bindText(first + 1, scale.method);
            if (scale.minimum) statement.bindReal(first + 2, *scale.minimum);
            else statement.bindNull(first + 2);
            if (scale.rounding) statement.bindText(first + 3, *scale.rounding);
            else statement.bindNull(first + 3);
        }
    }

    void SqliteRubricRepository::saveCriteria(const RubricState& rubric) {
        if (rubric.criteria.empty()) {
            return;
        }

        const auto fraction = FractionStrategyCodec{}.encode(rubric.fractionStrategy.get());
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
            const auto weight = fraction.weights.find(criterion.getId().value);
            if (weight != fraction.weights.end()) upsert.bindReal(5, weight->second);
            else upsert.bindNull(5);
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
                "INSERT INTO rubrics (id, name, maximum, last_criterion_id, fraction_method, scale_method, minimum, rounding) VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8)");
            insert.bindText(1, encodeId(state.id.value));
            insert.bindText(2, state.name.getValue());
            insert.bindReal(3, state.gradingScale.get().maximum().getValue());
            insert.bindText(4, encodeId(0));
            bindPolicy(insert, state, 5);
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
            auto update = m_connection.prepare("UPDATE rubrics SET name = ?2, maximum = ?3, fraction_method = ?4, scale_method = ?5, minimum = ?6, rounding = ?7 WHERE id = ?1");
            update.bindText(1, rubric_id);
            update.bindText(2, state.name.getValue());
            update.bindReal(3, state.gradingScale.get().maximum().getValue());
            bindPolicy(update, state, 4);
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
