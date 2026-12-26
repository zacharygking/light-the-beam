// Host-side tests for when the WiFi setup portal opens and closes (firmware/src/wifi_watch.h).
//   pio test -e native
#include <unity.h>
#include "wifi_watch.h"

static const uint32_t MIN = 60UL * 1000UL;

#define EXPECT(event, w, linked, open, now) TEST_ASSERT_EQUAL((int)WifiEvent::event, (int)(w).step(linked, open, now))

void test_link_up_is_reported_once() {
  WifiWatch w;
  EXPECT(Up, w, true, false, 1000);
  EXPECT(None, w, true, false, 1005);
  EXPECT(None, w, true, false, 60 * MIN);
}

void test_short_dropout_reconnects_without_a_portal() {
  WifiWatch w;
  EXPECT(Up, w, true, false, 0);
  for (uint32_t t = 1 * MIN; t < 10 * MIN; t += 5000) EXPECT(None, w, false, false, t);
  EXPECT(Up, w, true, false, 10 * MIN);
}

void test_each_dropout_gets_the_full_wait() {
  WifiWatch w;
  EXPECT(Up, w, true, false, 0);
  EXPECT(None, w, false, false, 1 * MIN);
  EXPECT(None, w, false, false, 10 * MIN);   // 9 min down
  EXPECT(Up, w, true, false, 10 * MIN + 5);
  EXPECT(None, w, false, false, 11 * MIN);
  EXPECT(None, w, false, false, 20 * MIN);   // 9 min down again: the first 9 don't count
  EXPECT(OpenPortal, w, false, false, 21 * MIN);
}

void test_long_outage_opens_the_portal() {
  WifiWatch w;
  EXPECT(Up, w, true, false, 0);
  EXPECT(None, w, false, false, 1 * MIN);
  EXPECT(None, w, false, false, 11 * MIN - 1);
  EXPECT(OpenPortal, w, false, false, 11 * MIN);
  TEST_ASSERT_TRUE(w.portal());
  EXPECT(None, w, false, true, 11 * MIN + 5);   // told once, not every loop
}

void test_first_setup_from_the_boot_portal() {
  WifiWatch w;
  w.portalOpened();
  for (uint32_t t = 0; t < 120 * MIN; t += MIN) EXPECT(None, w, false, true, t);   // waits as long as it takes
  EXPECT(Up, w, true, false, 120 * MIN);
  TEST_ASSERT_FALSE(w.portal());
}

// A power cut: the board is up before the router. It must get back online by itself.
void test_router_slower_than_the_board() {
  WifiWatch w;
  w.portalOpened();                             // autoConnect failed
  EXPECT(None, w, false, true, 1 * MIN);
  EXPECT(PortalClosed, w, false, false, 3 * MIN);
  TEST_ASSERT_FALSE(w.portal());
  EXPECT(None, w, false, false, 3 * MIN + 5);
  EXPECT(Up, w, true, false, 4 * MIN);
}

// A new router: the saved network never comes back, so setup has to keep being offered.
void test_portal_and_retry_alternate() {
  WifiWatch w;
  w.portalOpened();
  uint32_t t = 0;
  for (int round = 0; round < 5; ++round) {
    EXPECT(None, w, false, true, t += 1 * MIN);
    EXPECT(PortalClosed, w, false, false, t += 2 * MIN);
    EXPECT(None, w, false, false, t += 2 * MIN - 1);
    EXPECT(OpenPortal, w, false, false, t += 1);
  }
}

void test_works_across_the_millis_rollover() {   // every 49.7 days
  WifiWatch w;
  const uint32_t start = 0u - 5 * MIN;
  EXPECT(Up, w, true, false, start - MIN);
  EXPECT(None, w, false, false, start);
  EXPECT(None, w, false, false, start + 10 * MIN - 1);
  EXPECT(OpenPortal, w, false, false, start + 10 * MIN);
}

void test_portal_never_times_out_without_a_saved_network() {
  TEST_ASSERT_EQUAL(0, portalTimeoutS(false));
  TEST_ASSERT_EQUAL(PORTAL_RETRY_S, portalTimeoutS(true));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_link_up_is_reported_once);
  RUN_TEST(test_short_dropout_reconnects_without_a_portal);
  RUN_TEST(test_each_dropout_gets_the_full_wait);
  RUN_TEST(test_long_outage_opens_the_portal);
  RUN_TEST(test_first_setup_from_the_boot_portal);
  RUN_TEST(test_router_slower_than_the_board);
  RUN_TEST(test_portal_and_retry_alternate);
  RUN_TEST(test_works_across_the_millis_rollover);
  RUN_TEST(test_portal_never_times_out_without_a_saved_network);
  return UNITY_END();
}
