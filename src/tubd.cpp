#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>

#include "tub/service/server.h"

void delete_socket()
{
	unlink(tub::service::socket_name());
}

int main()
{
	/*
	auto pid = fork();
	if (pid < 0) {
		exit(EXIT_FAILURE);
	} else if (pid > 0) {
		exit(EXIT_SUCCESS);
	}

	if (setsid()) {
		exit(EXIT_FAILURE);
	}

	if (chdir("/") < 0) {
		exit(EXIT_FAILURE);
	}

	close(STDIN_FILENO);
	close(STDOUT_FILENO);
	close(STDERR_FILENO);
	*/

	umask(0);
	atexit(&delete_socket);

	auto server = tub::service::server();
	server.run();

	return EXIT_SUCCESS;
}
