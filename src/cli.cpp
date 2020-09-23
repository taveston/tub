#include "tub/cli.h"
#include "tub/service/client.h"

#include <cstdio>
#include <getopt.h>
#include <regex>

using namespace std;
using namespace tub;
using namespace tub::cli;

namespace {
    static regex get_argument_regex(R""(^(\w+)(?:\.(\w+))$)"");
    static regex set_argument_regex(R""(^(\w+)(?:\.(\w+))=(.+)$)"");

    command_get parse_get_arg(const char* value)
    {
        if (!value) {
            return { ""sv, ""sv };
        }

        cmatch matches;

        if (!regex_match(value, matches, get_argument_regex)) {
            exit_failure("invalid get argument");
        }

        return {
            .object = string_view(matches[1].first, matches[1].length()),
            .field = string_view(matches[2].first, matches[2].length()),
        };
    }

    command_set parse_set_arg(const char* value)
    {
        cmatch matches;

        if (!regex_match(value, matches, set_argument_regex)) {
            exit_failure("invalid set argument");
        }

        return {
            .object = string_view(matches[1].first, matches[1].length()),
            .field = string_view(matches[2].first, matches[2].length()),
            .value = string_view(matches[3].first, matches[3].length())
        };
    }
}

void tub::cli::exit_failure(const char* message)
{
    perror(message);
    exit(EXIT_FAILURE);
}

command_arguments tub::cli::parse_command_line(int argc, char* argv[])
{
    command_arguments args;

    const int message_format_flag = 1;
    int flag;
    option options[] = {
        { .name = "set", .has_arg = required_argument, .flag = NULL, .val = 's'  },
        { .name = "get", .has_arg = optional_argument, .flag = NULL, .val = 'g' },
        { .name = "watch", .has_arg = optional_argument, .flag = NULL, .val = 'w'  },
        { .name = "kill", .has_arg = no_argument, .flag = NULL, .val = 'k'  },
        { .name = "help", .has_arg = no_argument, .flag = NULL, .val = 'h'  },
        { .name = "message-format", .has_arg = no_argument, .flag = &flag, .val = message_format_flag  },
    };

    int option;
    while ((option = getopt_long(argc, argv, "khs:g::w::", options, NULL)) != -1) {
        switch (option) {
            case 0:
                if (flag == message_format_flag) {
		    args.print_message_format = true;
		}
                break;
		    
            case 'k':
                args.shutdown = true;
                break;

            case 'w':
                args.watch = true;
                [[fallthrough]]

            case 'g':
                args.get_commands.push_back(parse_get_arg(optarg));
                break;

            case 's':
                args.set_commands.push_back(parse_set_arg(optarg));
                break;

            case 'h':
                print_usage(argv[0]);
				exit(EXIT_SUCCESS);

            case '?':
                print_usage(argv[0]);
				exit_failure("Unknown argument");
        }
    }

    if ((args.shutdown && (!args.get_commands.empty() || !args.set_commands.empty())) ||
            (!args.get_commands.empty() && !args.set_commands.empty())) {
        exit_failure("invalid argument combination");
    }

    return args;
}

void tub::cli::print_usage(const char* program_name)
{
    printf(
        "usage:\n"
        "  %1$s -k\n"
        "  %1$s -g [<object>[.<key>]] ...\n"
        "  %1$s -w [<object>[.<key>]] \n"
        "  %1$s -s <object>.<key>=<value> ... \n"
        "  %1$s --message-format\n"
        "\n",
        program_name
    );
}

void tub::cli::print_message_format()
{
	printf(
		"request_message = %i bytes\n"
		"response_message = %i bytes\n"
		"\n",
		sizeof(tub::service::service_command_message),
		sizeof(tub::service::service_response_message)
	);
}

int tub::cli::kill_server()
{
    tub::service::client service_client;
    service_client.shutdown_server();
    return EXIT_SUCCESS;
}

