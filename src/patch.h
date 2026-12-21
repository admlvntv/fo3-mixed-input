#pragma once

#include <cstddef>
#include <cstdint>

// Both write a line to the log when they fail. name starts that line, for
// example "look hook".

// Whether the game's code at site is what the plugin expects.
bool CheckBytes(const char* name, std::uintptr_t site, const std::uint8_t* expected,
                std::size_t size);

// Replaces the size bytes at site, at least 5, with a jmp to stub and nops.
// Check the bytes first.
bool WriteJump(const char* name, std::uintptr_t site, std::size_t size, void (*stub)());
