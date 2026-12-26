// Host-side tests for following a game past tipoff (firmware/src/game_tracker.h).
// live_den_gs.tsv is a real game, polled from ESPN the way the board polls it on 2026-12-25.
//   pio test -e native -f test_follow
#include <unity.h>
#include <fstream>
#include <functional>
#include <sstream>
#include <string>
#include <vector>
#include "beam_policy.h"
#include "game_tracker.h"

using kings::FetchResult;
static const int HOLD = 12;
static const int64_t TIP = 1798255800;   // 2026-12-26T03:30Z, DEN @ GS
static const int64_t H = 3600;

struct Poll { int64_t t; std::string status, den, gs; };

static std::string slurp(const char* name) {
  std::ifstream f(std::string(FIXTURE_DIR) + "/" + name, std::ios::binary);
  std::stringstream ss; ss << f.rdbuf(); return ss.str();
}
static std::vector<Poll> recording() {
  std::vector<Poll> v; std::stringstream ss(slurp("live_den_gs.tsv")); std::string line;
  while (std::getline(ss, line)) {
    std::stringstream ls(line); Poll p; std::string t;
    std::getline(ls, t, '\t'); std::getline(ls, p.status, '\t'); std::getline(ls, p.den, '\t'); std::getline(ls, p.gs, '\t');
    p.t = std::stoll(t); v.push_back(p);
  }
  TEST_ASSERT_TRUE_MESSAGE(v.size() > 10, "recording missing");
  return v;
}
static GameState game(const char* event, const char* us, const char* them, int64_t tip) {
  GameState g; g.status = GameStatus::Pre; g.valid = true; g.tipoffEpoch = tip;
  strcpy(g.eventId, event); strcpy(g.us.id, us); strcpy(g.them.id, them);
  return g;
}
static std::string score(int v, const char* winner = nullptr) {
  return "{\"value\":" + std::to_string(v) + ".0" + (winner ? std::string(",\"winner\":") + winner : "") + "}";
}
static std::string status(const char* state, bool completed, const char* detail) {
  return std::string("{\"displayClock\":\"0:00\",\"period\":4,\"type\":{\"state\":\"") + state + "\",\"completed\":" +
         (completed ? "true" : "false") + ",\"shortDetail\":\"" + detail + "\"}}";
}
static bool endsWith(const std::string& s, const std::string& e) { return s.size() >= e.size() && s.compare(s.size() - e.size(), e.size(), e) == 0; }

// ---- which game to follow ----------------------------------------------------------
void test_feed_gives_ids() {
  std::string json = slurp("pre.json"); GameState g;
  TEST_ASSERT_TRUE(kings::parseGameState(json, g, "SAC"));
  TEST_ASSERT_EQUAL_STRING("23", g.us.id);
  TEST_ASSERT_EQUAL_STRING("13", g.them.id);
  TEST_ASSERT_TRUE(kings::canFollow(g));
}
void test_follow_window() {
  GameState g = game("1", "23", "26", TIP);
  TEST_ASSERT_FALSE(kings::shouldFollow(g, TIP - H, HOLD));        // an hour out: the feed still has it
  TEST_ASSERT_TRUE(kings::shouldFollow(g, TIP - 600, HOLD));       // before the feed can skip ahead
  TEST_ASSERT_TRUE(kings::shouldFollow(g, TIP + 2 * H, HOLD));
  TEST_ASSERT_TRUE(kings::shouldFollow(g, TIP + 14 * H, HOLD));    // the beam may still be lit
  TEST_ASSERT_FALSE(kings::shouldFollow(g, TIP + 16 * H, HOLD));
  TEST_ASSERT_FALSE(kings::shouldFollow(g, 0, HOLD));              // no clock
  TEST_ASSERT_FALSE(kings::shouldFollow(GameState{}, TIP, HOLD));  // nothing remembered
  g.status = GameStatus::Postponed;
  TEST_ASSERT_TRUE(kings::shouldFollow(g, TIP + H, HOLD));
  TEST_ASSERT_FALSE(kings::shouldFollow(g, TIP + 3 * H, HOLD));
}
void test_remember_game() {
  GameState t, g1 = game("1", "23", "26", TIP);
  TEST_ASSERT_FALSE(kings::rememberGame(t, g1, 0));                // no clock: could overwrite a live game
  TEST_ASSERT_TRUE(kings::rememberGame(t, g1, TIP - 9 * H));
  TEST_ASSERT_FALSE(kings::rememberGame(t, g1, TIP - 8 * H));      // unchanged: no flash write
  g1.tipoffEpoch += H;
  TEST_ASSERT_TRUE(kings::rememberGame(t, g1, TIP - 8 * H));       // tipoff moved
  GameState none; none.status = GameStatus::None;
  TEST_ASSERT_FALSE(kings::rememberGame(t, none, TIP - 8 * H));
  TEST_ASSERT_EQUAL_STRING("1", t.eventId);
}

// ---- a real game, replayed ----------------------------------------------------------
// The recording includes one failed poll and one "Final" that came before ESPN named the winner.
static int sawPending, sawFailed;
static void replay(const char* us, const char* them, int* celebrations, int* livePolls, GameState* last, BeamMode* beam) {
  sawPending = sawFailed = 0;
  GameState tracked = game("401909101", us, them, TIP), shown = tracked;
  std::string celebrated; *celebrations = *livePolls = 0; *beam = BeamMode::Off; int waits = 0;
  for (const Poll& p : recording()) {
    auto get = [&](const char* path, std::string& body) {
      TEST_ASSERT_EQUAL_STRING_LEN("/events/401909101/competitions/401909101/", path, 41);
      body = endsWith(path, "/status") ? p.status : endsWith(path, "/7/score") ? p.den : p.gs;
      return !body.empty();
    };
    GameState gs;
    FetchResult r = kings::followGame<std::string>(get, tracked, gs, waits);
    waits = r == FetchResult::Pending ? waits + 1 : 0;
    if (r == FetchResult::Pending) ++sawPending;
    else if (r != FetchResult::Ok) ++sawFailed;
    if (r != FetchResult::Ok) continue;   // the board keeps its screen
    BeamDecision d = beamPolicy(*beam, shown, gs, celebrated.c_str(), p.t, HOLD);
    if (d.celebrate) { ++*celebrations; celebrated = gs.eventId; }
    if (gs.status == GameStatus::Live) ++*livePolls;
    *beam = d.mode; tracked = shown = gs;
  }
  *last = shown;
}
void test_replay_from_the_winning_side() {
  int celebrations, live; GameState last; BeamMode beam;
  replay("7", "9", &celebrations, &live, &last, &beam);
  TEST_ASSERT_GREATER_THAN(5, live);
  TEST_ASSERT_EQUAL(1, sawPending);
  TEST_ASSERT_EQUAL(1, sawFailed);
  TEST_ASSERT_EQUAL(GameStatus::Post, last.status);
  TEST_ASSERT_GREATER_THAN(last.them.score, last.us.score);
  TEST_ASSERT_TRUE(last.weWon());
  TEST_ASSERT_EQUAL(1, celebrations);
  TEST_ASSERT_TRUE(beamModeLit(beam));
}
void test_replay_from_the_losing_side() {
  int celebrations, live; GameState last; BeamMode beam;
  replay("9", "7", &celebrations, &live, &last, &beam);
  TEST_ASSERT_EQUAL(GameStatus::Post, last.status);
  TEST_ASSERT_FALSE(last.weWon());
  TEST_ASSERT_EQUAL(0, celebrations);
  TEST_ASSERT_EQUAL(BeamMode::Off, beam);
}

// ---- awkward replies -----------------------------------------------------------------
static FetchResult follow(const std::string& st, const std::string& us, const std::string& them, GameState& out, int waits = 0) {
  GameState t = game("1", "23", "26", TIP);
  return kings::followGame<std::string>([&](const char* path, std::string& body) {
    body = endsWith(path, "/status") ? st : endsWith(path, "/23/score") ? us : them;
    return body != "FAIL";
  }, t, out, waits);
}
void test_final_waits_for_the_winner() {
  // "Final" arrives with a score from before the last basket: 99-100, though we won 101-100
  GameState g; strcpy(g.eventId, "before");
  std::string fin = status("post", true, "Final");
  TEST_ASSERT_EQUAL(FetchResult::Pending, follow(fin, score(99), score(100), g));
  TEST_ASSERT_EQUAL(FetchResult::Pending, follow(fin, score(101, "true"), score(100), g));   // one side is still old
  TEST_ASSERT_EQUAL_STRING("before", g.eventId);
  TEST_ASSERT_EQUAL(FetchResult::Ok, follow(fin, score(101, "true"), score(100, "false"), g));
  TEST_ASSERT_TRUE(g.weWon());
  // the flag never comes: fall back to the points
  TEST_ASSERT_EQUAL(FetchResult::Ok, follow(fin, score(101), score(100), g, kings::MAX_WINNER_WAITS));
  TEST_ASSERT_TRUE(g.weWon());
}
void test_failures_leave_the_screen_alone() {
  GameState g; strcpy(g.eventId, "before"); std::string live = status("in", false, "2:31 - 4th");
  TEST_ASSERT_EQUAL(FetchResult::HttpError, follow("FAIL", score(1), score(2), g));
  TEST_ASSERT_EQUAL(FetchResult::HttpError, follow(live, score(1), "FAIL", g));
  TEST_ASSERT_EQUAL(FetchResult::ParseError, follow("<html>Access Denied</html>", score(1), score(2), g));
  TEST_ASSERT_EQUAL(FetchResult::ParseError, follow(live, "{\"error\":{\"code\":404}}", score(2), g));
  TEST_ASSERT_EQUAL_STRING("before", g.eventId);
}
void test_not_started_and_postponed() {
  GameState g;
  TEST_ASSERT_EQUAL(FetchResult::Ok, follow(status("pre", false, "7:00 PM"), "FAIL", "FAIL", g));   // no scores asked for
  TEST_ASSERT_EQUAL(GameStatus::Pre, g.status);
  TEST_ASSERT_EQUAL(-1, g.us.score);
  TEST_ASSERT_EQUAL(FetchResult::Ok, follow(status("post", false, "Postponed"), "FAIL", "FAIL", g));
  TEST_ASSERT_EQUAL(GameStatus::Postponed, g.status);
}

// ---- a whole night, with ESPN behaving as it really does ------------------------------
// Same steps as main.cpp's poll(). The feed drops g1 at tipoff and offers g2 from then on.
void test_whole_night_win_stays_lit() {
  const int64_t TIP2 = TIP + 47 * H, END = TIP + 9000;
  GameState tracked, shown; std::string celebrated; BeamMode beam = BeamMode::Off; int waits = 0;
  int64_t litAt = 0, firstLive = 0, offAt = 0; bool sawNext = false, followedNext = false;
  for (int64_t now = TIP - 5 * H; now < TIP2 + H;) {
    GameState gs; FetchResult r = FetchResult::Ok;
    if (kings::shouldFollow(tracked, now, HOLD)) {
      bool second = strcmp(tracked.eventId, "2") == 0; int64_t tip = second ? TIP2 : TIP, end = second ? TIP2 + 9000 : END;
      r = kings::followGame<std::string>([&](const char* path, std::string& body) {
        bool us = endsWith(path, "/23/score");
        if (endsWith(path, "/status")) body = now < tip ? status("pre", false, "") : now < end ? status("in", false, "") : status("post", true, "Final");
        else body = now < end + 60 ? score(us ? 90 : 88) : score(us ? 97 : 90, us ? "true" : "false");
        return true;
      }, tracked, gs, waits);
      if (r == FetchResult::Ok) tracked = gs;
      if (second && gs.status == GameStatus::Live) followedNext = true;
    } else {
      gs = now < TIP ? game("1", "23", "26", TIP) : game("2", "23", "20", TIP2);
      kings::rememberGame(tracked, gs, now);
      if (now > TIP && gs.eventId[0] == '2') sawNext = true;
    }
    waits = r == FetchResult::Pending ? waits + 1 : 0;
    if (litAt && !offAt && now - litAt > HOLD * H) { beam = BeamMode::Off; offAt = now; }   // main.cpp's hold timer
    if (r == FetchResult::Pending) { now += 20; continue; }
    BeamDecision d = beamPolicy(beam, shown, gs, celebrated.c_str(), now, HOLD);
    if (d.celebrate) { TEST_ASSERT_EQUAL_MESSAGE(0, litAt, "celebrated twice"); litAt = now; celebrated = gs.eventId; }
    beam = d.mode; shown = gs;
    if (gs.status == GameStatus::Live && !firstLive) firstLive = now;
    if (litAt && now - litAt < HOLD * H) TEST_ASSERT_TRUE_MESSAGE(beamModeLit(beam), "beam went out early");
    now += pollIntervalMs(gs, now, 600000, 30000, 20000, 300000, 1200) / 1000;
  }
  TEST_ASSERT_TRUE_MESSAGE(firstLive && firstLive - TIP <= 60, "live game not shown within a minute of tipoff");
  TEST_ASSERT_TRUE_MESSAGE(litAt && litAt - END <= 180, "beam not lit within 3 minutes of the final");
  TEST_ASSERT_TRUE_MESSAGE(offAt > 0, "beam never went out");
  TEST_ASSERT_TRUE_MESSAGE(sawNext, "never went back to the schedule");
  TEST_ASSERT_TRUE_MESSAGE(followedNext, "did not follow the next game");
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_feed_gives_ids);
  RUN_TEST(test_follow_window);
  RUN_TEST(test_remember_game);
  RUN_TEST(test_replay_from_the_winning_side);
  RUN_TEST(test_replay_from_the_losing_side);
  RUN_TEST(test_final_waits_for_the_winner);
  RUN_TEST(test_failures_leave_the_screen_alone);
  RUN_TEST(test_not_started_and_postponed);
  RUN_TEST(test_whole_night_win_stays_lit);
  return UNITY_END();
}
