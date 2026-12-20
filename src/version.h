#pragma once

#include <string>

// File version of the running exe from its version resource, e.g. "1.7.0.3",
// or "unknown" if it cannot be read.
std::string GetExeFileVersion();
