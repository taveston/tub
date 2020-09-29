#include "print_usage.h"
#include <cstdio>

void tub::cli::print_usage(const char* program_name)
{
    std::printf(
        "usage:\n"
        "  %1$s -k\n"
        "  %1$s -g [<object>[.<key>]] ...\n"
        "  %1$s -w [<object>[.<key>]] \n"
        "  %1$s -s <object>.<key>=<value> ... )\n"
        "\n",
        program_name
    );
}

