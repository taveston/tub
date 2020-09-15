#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>

#include "tub/service/server.h"

int main()
{
	auto pid = fork();
	if (pid < 0) {
		exit(EXIT_FAILURE);
	} else if (pid > 0) {
		exit(EXIT_SUCCESS);
	}

	umask(0);

	if (setsid()) {
		exit(EXIT_FAILURE);
	}

	if (chdir("/") < 0) {
		exit(EXIT_FAILURE);
	}

	/* Close out the standard file descriptors */
	close(STDIN_FILENO);
	close(STDOUT_FILENO);
	close(STDERR_FILENO);

	auto server = tub::service::server();
	server.run();

	return EXIT_SUCCESS;
}
