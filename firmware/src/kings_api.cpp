#include "kings_api.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include "config.h"
#include "kings_parse.h"
#include "game_tracker.h"

namespace kings {

const char* fetchResultName(FetchResult r) {
  switch (r) {
    case FetchResult::Ok: return "ok";
    case FetchResult::NoWifi: return "no-wifi";
    case FetchResult::HttpError: return "http-error";
    case FetchResult::ParseError: return "parse-error";
    case FetchResult::Pending: return "pending";
  }
  return "?";
}

// One HTTPS connection to one ESPN host. Consecutive get()s reuse it, so only the first pays for TLS.
class EspnClient {
 public:
  EspnClient() {
    // ESPN's cert chain rotates; pinning it would brick the display on a rotation. This is a
    // desk toy reading public scores, so we accept the risk of an unverified TLS peer.
    client_.setInsecure();
    client_.setTimeout(HTTP_TIMEOUT_MS / 1000);
    client_.setHandshakeTimeout(TLS_TIMEOUT_S);
    http_.setReuse(true);
    http_.setTimeout(HTTP_TIMEOUT_MS);
  }
  bool get(const char* url, String& body, int* httpCode) {
    if (!http_.begin(client_, url)) return false;
    http_.setUserAgent(ESPN_USER_AGENT);   // see config.h: browser-like UAs get a 403
    http_.addHeader("Accept", "application/json");
    http_.addHeader("Accept-Encoding", "identity");   // a Content-Length body avoids StreamString regrowth on chunked replies
    int code = http_.GET();
    if (httpCode) *httpCode = code;
    bool ok = code == HTTP_CODE_OK;
    if (ok) body = http_.getString();   // de-chunks if needed
    else log_w("ESPN GET %s -> %d", url, code);
    http_.end();
    return ok;
  }

 private:
  WiFiClientSecure client_;   // declared first: HTTPClient's destructor still uses it
  HTTPClient http_;
};

FetchResult fetchNext(GameState& out, int* httpCode) {
  if (WiFi.status() != WL_CONNECTED) return FetchResult::NoWifi;
  EspnClient espn;
  String body;   // ~21 KB, fits comfortably in heap
  if (!espn.get(ESPN_URL, body, httpCode)) return FetchResult::HttpError;
  log_i("ESPN body %u bytes, heap %u (max block %u)", body.length(), ESP.getFreeHeap(), ESP.getMaxAllocHeap());
  GameState parsed;
  if (!parseGameState(body, parsed, TEAM_ABBR)) {
    log_w("ESPN parse failed");
    return FetchResult::ParseError;
  }
  out = parsed;
  return FetchResult::Ok;
}

FetchResult fetchTracked(const GameState& tracked, GameState& out, int waits, int* httpCode) {
  if (WiFi.status() != WL_CONNECTED) return FetchResult::NoWifi;
  EspnClient espn;
  auto get = [&](const char* path, String& body) {
    char url[192];
    snprintf(url, sizeof url, "%s%s", CORE_URL, path);
    return espn.get(url, body, httpCode);
  };
  return followGame<String>(get, tracked, out, waits);
}

// ---- the fetch task ----
// Jobs and replies are copied through one-slot queues, so the two tasks never share a GameState.
static QueueHandle_t jobs = nullptr, replies = nullptr;
static bool busy = false;          // main loop only
static uint32_t startedAt = 0;     // main loop only

static void fetchTask(void*) {
  FetchJob job;
  for (;;) {
    xQueueReceive(jobs, &job, portMAX_DELAY);
    FetchReply reply;
    reply.following = job.following;
    reply.result = job.following ? fetchTracked(job.tracked, reply.game, job.waits, &reply.httpCode)
                                 : fetchNext(reply.game, &reply.httpCode);
    log_i("fetch task: %u bytes of stack never used", uxTaskGetStackHighWaterMark(nullptr));
    xQueueOverwrite(replies, &reply);
  }
}

void fetchTaskStart() {
  jobs = xQueueCreate(1, sizeof(FetchJob));
  replies = xQueueCreate(1, sizeof(FetchReply));
  // Core 0, beside the WiFi stack; the Arduino loop (screen, touch, beam) has core 1 to itself.
  xTaskCreatePinnedToCore(fetchTask, "fetch", 12 * 1024, nullptr, 1, nullptr, 0);
}

bool fetchBegin(const FetchJob& job) {
  if (busy) return false;
  busy = true;
  startedAt = millis();
  xQueueOverwrite(jobs, &job);
  return true;
}

bool fetchFinished(FetchReply& reply) {
  if (!busy || xQueueReceive(replies, &reply, 0) != pdTRUE) return false;
  busy = false;
  return true;
}

uint32_t fetchRunningMs() { return busy ? millis() - startedAt : 0; }

}  // namespace kings
