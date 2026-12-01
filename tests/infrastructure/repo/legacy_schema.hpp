#pragma once

// Version 1 fixture: intentionally independent of the current production schema.
namespace pos::infrastructure::repo::test {
    inline constexpr auto legacy_schema = R"sql(
            CREATE TABLE id_counters (
                kind TEXT PRIMARY KEY NOT NULL,
                last_id TEXT NOT NULL
            );
            INSERT INTO id_counters (kind, last_id) VALUES
                ('student', '00000000000000000000'), ('rubric', '00000000000000000000');

            CREATE TABLE students (
                id TEXT PRIMARY KEY NOT NULL,
                name TEXT NOT NULL
            );
            CREATE TABLE rubrics (
                id TEXT PRIMARY KEY NOT NULL,
                name TEXT NOT NULL,
                maximum REAL NOT NULL,
                last_criterion_id TEXT NOT NULL
            );
            CREATE TABLE criteria (
                rubric_id TEXT NOT NULL REFERENCES rubrics(id) ON DELETE CASCADE,
                id TEXT NOT NULL,
                name TEXT NOT NULL,
                maximum REAL NOT NULL,
                weight REAL NOT NULL,
                PRIMARY KEY (rubric_id, id)
            );
            CREATE TABLE enrollments (
                student_id TEXT NOT NULL REFERENCES students(id),
                rubric_id TEXT NOT NULL REFERENCES rubrics(id),
                PRIMARY KEY (student_id, rubric_id)
            );
            CREATE TABLE evaluations (
                student_id TEXT NOT NULL,
                rubric_id TEXT NOT NULL,
                criterion_id TEXT NOT NULL,
                score REAL NOT NULL,
                PRIMARY KEY (student_id, rubric_id, criterion_id),
                FOREIGN KEY (student_id, rubric_id) REFERENCES enrollments(student_id, rubric_id),
                FOREIGN KEY (rubric_id, criterion_id) REFERENCES criteria(rubric_id, id)
            );
            CREATE INDEX enrollments_by_rubric ON enrollments(rubric_id, student_id);
            CREATE INDEX evaluations_by_criterion ON evaluations(rubric_id, criterion_id);

            PRAGMA application_id = 0x504f5300;
            PRAGMA user_version = 1;
        )sql";
}
