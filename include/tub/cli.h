#pragma once
#include <string_view>
#include <vector>

namespace tub::cli {
    struct command_get {
        string_view object;
        string_view field;
    };

    struct command_set {
        string_view object;
        string_view field;
        string_view value;
    };

    struct command_arguments {
        vector<command_get> get_commands;
        vector<command_set> set_commands;
        bool shutdown = false;
        bool watch = false;
    };

    command_arguments parse_command_line(int argc, char* argv[]);
    void print_usage(const char* program_name);
    int fetch_object(const command_get& cmd, bool watch);
    int write_object(const command_set& cmd);
    int kill_server();
    [[noreturn]] void exit_failure(const char* message);
}
