// When to open the WiFi setup portal, and when to stop waiting in it. Pure logic, no Arduino
// dependencies: main.cpp feeds it the link state and carries out what it returns.
#pragma once
#include <stdint.h>

constexpr uint32_t WIFI_LOST_MS    = 10UL * 60UL * 1000UL;   // link lost this long: offer setup again
constexpr uint32_t WIFI_RETRY_MS   = 2UL * 60UL * 1000UL;    // between portals, retry the saved network
constexpr uint16_t PORTAL_RETRY_S  = 180;                    // how long a portal waits if a network is saved

// WiFiManager's portal timeout. 0 = never: with no network saved there is nothing to go back to.
inline uint16_t portalTimeoutS(bool networkSaved) { return networkSaved ? PORTAL_RETRY_S : 0; }

enum class WifiEvent : uint8_t {
  None,
  Up,             // the link just came up: set the clock and poll
  OpenPortal,     // no link for too long: open the setup portal
  PortalClosed,   // the portal timed out: go back to the saved network
};

class WifiWatch {
 public:
  void portalOpened() { portal_ = true; }   // the portal was opened at boot, by autoConnect
  bool portal() const { return portal_; }

  // Call every loop. linked: WiFi is connected. portalOpen: WiFiManager still has its portal up.
  WifiEvent step(bool linked, bool portalOpen, uint32_t now) {
    if (linked) {
      bool isNews = !linked_ || portal_;
      linked_ = true;
      portal_ = false;
      waiting_ = false;
      return isNews ? WifiEvent::Up : WifiEvent::None;
    }
    linked_ = false;
    if (portal_) {
      if (portalOpen) return WifiEvent::None;
      portal_ = false;
      start(now, WIFI_RETRY_MS);
      return WifiEvent::PortalClosed;
    }
    if (!waiting_) start(now, WIFI_LOST_MS);
    if (now - since_ < patience_) return WifiEvent::None;
    portal_ = true;
    waiting_ = false;
    return WifiEvent::OpenPortal;
  }

 private:
  void start(uint32_t now, uint32_t patience) { waiting_ = true; since_ = now; patience_ = patience; }
  bool linked_ = false, portal_ = false, waiting_ = false;
  uint32_t since_ = 0, patience_ = 0;
};
