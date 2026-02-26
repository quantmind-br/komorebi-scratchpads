#pragma once

#include <windows.h>
#include "common/types.h"

namespace kspad {

// Find a window matching the given spec. Checks both visible and hidden/cloaked windows.
// Returns NULL if no matching window found.
HWND FindMatchingWindow(const MatchSpec& spec);

} // namespace kspad
