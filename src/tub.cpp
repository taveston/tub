#include "tub/cli/cli.h"

int main(int argc, char* argv[])
{
    auto args = tub::cli::parse_command_line(argc, argv);

    if (args.shutdown) {
        return tub::cli::kill_server();
    }

    for (auto& cmd : args.get_commands) {
        tub::cli::fetch_object(cmd);
	}

    for (auto& cmd : args.set_commands) {
        tub::cli::write_object(cmd, args.watch);
	}

    return EXIT_SUCCESS;
}
