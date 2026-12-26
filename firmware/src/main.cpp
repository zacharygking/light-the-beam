// Kings "Light the Beam" scoreboard — main loop.
//
//   boot → WiFi (captive portal on first run) → NTP → poll ESPN → drive screen + beam
//
// Build with -DDEMO_MODE to skip WiFi and cycle NEXT → LIVE → FINAL from canned data.
#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <time.h>
#include <esp_task_wdt.h>
#include "config.h"
#include "game_state.h"
#include "beam_policy.h"
#include "kings_api.h"
#include "game_tracker.h"
#include "ui.h"
#include "winprob_train.h"
#include "beam.h"
#include "touch.h"

// LVGL's software renderer runs on the Arduino loop task; the default 8 KB stack is the usual
// overflow on CYD + LVGL 9 builds. (HTTPS runs on its own task: kings_api.cpp.)
SET_LOOP_TASK_STACK_SIZE(16 * 1024);

#ifndef DEMO_MODE
#include <WiFiManager.h>
#include "wifi_watch.h"
static WiFiManager wm;
static WifiWatch wifiWatch;
static bool networkSaved = false;             // a home network has been set up
static uint32_t wifiUpAt = 0;                 // millis() when WiFi last came up
static GameState tracked;                     // the next or current game; saved to flash (game_tracker.h)
static bool triedNetwork = false;             // someone just submitted a network on the setup page
static int winnerWaits = 0;                   // polls in a row that were final without a winner
#endif

static Preferences prefs;
static GameState game;
static bool haveGame = false;
static bool offline = false;
static uint32_t nextPollAt = 0;
static uint32_t beamLitAt = 0;
static char celebratedEvent[16] = "";
static bool timeSynced = false;

static int64_t nowEpoch() {
  time_t t = time(nullptr);
  return t > 1600000000 ? (int64_t)t : 0;   // 0 = clock not synced yet
}

// ---- game state → screen + beam --------------------------------------------------
static void applyGame(const GameState& gs) {
  int64_t now = nowEpoch();
  BeamDecision d = beamPolicy(beam_mode(), game, gs, celebratedEvent, now, BEAM_HOLD_HOURS);
  game = gs;
  haveGame = true;

  if (d.celebrate) {
    strncpy(celebratedEvent, gs.eventId, sizeof celebratedEvent - 1);
    prefs.putString("celeb", celebratedEvent);   // survives a reboot: no encore after a power blip
    beamLitAt = millis();
    log_i("KINGS WIN %d-%d — light the beam", gs.us.score, gs.them.score);
  }
  if (d.mode != beam_mode()) beam_set_mode(d.mode);

  ui_show_game(game, beam_is_lit());
  nextPollAt = millis() + pollIntervalMs(game, now, POLL_PRE_MS, POLL_PRE_SOON_MS, POLL_LIVE_MS, POLL_POST_MS, PRE_SOON_WINDOW_S);
}

#ifndef DEMO_MODE
// Hand the next request to the fetch task. finishPoll() gets the answer, usually 1-3 s later.
static void startPoll() {
  int64_t now = nowEpoch();
  if (!now && millis() - wifiUpAt < CLOCK_WAIT_MS) {   // the time decides which game to ask about
    nextPollAt = millis() + 500;
    return;
  }
  if (!haveGame) ui_show_boot("FETCHING SCHEDULE");
  kings::FetchJob job;
  job.following = kings::shouldFollow(tracked, now, BEAM_HOLD_HOURS);
  job.tracked = tracked;
  job.waits = winnerWaits;
  kings::fetchBegin(job);
}

static void finishPoll(const kings::FetchReply& r) {
  log_i("fetch %s: %s (http %d) heap %u", r.following ? tracked.eventId : "next", kings::fetchResultName(r.result), r.httpCode, ESP.getFreeHeap());
  winnerWaits = r.result == kings::FetchResult::Pending ? winnerWaits + 1 : 0;
  offline = r.result != kings::FetchResult::Ok && r.result != kings::FetchResult::Pending;
  if (r.result == kings::FetchResult::Ok) {
    if (r.following) tracked = r.game;   // in RAM only: flash keeps the pre-game copy
    else if (kings::rememberGame(tracked, r.game, nowEpoch())) prefs.putBytes("track", &tracked, sizeof tracked);
    applyGame(r.game);
  } else if (r.result == kings::FetchResult::Pending) {
    nextPollAt = millis() + POLL_LIVE_MS;
  } else {
    if (!haveGame) ui_show_boot(r.result == kings::FetchResult::NoWifi ? "NO WIFI \xC2\xB7 RETRYING" : "ESPN UNREACHABLE \xC2\xB7 RETRYING");
    nextPollAt = millis() + POLL_ERROR_MS;
  }
  ui_set_offline(offline);
}
#endif

// ---- touch -------------------------------------------------------------------
static bool setupScreenUp() {   // the WiFi instructions are showing: don't draw a game over them
#ifdef DEMO_MODE
  return false;
#else
  return wifiWatch.portal();
#endif
}
static void onTap() {
  beam_toggle();
  beamLitAt = millis();
  if (haveGame && !setupScreenUp()) ui_show_game(game, beam_is_lit());
}
static void onLongPress() { beam_cycle_brightness(); }

// ---- night dimming -----------------------------------------------------------
static void nightTick() {
  static uint32_t last = 0;
  if (millis() - last < 30000) return;
  last = millis();
  if (!nowEpoch()) return;   // clock not set yet
  time_t now = time(nullptr);
  struct tm lt;
  localtime_r(&now, &lt);
  bool night = (NIGHT_START_HOUR > NIGHT_END_HOUR)
                   ? (lt.tm_hour >= NIGHT_START_HOUR || lt.tm_hour < NIGHT_END_HOUR)
                   : (lt.tm_hour >= NIGHT_START_HOUR && lt.tm_hour < NIGHT_END_HOUR);
  ui_set_backlight(night ? BL_NIGHT : BL_DAY);
}

// ---- demo mode ---------------------------------------------------------------
#ifdef DEMO_MODE
static void demoTick() {
  static uint32_t phaseStart = 0;
  static int phase = -1;
  static GameState d;
  uint32_t now = millis();
  int wanted = ((now / 9000) % 3);
  if (wanted != phase) {
    phase = wanted;
    phaseStart = now;
    d = GameState{};
    strcpy(d.eventId, phase == 0 ? "demo-pre" : "demo-game");
    strcpy(d.us.abbr, TEAM_ABBR); strcpy(d.us.name, "Kings"); d.us.home = true;
    strcpy(d.them.abbr, "LAL"); strcpy(d.them.name, "Lakers");
    strcpy(d.dateUtc, "2026-10-06T02:00Z"); d.tipoffEpoch = 1791252000LL;
    strcpy(d.shortName, "LAL @ SAC");
    d.valid = true;
    if (phase == 0) { d.status = GameStatus::Pre; strcpy(d.detail, "10/5 - 7:00 PM"); }
    if (phase == 1) { d.status = GameStatus::Live; d.us.score = 98; d.them.score = 96; d.period = 4; strcpy(d.clock, "2:31"); strcpy(d.detail, "2:31 - 4th"); }
    if (phase == 2) { d.status = GameStatus::Post; d.completed = true; d.us.score = 112; d.them.score = 108; d.us.winner = true; strcpy(d.detail, "Final"); celebratedEvent[0] = 0; }
    applyGame(d);
  }
  if (phase == 1 && now - phaseStart > 3000 && d.us.score == 98) {   // a 3-pointer lands
    d.us.score = 101; strcpy(d.clock, "2:04");
    applyGame(d);
  }
}
#endif

// ---- WiFi --------------------------------------------------------------------
#ifndef DEMO_MODE
// Put the scoreboard back after a setup or status screen, or show a message if there is no game yet.
static void showGameOr(const char* msg) {
  if (!haveGame) { ui_show_boot(msg); return; }
  ui_show_game(game, beam_is_lit());
  ui_set_offline(offline);
}

static void onWifiUp() {
  if (wm.getConfigPortalActive()) wm.stopConfigPortal();   // it connected without the portal noticing
  networkSaved = true;
  wifiUpAt = millis();
  log_i("WiFi connected: %s", WiFi.localIP().toString().c_str());
  configTzTime(TZ_POSIX, NTP_SERVER);
  showGameOr("CONNECTED");
  nextPollAt = millis() + 1000;
}

static void networkTick() {
  if (wifiWatch.portal()) {
    wm.process();   // blocks for up to ~25 s while it tries a new password
    if (triedNetwork && WiFi.status() != WL_CONNECTED) {
      // Wrong password: stop retrying it, because each retry can drop the phone off the setup page.
      WiFi.disconnect();
      WiFi.enableSTA(false);
    }
    triedNetwork = false;
  }
  switch (wifiWatch.step(WiFi.status() == WL_CONNECTED, wm.getConfigPortalActive(), millis())) {
    case WifiEvent::Up:
      onWifiUp();
      break;
    case WifiEvent::OpenPortal:           // moved house, new router
      log_i("no WiFi: opening the setup portal");
      wm.setConfigPortalTimeout(portalTimeoutS(networkSaved));
      wm.startConfigPortal(WIFI_PORTAL_SSID);   // returns at once; the AP callback shows the instructions
      break;
    case WifiEvent::PortalClosed:         // nobody used it: the router may be back by now
      log_i("setup portal timed out: trying the saved network");
      WiFi.mode(WIFI_STA);
      WiFi.begin();
      offline = true;
      showGameOr("NO WIFI \xC2\xB7 RETRYING");
      nextPollAt = millis() + POLL_ERROR_MS;
      break;
    case WifiEvent::None:
      break;
  }

  kings::FetchReply reply;
  bool answered = kings::fetchFinished(reply);
  if (wifiWatch.portal()) return;         // the setup screen is up: an answer from before it is stale
  if (answered) finishPoll(reply);
  if (kings::fetchRunningMs() > FETCH_STUCK_MS) {
    log_e("fetch task hung: restarting");
    ESP.restart();
  }
  // Not during a request: finishPoll() would then replace the repoll below with a 10 minute wait.
  if (!timeSynced && nowEpoch() && !kings::fetchRunningMs()) {
    timeSynced = true;
    log_i("time synced");
    nextPollAt = millis();   // a poll made without the clock could not follow a live game
    if (haveGame) ui_show_game(game, beam_is_lit());
  }
  if (!kings::fetchRunningMs() && (int32_t)(millis() - nextPollAt) >= 0) startPoll();
}
#endif

// ---- arduino -----------------------------------------------------------------
// The binned 2024-25 play-by-play table linked into the image (platformio.ini embed_files).
extern const uint8_t winprobTableStart[] asm("_binary_data_winprob_train_bin_start");
extern const uint8_t winprobTableEnd[]   asm("_binary_data_winprob_train_bin_end");
// Coefficients in use: refit on boot from the table, else the compiled Python fit.
kings::WinProbCoef winprobCoef = kings::WINPROB_COMPILED;

static void trainWinProbOnBoot() {
  kings::WinProbFit fit;
  uint32_t t0 = millis();
  bool ok = kings::winProbTrain(winprobTableStart, winprobTableEnd - winprobTableStart, WINPROB_EPS, fit);
  uint32_t ms = millis() - t0;
  if (!ok) { log_w("win-prob refit failed, using compiled coefficients"); return; }
  winprobCoef = fit.coef;
  log_i("win-prob refit: %u plays in %u cells, %d iterations, %u ms: a=%.5f b_ms=%.5f b_s=%.5f b_m=%.5f (compiled %.5f %.5f %.5f %.5f)",
        fit.plays, fit.cells, fit.iterations, ms, fit.coef.a, fit.coef.b_ms, fit.coef.b_s, fit.coef.b_m,
        WINPROB_A, WINPROB_B_MS, WINPROB_B_S, WINPROB_B_M);
  char msg[48];
  snprintf(msg, sizeof msg, "TRAINED ON %u PLAYS IN %u MS", fit.plays, ms);
  ui_show_boot(msg);
  ui_flush();
  delay(1500);   // long enough to read; the flex is the point
}

void setup() {
  Serial.begin(115200);
  delay(100);
  log_i("Kings beam boot, heap %u", ESP.getFreeHeap());

  prefs.begin("kingsbeam", false);
  prefs.getString("celeb", celebratedEvent, sizeof celebratedEvent);
#ifndef DEMO_MODE
  // The size check drops a copy saved by firmware with a different GameState.
  if (prefs.getBytesLength("track") == sizeof tracked) prefs.getBytes("track", &tracked, sizeof tracked);
#endif

  ui_init();
  ui_show_boot("STARTING");
  ui_flush();
  trainWinProbOnBoot();
  beam_init();
  touch_init();
  touch_set_tap(onTap);
  touch_set_long_press(onLongPress);
  setenv("TZ", TZ_POSIX, 1);
  tzset();

#ifdef DEMO_MODE
  log_i("DEMO MODE: no WiFi");
  // pretend the clock is set so countdowns render
  struct timeval tv = {.tv_sec = 1791252000 - 2 * 86400 - 4 * 3600, .tv_usec = 0};
  settimeofday(&tv, nullptr);
#else
  kings::fetchTaskStart();
  WiFi.mode(WIFI_STA);
  networkSaved = wm.getWiFiIsSaved();
  wm.setConfigPortalBlocking(false);
  wm.setConnectTimeout(20);
  wm.setSaveConnectTimeout(20);   // the default, 60 s, would trip the watchdog on a mistyped password
  wm.setAPClientCheck(true);      // never close the portal while a phone is joined to it
  wm.setConfigPortalTimeout(portalTimeoutS(networkSaved));
  wm.setPreSaveConfigCallback([] { triedNetwork = true; });
  wm.setAPCallback([](WiFiManager*) {
    ui_show_wifi_setup(WIFI_PORTAL_SSID);
    ui_flush();
  });
  ui_show_boot("CONNECTING TO WIFI");
  ui_flush();
  if (!wm.autoConnect(WIFI_PORTAL_SSID)) wifiWatch.portalOpened();
#endif
  // Restart if the loop below ever stops coming around.
  esp_task_wdt_init(WATCHDOG_S, true);
  esp_task_wdt_add(nullptr);
}

void loop() {
  esp_task_wdt_reset();
  time_t now = time(nullptr);
  ui_tick(now);
  beam_tick();
  touch_tick();
  nightTick();

  // beam hold timeout after a win (or a manual light)
  if (beam_is_lit() && beamLitAt && millis() - beamLitAt > (uint32_t)BEAM_HOLD_HOURS * 3600000UL) {
    beam_set_mode(BeamMode::Off);
    beamLitAt = 0;
    if (haveGame && !setupScreenUp()) ui_show_game(game, false);
  }
#ifdef DEMO_MODE
  demoTick();
#else
  networkTick();
#endif
  delay(5);
}
