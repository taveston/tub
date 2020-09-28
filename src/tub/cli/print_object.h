#pragma once
#include <string_view>
#include "tub/service/messages.h"

namespace tub::cli {
	int print_object(const controller_config& object, std::string_view filter = std::string_view());
	int print_object(const user_controls& object, std::string_view filter = std::string_view());
	int print_object(const controller_input_state& object, std::string_view filter = std::string_view());
	int print_object(const controller_output_state& object, std::string_view filter = std::string_view());
	int print_object(const controller_timer_state& object, std::string_view filter = std::string_view());
}
