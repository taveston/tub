#pragma once
#include "command_arguments.h"

namespace tub::cli {
    void fetch_object(const command_get* first, const command_get* last, bool watch);
}
