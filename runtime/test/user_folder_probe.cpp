#include <cstdio>

void log_msg(const char*, ...) {}

#include "input/input_map.h"

int main() {
    input_map::set_current(input_map::Mapping::defaults(), true);
    return 0;
}
