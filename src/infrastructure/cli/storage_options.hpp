#pragma once

#include <optional>
#include <string>

namespace pos::infrastructure::cli {
    struct StorageOptions {
        std::string database = "db.sqlite3";
        std::optional<std::string> csv_directory;
    };
}
