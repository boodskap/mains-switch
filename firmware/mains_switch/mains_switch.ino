// Mains switch: Seeed XIAO nRF52840 + Wio-SX1262 + a transistor for the 5 V coil of a ready relay
// module, a button and a light.
//
// UNCERTIFIED PROOF OF CONCEPT. No mains voltage comes near this board: the relay sits in its own
// rated enclosure, wired by an electrician. Not for heaters, medical equipment or anything that is
// dangerous when it starts or stops unattended.
//
// The load is off after every start and every power cut, and only a new order switches it on. The
// rules for that are in switch_logic.h. The coil, the button and the time limits have a task of
// their own, so that they also work while the radio is busy. Radio, LoRaWAN and settings are in
// sensor_node.h, which every sensor product shares.
#include "sensor_node.h"

#include "coil_check.h"
#include "switch_logic.h"

// The coil's lower end, through 47k, with 100k to GND. The XIAO's D0 pin must not reach the radio
// board, which has 10k from D0 to 3V3: see the README.
constexpr uint8_t PIN_SENSE = D0;
constexpr uint8_t PIN_COIL = D6;    // 1k to the transistor's base, and the light
constexpr uint8_t PIN_BUTTON = D7;  // to GND

constexpr uint32_t POWER_STEADY_MS = 1000;  // the charger's 5 V count after this long
constexpr uint32_t PRESS_MS = 40;
constexpr uint32_t TRY_EVERY_MS = 10000;  // while off, try the transistor this often
constexpr uint32_t TRY_US = 100;          // a relay needs some milliseconds to move

// What the reports are about
struct State {
  bool on, power;
  load::CoilFault fault;
  bool operator==(const State& other) const { return on == other.on && power == other.power && fault == other.fault; }
};

// Shared by both tasks: only touch these between taskENTER_CRITICAL and taskEXIT_CRITICAL.
load::Switch theSwitch;
load::CoilFault coilFault = load::CoilFault::kNone;
uint32_t onSince = 0, heardAt = 0;
bool powerSteady = false;

State state() {
  taskENTER_CRITICAL();
  const State now = {theSwitch.on(), powerSteady, coilFault};
  taskEXIT_CRITICAL();
  return now;
}

// ---------- The task for coil, button and time limits ----------

bool chargerGives5V() { return NRF_POWER->USBREGSTATUS & POWER_USBREGSTATUS_VBUSDETECT_Msk; }

// True once for each press, as soon as the button is down.
bool pressedNow(uint32_t now) {
  static load::Lasting down;
  static bool counted = false;
  const bool isDown = down(digitalRead(PIN_BUTTON) == LOW, now, PRESS_MS);
  const bool fresh = isDown && !counted;
  counted = isDown;
  return fresh;
}

// Whether it has been on for as long as it may.
bool timeIsUp(uint32_t now) {
  int32_t minutes = setting(sensorlink::kMaxRunMin);
  if (!sensorlink::settingInRange(sensorlink::kMaxRunMin, minutes)) minutes = 1;
  if (now - onSince >= static_cast<uint32_t>(minutes) * 60000UL) return true;
  // A LoRaWAN gateway answers seldom, so there only the first limit counts.
  return settings.link == kHomeReceiver && now - onSince >= LOST_CONTACT_MS && now - heardAt >= LOST_CONTACT_MS;
}

// Switches the transistor on for a moment and looks whether D0 follows. If it doesn't, nothing here
// could tell a working coil from a broken one. Call it only while the coil is off.
bool pinFollows() {
  for (int i = 0; i < 3; i++) {
    digitalWrite(PIN_COIL, HIGH);
    delayMicroseconds(TRY_US);
    const bool low = digitalRead(PIN_SENSE) == LOW;
    digitalWrite(PIN_COIL, LOW);
    if (low) return true;
    delayMicroseconds(TRY_US);
  }
  return false;
}

void coilTick() {
  static load::Lasting powerLasts;
  static load::CoilCheck check;
  static bool driven = false;
  static uint32_t triedAt = 0;
  const uint32_t now = millis();
  const bool power = powerLasts(chargerGives5V(), now, POWER_STEADY_MS);
  const load::CoilFault fault = check.look(power, driven, digitalRead(PIN_SENSE) == HIGH, now);
  const bool pressed = pressedNow(now);
  if (!power) triedAt = now - TRY_EVERY_MS;  // try as soon as the charger is back

  taskENTER_CRITICAL();
  powerSteady = power;
  coilFault = fault;
  theSwitch.power(power);
  const bool wasOn = theSwitch.on();
  // Switching off here counts as a press, so that an order on its way does not undo it.
  if (wasOn ? pressed || fault != load::CoilFault::kNone || timeIsUp(now) : pressed && fault == load::CoilFault::kNone) theSwitch.button();
  if (theSwitch.on() && !wasOn) onSince = now;
  // Try before each switching on, and now and then while off. No interruption may stretch it.
  if (power && !driven && fault == load::CoilFault::kNone && (theSwitch.on() || now - triedAt >= TRY_EVERY_MS)) {
    triedAt = now;
    if (!pinFollows()) {
      coilFault = check.stayedHigh();
      if (theSwitch.on()) theSwitch.button();
    }
  }
  driven = theSwitch.on();
  digitalWrite(PIN_COIL, driven ? HIGH : LOW);
  taskEXIT_CRITICAL();
}

// If this task ever stops, the chip starts again after two minutes, with the load off. Uploading a
// new program has to fit into that time too, because the watchdog goes on through a restart.
void startWatchdog() {
  NRF_WDT->CONFIG = WDT_CONFIG_SLEEP_Run << WDT_CONFIG_SLEEP_Pos;
  NRF_WDT->CRV = 120 * 32768 - 1;
  NRF_WDT->RREN = WDT_RREN_RR0_Msk;
  NRF_WDT->TASKS_START = 1;
}

void coilTask() {
  coilTick();
  NRF_WDT->RR[0] = WDT_RR_RR_Reload;
  delay(chargerGives5V() ? 20 : 200);  // nothing can be on without the charger, so spare the battery
}

// ---------- What sensor_node.h asks for ----------

State measured = {}, told = {};
bool everTold = false;
bool wasInNetwork = false;

void prepareSensor() {
  digitalWrite(PIN_COIL, LOW);
  pinMode(PIN_COIL, OUTPUT);
  pinMode(PIN_SENSE, INPUT);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
}

bool reportNow() { return !everTold || !(state() == told); }

// The setting switch_on always says what is true. If the answer changes it, that is an order.
void showState(bool on) {
  if (settings.product.change(sensorlink::kSwitchOn, on)) describeNext = true;
}

void measure(sensorlink::Report& report, float) {
  measured = state();
  if (setting(sensorlink::kSwitchOn) != measured.on) showState(measured.on);
  report.values.add(sensorlink::kSwitchedOn, measured.on);
  report.values.add(sensorlink::kSensorFault, measured.fault != load::CoilFault::kNone);
  report.values.add(sensorlink::kMainsOn, measured.power);

  if (settings.link != kLorawan) return;
  // Until an answer has shown that no old order is waiting, ask the network for one each time.
  wasInNetwork = lorawan.isActivated();
  taskENTER_CRITICAL();
  const bool ready = theSwitch.ready();
  taskEXIT_CRITICAL();
  if (measured.power && !ready) silentUplinks += LINK_CHECK_EVERY - silentUplinks % LINK_CHECK_EVERY;
}

void reported(bool delivered) {
  if (!delivered) return;
  told = measured;
  everTold = true;
  // Over LoRaWAN "delivered" only means sent. After an answer the count of silent ones is 1.
  const bool answered = settings.link != kLorawan || (wasInNetwork && silentUplinks == 1);
  const bool wantOn = setting(sensorlink::kSwitchOn);
  const uint32_t now = millis();
  bool obeyed = true;
  taskENTER_CRITICAL();
  if (answered) heardAt = now;
  if (wantOn != measured.on) {
    const bool wasOn = theSwitch.on();
    obeyed = !(wantOn && coilFault != load::CoilFault::kNone) && theSwitch.order(wantOn);
    if (theSwitch.on() && !wasOn) onSince = now;
  } else if (answered && !wantOn) {
    theSwitch.quietAnswer();
  }
  taskEXIT_CRITICAL();
  if (!obeyed) LOG("Refused to switch on: no power, a fault, or an old order\n");
}

void setup() {
  beginNode();
  showState(false);  // a saved order does not count after a start
  startWatchdog();
  Scheduler.startLoop(coilTask, 1024, TASK_PRIO_NORMAL, "coil");
}

void loop() { runNode(); }
