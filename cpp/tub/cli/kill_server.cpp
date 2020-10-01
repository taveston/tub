#include "tub/cli/kill_server.h"
#include "tub/service/client.h"

#include <cstdio>
#include <getopt.h>
#include <regex>

using namespace std;
using namespace tub;
using namespace tub::cli;

int tub::cli::kill_server()
{
    tub::service::client service_client;
    service_client.shutdown_server();
    return EXIT_SUCCESS;
}

