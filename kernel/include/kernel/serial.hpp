
#pragma once

#include <stdint.h>
#include <stddef.h>

namespace universe::serial {

bool initialize(uint16_t port = 0x3F8);
bool ready();
void write(char character);
void print(const char* message);
void print_hex(uint64_t value);
void print_dec(uint64_t value);

}
