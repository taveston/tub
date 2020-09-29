#include "fetch_object.h"
#include "print_object.h"
#include "tub/service/client.h"

#include <numeric>
#include <cstdio>
#include <thread>

using namespace tub::cli;
using namespace tub::service;
using namespace std;

namespace {
    constexpr auto all_objects = config_object | controls_object | input_object | output_object | timers_object;

    object_type object_type_from_name(string_view name)
    {
	if (name == "all"sv)
	    return all_objects;

        if (name == "config"sv)
            return config_object;

        if (name ==  "controls"sv)
            return controls_object;

        if (name ==  "input"sv)
            return input_object;

        if (name ==  "output"sv)
            return output_object;

        if (name == "timers"sv)
            return timers_object;

        return no_object;
    }

    object_type make_query(const command_get* first, const command_get* last, int& distinct_objects)
    {
        if (first == last + 1 && first->object == "") {
            distinct_objects = 5;
            return all_objects;
        }

        distinct_objects = 0;
        return accumulate(first, last, no_object, [&distinct_objects](auto query, auto& cmd) {
            auto type = object_type_from_name(cmd.object);

            if (type == no_object) {
                printf("invalid object for get: %*s\n", cmd.object.size(), cmd.object.data());
                exit(EXIT_FAILURE);
            }

            if (!(query & type)) {
                ++distinct_objects;
                query |= type;
            }

			return query;
        });
    }
}

void tub::cli::fetch_object(
        const command_get* first,
        const command_get* last,
        bool watch)
{
    int requested_objects = 0;
    object_type query = make_query(first, last, requested_objects);
    if (watch) {
        query |= watch_mode;
    }

    tub::service::client service;
    service.send_query(query);

    for (int recieved = 0; watch || recieved < requested_objects; ++recieved) {
        auto next_result = service.recieve();
        visit([](const auto& object){ print_object(object); }, next_result);
    }
}
