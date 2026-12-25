// Stands in for the shared sensor_node.h: settings, and no radio. The test plays the receiver.
#pragma once
#include "Arduino.h"
#include "config.h"
#include "sensor_link.h"

#define LOG(...) do {} while (0)
enum Link : uint8_t { kHomeReceiver = 0, kLorawan = 1 };
struct Settings {
  uint8_t link = kHomeReceiver;
  sensorlink::Items<sensorlink::kMaxSettings> product;
};
extern Settings settings;
extern bool describeNext;
extern uint16_t silentUplinks;
constexpr uint16_t LINK_CHECK_EVERY = 24;
struct FakeLorawan { bool in = true; bool isActivated() const { return in; } };
extern FakeLorawan lorawan;

void prepareSensor();
void measure(sensorlink::Report& report, float chipC);
bool reportNow();
void reported(bool delivered);

inline int32_t setting(uint8_t code) { return settings.product.get(code, 0); }
// Pretends that an old order was saved in the flash before the start
inline void beginNode() {
  prepareSensor();
  settings.product.count = 0;
  for (const sensorlink::Item& item : PRODUCT_SETTINGS) settings.product.add(item.code, item.value);
  settings.product.change(sensorlink::kSwitchOn, 1);
}
inline void runNode() {}
