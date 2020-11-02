#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <syslog.h>
#include <cxxabi.h>
#include <getopt.h>

#include <stdexcept>

#include "tub/service/server.h"

struct cmd_options {
	bool debug = false;
	bool fork = true;
};

cmd_options parse_opts(int argc, char* argv[])
{
	cmd_options opts;

	while (true) {
		switch (getopt(argc, argv, "dfF")) {
			case -1:
				return opts;

			case 'f':
				opts.fork = true;
				break;

			case 'F':
				opts.fork = false;
				break;

			case 'd':
				opts.debug = true;
				break;

			default:
				abort();
				break;
		}
	}
}

void fork_and_exit()
{
	auto pid = fork();

	if (pid < 0) {
		exit(EXIT_FAILURE);
	}

	if (pid > 0) {
		exit(EXIT_SUCCESS);
	}
}

void daemon_setup(bool fork)
{
	if (fork) {
		fork_and_exit();

		if (setsid() < 0) {
			exit(EXIT_FAILURE);
		}

		fork_and_exit();
	}

	umask(0);
	chdir("/");

	for (int x = sysconf(_SC_OPEN_MAX); x >= 0; x--) {
		close(x);
	}
}

int main(int argc, char* argv[])
{
	cmd_options opts = parse_opts(argc, argv);
	daemon_setup(opts.fork);

	openlog("tubd", LOG_CONS | LOG_PID | LOG_NDELAY, LOG_DAEMON);
	if (opts.debug) {
		setlogmask(LOG_UPTO (LOG_DEBUG));
	} else {
		setlogmask(LOG_UPTO (LOG_INFO));
	}
	syslog(LOG_NOTICE, "service started");

	try {
		auto server = tub::service::server();
		server.run();

		syslog(LOG_NOTICE, "service exiting");
		return EXIT_SUCCESS;
	} catch (std::exception& ex) {
		syslog(
			LOG_NOTICE,
			"terminating due to unhandled exception: %s (%s)",
			ex.what(),
			abi::__cxa_demangle(typeid(ex).name(), NULL, NULL, NULL));

		return EXIT_FAILURE;
	} catch (...) {
		syslog(LOG_NOTICE, "terminating due to unhandled exception: UNKNOWN");
		return EXIT_FAILURE;
	}
}
