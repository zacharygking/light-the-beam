// Kings "Light the Beam" scoreboard — build-time configuration
#pragma once

// ---- Team --------------------------------------------------------------------
#define TEAM_ABBR        "SAC"
#define TEAM_SLUG        "sac"          // ESPN team slug in the URL
#define ESPN_URL         "https://site.api.espn.com/apis/site/v2/sports/basketball/nba/teams/" TEAM_SLUG
// The team feed drops a game at tipoff, so a game in progress is followed by ID here (game_tracker.h).
#define CORE_URL         "https://sports.core.api.espn.com/v2/sports/basketball/leagues/nba"
// ESPN's edge (Akamai) returns 403 to browser-looking user agents from non-browser clients.
// The stock ESP32 HTTPClient UA passes, so we send that and never spoof a browser.
#define ESPN_USER_AGENT  "ESP32HTTPClient"

// ---- Time --------------------------------------------------------------------
#define TZ_POSIX         "PST8PDT,M3.2.0,M11.1.0"   // America/Los_Angeles
#define NTP_SERVER       "pool.ntp.org"
#define CLOCK_WAIT_MS    20000                  // hold the first poll this long for the clock to be set

// ---- Poll cadence (ms) -------------------------------------------------------
#define POLL_PRE_MS          (10UL * 60UL * 1000UL)  // next game far away
#define POLL_PRE_SOON_MS     (30UL * 1000UL)         // within PRE_SOON_WINDOW of tipoff
#define POLL_LIVE_MS         (20UL * 1000UL)
#define POLL_POST_MS         (5UL * 60UL * 1000UL)
#define POLL_ERROR_MS        (60UL * 1000UL)
#define PRE_SOON_WINDOW_S    (20L * 60L)             // seconds before tipoff to speed up
#define HTTP_TIMEOUT_MS      15000
#define TLS_TIMEOUT_S        15                      // the library default is 120 s
#define FETCH_STUCK_MS       (3UL * 60UL * 1000UL)   // a fetch this slow is hung: restart
#define WATCHDOG_S           60                      // the main loop froze this long: restart

// ---- Beam (WS2812B strip) ----------------------------------------------------
#define BEAM_PIN             44      // "RXD" on the UART plug (5V, GND, TXD, RXD). TXD prints at boot: don't use it
#define BEAM_NUM_LEDS        14      // 14 x 16.67 mm = 233 mm of strip inside the 250 mm tube
#define BEAM_MAX_BRIGHTNESS  128     // 0-255
#define BEAM_MAX_MA          500     // strip and board share the board's 1 A input diode (D8)
#define BEAM_HOLD_HOURS      12      // stay lit this long after a win (or until tapped off)
#define BEAM_PURPLE          0x5A2D81
#define BEAM_PURPLE_BRIGHT   0x8A4DD0

// ---- Display / touch (Freenove FNK0104B) --------------------------------------
#define SCREEN_W             320
#define SCREEN_H             240
#define SCREEN_FLIP          0       // 0: USB on the right, as in the plinth. 1 turns the picture 180 degrees
#define TFT_BL_PIN           45
#define TOUCH_SDA            16
#define TOUCH_SCL            15
#define TOUCH_RST            18
#define BOARD_LED_PIN        42      // the board's own RGB LED, on its back; kept dark

// ---- Night dimming -----------------------------------------------------------
#define NIGHT_START_HOUR     23
#define NIGHT_END_HOUR       7
#define BL_DAY               255
#define BL_NIGHT             25

// ---- WiFi portal -------------------------------------------------------------
#define WIFI_PORTAL_SSID     "KingsBeam-Setup"
