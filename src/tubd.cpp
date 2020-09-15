#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/file.h>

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
		printf("setsid failure\n");
		exit(EXIT_FAILURE);
	}

	fork_and_exit();

	umask(0);
	chdir("/");

	for (int x = sysconf(_SC_OPEN_MAX); x >= 0; x--) {
		close(x);
	}
}

int main()
{
	daemon_setup();

	try {
		auto server = tub::service::server();
		server.run();

		return EXIT_SUCCESS;
	}
	catch (...) {
		return EXIT_FAILURE;
	}
}
