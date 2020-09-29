#include "fetch_object.h"
#include "print_object.h"
#include "tub/service/client.h"
#include "tub/controller/user_controls.h"
#include "tub/controller/controller_config.h"
#include "tub/controller/controller_state.h"

#include <numeric>
#include <cstdio>
#include <thread>
#include <tuple>

using namespace tub;
using namespace tub::cli;
using namespace tub::service;
using namespace std;

namespace {
    constexpr auto all_objects = config_object | controls_object | input_object | output_object | timers_object;

	using all_state = tuple<
		controller_input_state,
		controller_output_state,
		controller_timer_state,
		controller_config,
		user_controls
	>;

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
            return all_objects;
        }

        return accumulate(first, last, no_object, [&distinct_objects](auto query, auto& cmd) {
            auto type = object_type_from_name(cmd.object);

            if (type == no_object) {
                printf("invalid object for get: %*s\n", cmd.object.size(), cmd.object.data());
                exit(EXIT_FAILURE);
            }

            if (!(query & type)) {
                query |= type;
            }

			return query;
        });
    }

	object_type merge_state(all_state& state, const client::any_object& obj)
	{
		return obj.visit([&state](const auto& value) {
			using type = decay_t<decltype(value)>;
			get<type>(state) = obj;
			return get_object_type<type>();
		});
	}

	template <class T>
	int print_element(const all_state& state, object_type mask)
	{
        if (mask & get_object_type<T>()) {
			return print_object(get<T>(state));
		}
	}

	template <class ... T>
	int print_masked(const tuple<T...>& state, object_type mask)
	{
		return (print_element<T>(state, mask) + ...);
	}
}

void tub::cli::fetch_object(
        const command_get* first,
        const command_get* last,
        bool watch)
{
    object_type query = make_query(first, last, requested_objects);

    tub::service::client service;
    service.send_query(query | (watch ? watch_mode : no_object));

	object_type recieved = no_object;
	while (recieved != query) {
		auto next_result = service.recieve();
		recieved |= merge_state(state, next_result);
	}

	int lines = print_masked(state, query);
	while (watch) {
		auto next_result = service.recieve();
		merge_state(state, next_result);

		printf("\x1b[%iF", lines);
		print_masked(state, query);
	}
}
