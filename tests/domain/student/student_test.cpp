#include <gtest/gtest.h>

#include "student/student.hpp"

namespace pos::domain::test {
    namespace {
        TEST(StudentTest, RenamePreservesIdentity) {
            const StudentId id{17};
            Student student{id, Name{"Ada Byron"}};

            student.rename(Name{"Ada Lovelace"});

            EXPECT_EQ(student.getId(), id);
            EXPECT_EQ(student.getName().getValue(), "Ada Lovelace");
        }

        TEST(StudentTest, StudentsWithTheSameNameHaveDistinctIdentities) {
            const Name name{"Alex"};
            const Student first{StudentId{17}, name};
            const Student second{StudentId{18}, name};

            EXPECT_EQ(first.getName().getValue(), second.getName().getValue());
            EXPECT_NE(first.getId(), second.getId());
        }
    }
}
