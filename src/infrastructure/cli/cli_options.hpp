#pragma once

#include <CLI/CLI.hpp>
#include <charconv>
#include <cstdint>
#include <string>
#include <string_view>
#include <optional>

namespace pos::infrastructure::cli {
    inline CLI::App& addGroup(CLI::App& root, const char* name, const char* description) {
        auto& group = *root.add_subcommand(name, description);
        group.require_subcommand(1);
        return group;
    }

    inline void addIdOption(CLI::App& command, const char* option, std::uint64_t& id, const char* description) {
        command.add_option_function<std::string>(option, [&id, option](const std::string& value) {
            const auto end = value.data() + value.size();
            const auto result = std::from_chars(value.data(), end, id);
            if (result.ec != std::errc{} || result.ptr != end) {
                throw CLI::ValidationError(option, "Expected an unsigned decimal ID");
            }
        }, description)->type_name("ID")->required();
    }

    inline void addNumberOption(CLI::App& command, const char* option, double& number, const char* description) {
        command.add_option_function<std::string>(option, [&number, option](std::string_view value) {
            if (value.starts_with('+') && !value.substr(1).starts_with('-')) {
                value.remove_prefix(1);
            }
            const auto end = value.data() + value.size();
            const auto result = std::from_chars(value.data(), end, number);
            if (result.ec != std::errc{} || result.ptr != end) {
                throw CLI::ValidationError(option, "Expected a number representable as a double");
            }
        }, description)->type_name("NUMBER")->required();
    }
    inline void addOptionalNumberOption(CLI::App& command, const char* option,
                                        std::optional<double>& number, const char* description) {
        command.add_option_function<std::string>(option, [&number, option](std::string_view value) {
            if (value.starts_with('+') && !value.substr(1).starts_with('-')) value.remove_prefix(1);
            double parsed;
            const auto end = value.data() + value.size();
            const auto result = std::from_chars(value.data(), end, parsed);
            if (result.ec != std::errc{} || result.ptr != end)
                throw CLI::ValidationError(option, "Expected a number representable as a double");
            number = parsed;
        }, description)->type_name("NUMBER");
    }

}
