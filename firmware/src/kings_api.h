// Network side: fetch ESPN over HTTPS and parse it, on its own task so that the screen, touch and
// beam keep running while a request is in progress.
#pragma once
#include "game_state.h"

namespace kings {

// Pending: ESPN calls the game final but has not said who won yet. Keep the screen, poll again soon.
enum class FetchResult { Ok, NoWifi, HttpError, ParseError, Pending };

// Both block, for ~1-3 s on the ESP32 when all is well (the TLS handshake dominates): only the fetch
// task calls them. Unless the result is Ok, `out` is left untouched.

// The team feed: the next game on the schedule.
FetchResult fetchNext(GameState& out, int* httpCode = nullptr);

// The remembered game, by ID: before tipoff, live, or final. waits: Pending results in a row so far.
FetchResult fetchTracked(const GameState& tracked, GameState& out, int waits, int* httpCode = nullptr);

const char* fetchResultName(FetchResult r);

// ---- the fetch task ---- One request at a time. Call these from the main loop only.
struct FetchJob {
  bool following = false;   // false: fetchNext. true: fetchTracked with the two fields below
  GameState tracked;
  int waits = 0;
};
struct FetchReply {
  FetchResult result = FetchResult::NoWifi;
  bool following = false;
  int httpCode = 0;
  GameState game;           // meaningful only when result is Ok
};
void fetchTaskStart();
bool fetchBegin(const FetchJob& job);     // false if a request is already running
bool fetchFinished(FetchReply& reply);    // true once per request, when its answer is in
uint32_t fetchRunningMs();                // 0 when idle

}  // namespace kings
