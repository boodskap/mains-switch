// Runs the sketch itself against a pretend charger, coil, button and receiver: tests/run.sh
#include <cstdio>
#include <initializer_list>

#include "mains_switch.ino"

uint32_t fakeMs = 0;
FakePower fakePower = {0};
FakeWatchdog fakeWatchdog = {};
FakeScheduler Scheduler;
Settings settings;
bool describeNext = false;
uint16_t silentUplinks = 0;
FakeLorawan lorawan;

static bool pressed = false, pinCoil = false, leadBroken = false, transistorShorted = false, transistorDead = false;
static bool d0PulledUp = false;  // the XIAO's D0 pin was not cut
static bool closed = false;      // the relay was on for longer than a try
static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

static bool powered() { return fakePower.USBREGSTATUS; }
static bool conducts() { return transistorShorted || (pinCoil && !transistorDead); }
static bool relayOn() { return powered() && !leadBroken && conducts(); }
void digitalWrite(uint8_t pin, uint8_t level) { if (pin == PIN_COIL) pinCoil = level; }
int digitalRead(uint8_t pin) {
  if (pin == PIN_BUTTON) return pressed ? LOW : HIGH;
  if (d0PulledUp) return HIGH;
  return powered() && !leadBroken && !conducts() ? HIGH : LOW;
}

static void run(uint32_t ms) {
  const uint32_t until = fakeMs + ms;
  while (static_cast<int32_t>(until - fakeMs) > 0) {
    coilTask();
    closed |= relayOn();
  }
}
static void press() {
  pressed = true;
  run(100);
  pressed = false;
  run(100);
}

// The receiver: keeps an order until the switch confirms it, and gives up after five tries, as the
// real one does.
static struct Receiver {
  int wanted = -1, tries = 0, on = -1, fault = -1, mains = -1;
  bool there = true;
  void ask(int on) { wanted = on; tries = 0; }

  void round(void (*during)() = nullptr) {
    sensorlink::Report report;
    measure(report, 25);
    if (during) during();  // something happens while the radio is busy
    if (!there) return reported(false);
    on = report.values.get(sensorlink::kSwitchedOn, -1);
    fault = report.values.get(sensorlink::kSensorFault, -1);
    mains = report.values.get(sensorlink::kMainsOn, -1);
    const int told = setting(sensorlink::kSwitchOn);
    CHECK(told == on || during);
    if (describeNext && (wanted == told || tries >= 5)) wanted = -1;
    describeNext = false;
    if (wanted >= 0) {
      tries++;
      describeNext = true;
      settings.product.change(sensorlink::kSwitchOn, wanted);
    }
    reported(true);
    run(100);
  }
} receiver;

static void start(bool power = true) {
  fakePower.USBREGSTATUS = power;
  leadBroken = transistorShorted = transistorDead = d0PulledUp = pressed = false;
  settings.link = kHomeReceiver;
  silentUplinks = 0;
  lorawan.in = true;
  receiver = {};
  theSwitch = load::Switch();
  // A real restart also clears the task's own variables: a moment without the charger does that.
  fakePower.USBREGSTATUS = false;
  run(500);
  fakePower.USBREGSTATUS = power;
  setup();
  CHECK(!relayOn());
  run(3000);
}

int main() {
  // Off after a start, although "on" was saved. The first answer without an order makes it ready.
  start();
  CHECK(!relayOn());
  receiver.round();
  CHECK(receiver.on == 0 && receiver.fault == 0 && receiver.mains == 1 && !relayOn());
  CHECK(!reportNow());
  receiver.ask(1);
  receiver.round();
  CHECK(relayOn() && reportNow());
  receiver.round();
  CHECK(receiver.on == 1 && receiver.wanted == -1 && relayOn());
  receiver.ask(0);
  receiver.round();
  CHECK(!relayOn());

  // An order that waited since before the start is refused, however often it comes. A new one counts.
  start();
  receiver.ask(1);
  for (int i = 0; i < 6; i++) {
    receiver.round();
    CHECK(!relayOn());
  }
  CHECK(receiver.wanted == -1);
  receiver.round();
  receiver.ask(1);
  receiver.round();
  CHECK(relayOn());

  // A power cut switches off, and it stays off when the power is back, also with an old order.
  fakePower.USBREGSTATUS = 0;
  run(400);
  CHECK(!pinCoil);
  fakePower.USBREGSTATUS = 1;
  run(5000);
  CHECK(!relayOn());
  receiver.ask(1);
  receiver.round();
  CHECK(!relayOn());

  // On battery nothing switches it on: not the button and not an order.
  start(false);
  receiver.round();
  press();
  CHECK(!pinCoil && receiver.mains == 0 && receiver.fault == 0);
  receiver.ask(1);
  receiver.round();
  CHECK(!pinCoil);

  // The button works without the receiver, both ways.
  start();
  press();
  CHECK(relayOn());
  receiver.round();
  CHECK(receiver.on == 1);
  press();
  CHECK(!relayOn());
  // Holding it down is one press.
  pressed = true;
  run(5000);
  CHECK(relayOn());
  pressed = false;
  run(100);

  // Whoever switches off at the button is not overruled by an order on its way.
  receiver.round();
  receiver.round();
  receiver.ask(1);
  receiver.round([] { press(); });
  CHECK(!relayOn());
  receiver.ask(1);
  receiver.round();
  CHECK(!relayOn());
  // Nor does an answer to the old state undo a press that switched on.
  start();
  receiver.round();
  receiver.round([] { press(); });
  CHECK(relayOn());

  // It switches off by itself after the longest run, and the receiver hears of it.
  start();
  settings.product.change(sensorlink::kMaxRunMin, 30);
  receiver.round();
  receiver.ask(1);
  receiver.round();
  for (int i = 0; i < 29; i++) {
    run(60000);
    receiver.round();
  }
  CHECK(relayOn());
  run(120000);
  CHECK(!relayOn());
  receiver.round();
  CHECK(receiver.on == 0 && receiver.wanted == -1);

  // Without the receiver it switches off after 15 minutes.
  start();
  receiver.round();
  receiver.ask(1);
  receiver.round();
  receiver.there = false;
  run(14 * 60000);
  receiver.round();
  CHECK(relayOn());
  run(2 * 60000);
  CHECK(!relayOn());

  // A broken lead is told, and blocks switching on until the charger was unplugged.
  start();
  leadBroken = true;
  run(1000);
  CHECK(reportNow());
  receiver.round();
  CHECK(receiver.fault == 1);
  leadBroken = false;
  run(1000);
  press();
  CHECK(!relayOn());
  receiver.round();
  receiver.ask(1);
  receiver.round();
  CHECK(!relayOn());
  fakePower.USBREGSTATUS = 0;
  run(1000);
  fakePower.USBREGSTATUS = 1;
  run(2000);
  receiver.ask(-1);
  receiver.round();
  CHECK(receiver.fault == 0);
  press();
  CHECK(relayOn());

  // A transistor that stays on, and one that does not switch, are told.
  start();
  transistorShorted = true;
  run(1000);
  receiver.round();
  CHECK(receiver.fault == 1);
  start();
  transistorDead = true;
  press();
  run(1000);
  receiver.round();
  CHECK(receiver.fault == 1 && receiver.on == 0 && !pinCoil);

  // The same if it fails while the load is on.
  start();
  press();
  CHECK(relayOn());
  transistorDead = true;
  run(1000);
  receiver.round();
  CHECK(receiver.fault == 1 && receiver.on == 0 && !pinCoil);

  // D0 not cut, so it always reads high: a fault before anybody switches on, and the relay never moves.
  for (const bool byButton : {true, false}) {
    start(false);
    d0PulledUp = true;
    closed = false;
    fakePower.USBREGSTATUS = 1;
    run(2000);
    receiver.round();
    CHECK(receiver.fault == 1 && receiver.on == 0);
    if (byButton) press();
    else receiver.ask(1);
    for (int i = 0; i < 3; i++) receiver.round();
    CHECK(!closed && !pinCoil && receiver.on == 0 && receiver.fault == 1);
  }
  // If it starts later, the next order finds it first. So does the regular try, without an order.
  for (const bool order : {true, false}) {
    start();
    receiver.round();
    d0PulledUp = true;
    closed = false;
    if (order) press();
    else run(11000);
    receiver.round();
    CHECK(!closed && receiver.fault == 1 && receiver.on == 0);
  }
  // It starts while the load is on: off within a second.
  start();
  press();
  d0PulledUp = true;
  run(1000);
  receiver.round();
  CHECK(!relayOn() && receiver.fault == 1);
  // A healthy unit is not disturbed by the tries: the relay stays still, without a fault.
  start();
  closed = false;
  run(60000);
  receiver.round();
  CHECK(!closed && receiver.fault == 0);

  // LoRaWAN: sent is not heard. Only a real answer without an order makes it ready.
  start();
  settings.link = kLorawan;
  const auto uplink = [](bool heard, int order) {
    sensorlink::Report report;
    measure(report, 25);
    CHECK(theSwitch.ready() || silentUplinks % LINK_CHECK_EVERY == 0);
    silentUplinks++;
    if (heard) silentUplinks = 1;
    if (heard && order >= 0) settings.product.change(sensorlink::kSwitchOn, order);
    reported(true);
    run(100);
  };
  uplink(false, -1);
  uplink(true, 1);
  CHECK(!relayOn());
  uplink(true, -1);
  uplink(true, 1);
  CHECK(relayOn());
  // There, silence does not switch it off, but the longest run does.
  run(60 * 60000);
  CHECK(relayOn());
  run(3 * 60 * 60000);
  CHECK(!relayOn());

  // The clock may pass its end while it is on.
  fakeMs = UINT32_MAX - 5 * 60000;
  start();
  press();
  run(10 * 60000);
  CHECK(relayOn());
  run(6 * 60000);
  CHECK(!relayOn());

  CHECK(fakeWatchdog.TASKS_START == 1 && fakeWatchdog.RR[0] == WDT_RR_RR_Reload);
  if (!failures) std::printf("sketch: all checks passed\n");
  return failures != 0;
}
