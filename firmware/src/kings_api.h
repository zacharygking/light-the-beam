// Network side: fetch ESPN over HTTPS and parse it.
#pragma once
#include "game_state.h"

namespace kings {

// Pending: ESPN calls the game final but has not said who won yet. Keep the screen, poll again soon.
enum class FetchResult { Ok, NoWifi, HttpError, ParseError, Pending };

// Both block for ~1-3 s on the ESP32 (the TLS handshake dominates). Unless the result is Ok, `out`
// is left untouched so the caller keeps showing the last good state.

// The team feed: the next game on the schedule.
FetchResult fetchNext(GameState& out, int* httpCode = nullptr);

// The remembered game, by ID: before tipoff, live, or final. waits: Pending results in a row so far.
FetchResult fetchTracked(const GameState& tracked, GameState& out, int waits, int* httpCode = nullptr);

const char* fetchResultName(FetchResult r);

}  // namespace kings
