#include "fetch_object.h"
#include "print_object.h"
#include "tub/service/client.h"
#include "tub/controller/user_controls.h"
#include "tub/controller/controller_config.h"
#include "tub/controller/controller_state.h"

#include <numeric>
#include <cstdio>
#include <thread>

using namespace tub;
using namespace tub::cli;
using namespace tub::service;
using namespace std;

namespace {
    constexpr auto all_objects = config_object | controls_object | input_object | output_object | timers_object;

	struct all_state {
		controller_input_state inputs;
		controller_output_state outputs;
		controller_timer_state timers;
		controller_config config;
		user_controls controls;
	};

    object_type object_type_from_name(string_view name)
    {
		if (name == "*"sv)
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
        if (first == last + 1 && first->object == "*") {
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

			if (type == all_objects) {
				distinct_objects = 5;
				query = all_objects;
			}

            if (!(query & type)) {
                ++distinct_objects;
                query |= type;
            }

			return query;
        });
    }

	void merge_state(all_state& state, const client::any_object& obj)
	{
		if (auto* value = get_if<controller_input_state>(&obj)) {
			state.inputs = *value;
		}
		else if (auto* value = get_if<controller_output_state>(&obj)) {
			state.outputs = *value;
		}
		else if (auto* value = get_if<controller_timer_state>(&obj)) {
			state.timers = *value;
		}
		else if (auto* value = get_if<controller_config>(&obj)) {
			state.config = *value;
		}
		else if (auto* value = get_if<user_controls>(&obj)) {
			state.controls = *value;
		}
	}

	int print_masked(const all_state& state, object_type mask)
	{
		int lines = 0;

        if (mask & config_object)
	    lines += print_object(state.config);

        if (mask & controls_object)
            lines += print_object(state.controls);

        if (mask & input_object)
            lines += print_object(state.inputs);

        if (mask & output_object)
            lines += print_object(state.outputs);

        if (mask & timers_object)
            lines += print_object(state.timers);

		return lines;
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

	all_state state;
    for (int recieved = 0; recieved < requested_objects; ++recieved) {
		auto next_result = service.recieve();
		merge_state(state, next_result);
	}

	int lines = print_masked(state, query);
	while (watch) {
		auto next_result = service.recieve();
		merge_state(state, next_result);

		printf("\x1b[%iF", lines);
		print_masked(state, query);
	}
}
