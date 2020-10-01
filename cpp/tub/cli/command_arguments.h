#pragma once
#include <string_view>
#include <vector>

namespace tub::cli {
    struct command_get {
        std::string_view object;
        std::string_view field;
    };

    struct command_set {
        std::string_view object;
        std::string_view field;
        std::string_view value;
    };

    struct command_arguments {
        std::vector<command_get> get_commands;
        std::vector<command_set> set_commands;
        bool shutdown = false;
        bool watch = false;
	bool print_message_format = false;
    };

    command_arguments parse_command_line(int argc, char* argv[]);
}
