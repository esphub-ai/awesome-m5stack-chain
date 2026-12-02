#pragma once

#include <cstdint>

// Explain unexpected DualKey restarts. Each boot reports its reset reason with the
// last state recorded before the restart, then a health sample every 15 seconds.
namespace diagnostics {
void begin();
void notePress(int64_t nowMs);
void noteFailure();
// Call on every loop pass. Events wait until the Hub connection is up.
void poll(int64_t nowMs);
}
