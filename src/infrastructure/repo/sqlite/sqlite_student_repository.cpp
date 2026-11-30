#include "sqlite_student_repository.hpp"

#include "sqlite_ids.hpp"

namespace pos::infrastructure::repo::sqlite {
    using namespace domain;

    SqliteStudentRepository::SqliteStudentRepository(Connection& connection) : m_connection(connection) {}

    StudentId SqliteStudentRepository::nextId() {
        return StudentId{reserveId(m_connection, "student")};
    }

    bool SqliteStudentRepository::exists(StudentId id) const {
        auto query = m_connection.prepare("SELECT 1 FROM students WHERE id = ?1");
        query.bindText(1, encodeId(id.value));
        return query.next();
    }

    std::optional<Student> SqliteStudentRepository::findById(StudentId id) const {
        auto query = m_connection.prepare("SELECT name FROM students WHERE id = ?1");
        query.bindText(1, encodeId(id.value));
        if (!query.next()) {
            return std::nullopt;
        }
        return Student{id, Name{query.text(0)}};
    }

    std::vector<Student> SqliteStudentRepository::findAll() const {
        auto query = m_connection.prepare("SELECT id, name FROM students ORDER BY id");
        std::vector<Student> students;
        while (query.next()) {
            students.emplace_back(StudentId{decodeId(query.text(0))}, Name{query.text(1)});
        }
        return students;
    }

    std::map<StudentId, Student> SqliteStudentRepository::findAllByIds(const std::vector<StudentId>& ids) const {
        auto query = m_connection.prepare("SELECT name FROM students WHERE id = ?1");
        std::map<StudentId, Student> students;
        for (const auto id : ids) {
            query.bindText(1, encodeId(id.value));
            if (query.next()) {
                students.try_emplace(id, id, Name{query.text(0)});
            }
            query.reset();
        }
        return students;
    }

    void SqliteStudentRepository::add(const Student& student) {
        m_connection.writeAtomically([&] {
            const auto id = student.getId().value;
            auto insert = m_connection.prepare("INSERT INTO students (id, name) VALUES (?1, ?2)");
            insert.bindText(1, encodeId(id));
            insert.bindText(2, student.getName().getValue());
            insert.execute();
            advanceCounter(m_connection, "student", id);
        });
    }

    void SqliteStudentRepository::remove(StudentId id) {
        auto erase = m_connection.prepare("DELETE FROM students WHERE id = ?1");
        erase.bindText(1, encodeId(id.value));
        erase.execute();
    }

    void SqliteStudentRepository::update(const Student& student) {
        auto update = m_connection.prepare("UPDATE students SET name = ?2 WHERE id = ?1");
        update.bindText(1, encodeId(student.getId().value));
        update.bindText(2, student.getName().getValue());
        update.execute();
        if (m_connection.changes() != 1) {
            throw std::out_of_range("Cannot update a missing student");
        }
    }
}
