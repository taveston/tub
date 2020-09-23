#include "tub/cli.h"

int main(int argc, char* argv[])
{
    auto args = tub::cli::parse_command_line(argc, argv);

    if (args.shutdown) {
        return tub::cli::kill_server();
    }

    if (args.print_message_format) {
	tub::cli::print_message_format();
    }

    for (auto& cmd : args.get_commands) {
        tub::cli::fetch_object(cmd, args.watch);
	}

    for (auto& cmd : args.set_commands) {
        tub::cli::write_object(cmd);
	}

    return 0;
}
