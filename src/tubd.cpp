#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <syslog.h>
#include <cxxabi.h>
#include <getopt.h>

#include <stdexcept>

#include "tub/service/server.h"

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

void daemon_setup()
{
	fork_and_exit();

	if (setsid() < 0) {
		exit(EXIT_FAILURE);
	}

	fork_and_exit();

	umask(0);
	chdir("/");

	for (int x = sysconf(_SC_OPEN_MAX); x >= 0; x--) {
		close(x);
	}
}

int main(int argc, char* argv[])
{
	bool debug = (getopt(argc, argv, "d") == 'd');

	daemon_setup();

	openlog("tubd", LOG_CONS | LOG_PID | LOG_NDELAY, LOG_DAEMON);
	if (debug) {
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
