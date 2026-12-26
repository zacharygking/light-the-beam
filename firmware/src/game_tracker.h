// Which game to ask ESPN about, and how to follow it.
//
// The team feed (/teams/sac) only knows the NEXT game: ESPN drops a game from it at tipoff. So
// the feed supplies the schedule, and the game it named is remembered (in flash) and followed by
// its own ID on ESPN's core API from shortly before tipoff until the win celebration is over.
// No Arduino dependencies, so test/test_follow can replay a real game through this on the host.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "game_state.h"
#include "kings_api.h"
#include "kings_parse.h"

namespace kings {

constexpr int64_t FOLLOW_LEAD_S      = 15 * 60;    // start before tipoff, so the feed can't skip ahead first
constexpr int64_t FOLLOW_GAME_S      = 4 * 3600;   // longest game we expect; beamPolicy uses the same 4 h
constexpr int64_t FOLLOW_POSTPONED_S = 3 * 3600;   // show "postponed" this long, then return to the feed
constexpr int     MAX_WINNER_WAITS   = 15;         // polls (20 s apart) to wait for ESPN's winner flag

inline bool canFollow(const GameState& g) {
  return g.eventId[0] && g.tipoffEpoch && g.us.id[0] && g.them.id[0];
}

// True while `tracked` is the game to show. now: epoch seconds, 0 if the clock is not set.
inline bool shouldFollow(const GameState& tracked, int64_t now, int holdHours) {
  if (!now || !canFollow(tracked)) return false;
  int64_t age = now - tracked.tipoffEpoch;
  if (age < -FOLLOW_LEAD_S) return false;
  if (tracked.status == GameStatus::Postponed) return age < FOLLOW_POSTPONED_S;
  return age < FOLLOW_GAME_S + (int64_t)holdHours * 3600;
}

// Remember the feed's next game. Returns true when it changed and should be saved to flash.
// Without a clock we can't tell whether the remembered game is being played, so we keep it.
inline bool rememberGame(GameState& tracked, const GameState& feed, int64_t now) {
  if (!now || feed.status != GameStatus::Pre || !canFollow(feed)) return false;
  if (strcmp(tracked.eventId, feed.eventId) == 0 && tracked.tipoffEpoch == feed.tipoffEpoch) return false;
  tracked = feed;
  return true;
}

// Fetch the tracked game's current state. `get(path, body)` does the GET of CORE_URL + path and
// returns false on failure. Three small replies: status (~350 bytes) and one score per team (~230).
// waits: how many polls in a row have returned Pending. `out` is only written on Ok.
template <typename Body, typename Get>
FetchResult followGame(Get get, const GameState& tracked, GameState& out, int waits) {
  char path[96];
  GameState gs = tracked;
  gs.us.score = gs.them.score = -1;
  gs.us.winner = gs.them.winner = false;

  Body body;
  snprintf(path, sizeof path, "/events/%s/competitions/%s/status", gs.eventId, gs.eventId);
  if (!get(path, body)) return FetchResult::HttpError;
  if (!parseCoreStatus(body, gs)) return FetchResult::ParseError;

  if (gs.status == GameStatus::Live || gs.status == GameStatus::Post) {
    bool flagged = true;
    for (TeamSide* side : {&gs.us, &gs.them}) {
      bool f = false;
      snprintf(path, sizeof path, "/events/%s/competitions/%s/competitors/%s/score", gs.eventId, gs.eventId, side->id);
      if (!get(path, body)) return FetchResult::HttpError;
      if (!parseCoreScore(body, *side, f)) return FetchResult::ParseError;
      flagged = flagged && f;
    }
    // The three replies are cached separately, so "Final" can arrive with a score that is one basket
    // old. ESPN adds a winner flag to final scores: wait for it rather than guess from the points.
    if (gs.status == GameStatus::Post && !flagged) {
      if (waits < MAX_WINNER_WAITS) return FetchResult::Pending;
      gs.us.winner = gs.us.score > gs.them.score;
      gs.them.winner = !gs.us.winner;
    }
  }
  gs.valid = true;
  out = gs;
  return FetchResult::Ok;
}

}  // namespace kings
