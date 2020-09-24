#include "tub/cli/command_arguments.h"
#include "tub/cli/kill_server.h"
#include "tub/cli/fetch_object.h"
#include "tub/cli/write_object.h"

int main(int argc, char* argv[])
{
    auto args = tub::cli::parse_command_line(argc, argv);

    if (args.shutdown) {
        return tub::cli::kill_server();
    }

    for (auto& cmd : args.get_commands) {
        tub::cli::fetch_object(cmd, args.watch);
	}

    for (auto& cmd : args.set_commands) {
        tub::cli::write_object(cmd);
	}

    return 0;
}
