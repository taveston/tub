#include "fetch_object.h"
#include "print_object.h"
#include "tub/service/client.h"

#include <algorithm>
#include <cstdio>
#include <thread>

using namespace tub::cli;
using namespace std;

int tub::cli::fetch_object(const command_get& cmd, bool watch)
{
    const string_view valid_objects[] = {
        ""sv,
        "config"sv,
        "controls"sv,
        "input"sv,
        "output"sv,
        "timers"sv
    };

    if (find(begin(valid_objects), end(valid_objects), cmd.object) == end(valid_objects)) {
		perror("invalid object for get");
		exit(EXIT_FAILURE);
    }

    int backtrack = 0;
    do {
        if (backtrack != 0) {
            printf("\x1b[%iF", backtrack);
            backtrack = 0;
        }

        auto service_client = tub::service::client();
        if (cmd.object == "config"sv || cmd.object.empty()) {
            backtrack += print_object(service_client.configuration(), cmd.field);
        }

        if (cmd.object == "controls"sv || cmd.object.empty()) {
            backtrack += print_object(service_client.controls(), cmd.field);
        }

        if (cmd.object == "input"sv || cmd.object.empty()) {
            backtrack += print_object(service_client.inputs(), cmd.field);
        }

        if (cmd.object == "output"sv || cmd.object.empty()) {
            backtrack += print_object(service_client.outputs(), cmd.field);
        }

        if (cmd.object == "timers"sv || cmd.object.empty()) {
            backtrack += print_object(service_client.timers(), cmd.field);
        }

        if (watch) {
            this_thread::sleep_for(500ms);
        }
    }
    while (watch);

    return EXIT_SUCCESS;
}
