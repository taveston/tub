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

    /*
    if (args.print_message_format) {
	tub::cli::print_message_format();
    }
    */

    if (!args.set_commands.empty()) {
	    tub::cli::write_object(
			args.set_commands.data(),
			args.set_commands.data() + args.set_commands.size()
	    );
    }

    if (!args.get_commands.empty()) {
	    tub::cli::fetch_object(
			args.get_commands.data(),
			args.get_commands.data() + args.get_commands.size(),
			args.watch
	    );
    }

    return 0;
}
