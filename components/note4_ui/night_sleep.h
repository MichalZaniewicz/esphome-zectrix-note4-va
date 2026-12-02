#pragma once
// Deep sleep through the night (core.yaml: "Sleep at night" switch, script
// night_sleep). The chip is off but for its RTC domain; the e-paper keeps the
// last picture without power. What wakes it:
//   - the PCF8563 alarm (INT on GPIO5) at the end of the night,
//   - the OK button (GPIO0) or DOWN (GPIO18),
//   - USB plugged in (the charger's CHRG line, GPIO2, goes low),
//   - and a backup timer a few minutes after the alarm, in case it fails.
// Waking is a normal boot: the firmware starts from scratch.
//
// The power latch (GPIO17) is an RTC pin held high since boot (core.yaml
// on_boot), and RTC holds last through deep sleep, so the board stays on.
#include "esphome/core/defines.h"
#ifdef USE_I2C
#include <cstdint>
#include <ctime>
#include <string>
#include "esphome/components/i2c/i2c_bus.h"
#include "esphome/core/time.h"

namespace esphome {
namespace note4_ui {
namespace night_sleep {

// First thing at boot (core.yaml on_boot, before any component): releases the
// pins sleep left in the RTC domain or held, so their drivers can take them.
void on_boot();
// Why this boot happened: "alarm", "button", "usb", "timer", or "" (power on,
// reset, OTA, crash - anything but waking from night sleep).
const std::string &wake_reason();

// PCF8563 alarm (it keeps UTC, like ESPHome's pcf8563 component): fires at the
// next HH:MM UTC, and the interrupt stays low until cleared.
bool rtc_alarm_set(i2c::I2CBus *bus, int hour_utc, int minute_utc);
bool rtc_alarm_clear(i2c::I2CBus *bus);

// The next local `hour`:00 after `now` (today or tomorrow), as a timestamp.
time_t next_local_hour(const ESPTime &now, int hour);

// Empty if every wake pin is at rest (high); otherwise which one is not, as a
// sleep entered then would end at once.
std::string wake_pins_busy();

// Shuts ESPHome down (Wi-Fi, API) and sleeps until a wake source fires or
// `max_sleep_s` passes. Does not return.
[[noreturn]] void enter(uint32_t max_sleep_s);

}  // namespace night_sleep
}  // namespace note4_ui
}  // namespace esphome
#endif
