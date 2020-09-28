#pragma once
#include "command_arguments.h"

namespace tub::cli {
    int fetch_object(const command_get* first, const command_get* last, bool watch);
}
