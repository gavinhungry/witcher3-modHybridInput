#pragma once

#include <cstdint>

// Finds a unique match of an IDA-style pattern ("48 8B ? ? 90") in the
// main module's .text section. Returns 0 if there are zero or multiple
// matches.
uintptr_t FindUniquePattern(const char* pattern, int* matchCount = nullptr);

uintptr_t ModuleBase();
