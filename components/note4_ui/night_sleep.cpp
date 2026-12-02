#include "night_sleep.h"
#ifdef USE_I2C
#include "driver/gpio.h"
#include "driver/rtc_io.h"
#include "esp_sleep.h"
#include "esphome/core/application.h"
#include "esphome/core/log.h"

namespace esphome {
namespace note4_ui {
namespace night_sleep {

static const char *const TAG = "night_sleep";

// RTC-capable pins (GPIO0-21 on the S3) that end the sleep when pulled low.
// UP (GPIO39) is not an RTC pin, so it cannot wake the chip.
static const gpio_num_t PIN_OK = GPIO_NUM_0;
static const gpio_num_t PIN_CHRG = GPIO_NUM_2;   // charger: low while charging
static const gpio_num_t PIN_RTC_INT = GPIO_NUM_5;
static const gpio_num_t PIN_DOWN = GPIO_NUM_18;
static const gpio_num_t WAKE_PINS[] = {PIN_OK, PIN_CHRG, PIN_RTC_INT, PIN_DOWN};

// Loads switched off for the night, held there through the sleep.
static const gpio_num_t PIN_AMP = GPIO_NUM_46;   // speaker amplifier enable
static const gpio_num_t PIN_EPD_POWER = GPIO_NUM_6;

static const uint8_t PCF8563_ADDR = 0x51;
static const uint8_t REG_CONTROL_2 = 0x01;
static const uint8_t REG_MINUTE_ALARM = 0x09;
static const uint8_t CTRL2_AIE = 0x02;  // alarm interrupt enable
static const uint8_t CTRL2_TF = 0x04;   // timer flag: written as 1 it is left as it is
static const uint8_t CTRL2_AF = 0x08;   // alarm flag: written as 0 it is cleared
static const uint8_t ALARM_OFF = 0x80;

static std::string reason;

void on_boot() {
  const esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  if (cause == ESP_SLEEP_WAKEUP_EXT1) {
    const uint64_t pins = esp_sleep_get_ext1_wakeup_status();
    if (pins & (1ULL << PIN_RTC_INT))
      reason = "alarm";
    else if (pins & (1ULL << PIN_CHRG))
      reason = "usb";
    else
      reason = "button";
  } else if (cause == ESP_SLEEP_WAKEUP_TIMER) {
    reason = "timer";
  }
  if (reason.empty())
    return;
  // Back from sleep: the wake pins are still RTC inputs and the night's holds
  // are on. Hand everything back before the drivers set the pins up.
  gpio_deep_sleep_hold_dis();
  for (gpio_num_t pin : WAKE_PINS)
    rtc_gpio_deinit(pin);
  for (gpio_num_t pin : {PIN_AMP, PIN_EPD_POWER})
    gpio_hold_dis(pin);
}

const std::string &wake_reason() { return reason; }

static bool rtc_write(i2c::I2CBus *bus, uint8_t reg, const uint8_t *data, size_t len) {
  uint8_t buf[8];
  buf[0] = reg;
  for (size_t i = 0; i < len; i++)
    buf[i + 1] = data[i];
  return bus->write_readv(PCF8563_ADDR, buf, len + 1, nullptr, 0) == i2c::ERROR_OK;
}

static bool rtc_control_2(i2c::I2CBus *bus, bool alarm_on) {
  uint8_t reg = REG_CONTROL_2, c2 = 0;
  if (bus->write_readv(PCF8563_ADDR, &reg, 1, &c2, 1) != i2c::ERROR_OK)
    return false;
  c2 = (c2 & ~(CTRL2_AF | CTRL2_AIE)) | CTRL2_TF | (alarm_on ? CTRL2_AIE : 0);
  return rtc_write(bus, REG_CONTROL_2, &c2, 1);
}

static uint8_t bcd(int v) { return (uint8_t) (((v / 10) << 4) | (v % 10)); }

bool rtc_alarm_set(i2c::I2CBus *bus, int hour_utc, int minute_utc) {
  // Minute and hour compared, day and weekday ignored: the next HH:MM.
  const uint8_t alarm[4] = {bcd(minute_utc), bcd(hour_utc), ALARM_OFF, ALARM_OFF};
  const bool ok = rtc_write(bus, REG_MINUTE_ALARM, alarm, 4) && rtc_control_2(bus, true);
  if (!ok)
    ESP_LOGW(TAG, "Setting the RTC alarm failed");
  return ok;
}

bool rtc_alarm_clear(i2c::I2CBus *bus) {
  const uint8_t alarm[4] = {ALARM_OFF, ALARM_OFF, ALARM_OFF, ALARM_OFF};
  return rtc_write(bus, REG_MINUTE_ALARM, alarm, 4) && rtc_control_2(bus, false);
}

time_t next_local_hour(const ESPTime &now, int hour) {
  // From ESPHome's own local time, not libc's localtime(): ESPHome keeps the
  // zone itself and libc's TZ is unset (measured: localtime() came out UTC).
  // On the two nights a year the clocks change, this is an hour off.
  int32_t delta = (hour - now.hour) * 3600 - now.minute * 60 - now.second;
  if (delta <= 0)
    delta += 24 * 3600;
  return now.timestamp + delta;
}

std::string wake_pins_busy() {
  if (gpio_get_level(PIN_OK) == 0)
    return "OK button";
  if (gpio_get_level(PIN_DOWN) == 0)
    return "DOWN button";
  if (gpio_get_level(PIN_CHRG) == 0)
    return "charger";
  // GPIO5 is not set up by anything else: read it with the pull-up on.
  gpio_set_direction(PIN_RTC_INT, GPIO_MODE_INPUT);
  gpio_set_pull_mode(PIN_RTC_INT, GPIO_PULLUP_ONLY);
  if (gpio_get_level(PIN_RTC_INT) == 0)
    return "RTC interrupt";
  return "";
}

void enter(uint32_t max_sleep_s) {
  ESP_LOGI(TAG, "Sleeping (at most %u min)", (unsigned) (max_sleep_s / 60));
  // Wi-Fi, the API and every component that cares say goodbye.
  App.run_safe_shutdown_hooks();

  // Loads off for the night. The S3 cannot hold a single digital pad in deep
  // sleep, only all held ones at once (gpio_deep_sleep_hold_en): that keeps
  // the amplifier off, and the codec / I2C rail (GPIO42, held since boot) on,
  // which keeps the pull-ups the RTC's interrupt line hangs on.
  gpio_hold_dis(PIN_AMP);
  gpio_set_level(PIN_AMP, 0);
  gpio_hold_en(PIN_AMP);
  gpio_hold_dis(PIN_EPD_POWER);
  gpio_set_level(PIN_EPD_POWER, 0);
  gpio_hold_en(PIN_EPD_POWER);
  gpio_deep_sleep_hold_en();

  // Wake pins as RTC inputs with their own pull-ups, so a board pull-up that
  // goes dark in sleep cannot pull one low and wake the chip straight away.
  esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);
  uint64_t mask = 0;
  for (gpio_num_t pin : WAKE_PINS) {
    rtc_gpio_init(pin);
    rtc_gpio_set_direction(pin, RTC_GPIO_MODE_INPUT_ONLY);
    rtc_gpio_pulldown_dis(pin);
    rtc_gpio_pullup_en(pin);
    mask |= 1ULL << pin;
  }
  esp_sleep_enable_ext1_wakeup_io(mask, ESP_EXT1_WAKEUP_ANY_LOW);
  if (max_sleep_s > 0)
    esp_sleep_enable_timer_wakeup((uint64_t) max_sleep_s * 1000000ULL);
  esp_deep_sleep_start();
}

}  // namespace night_sleep
}  // namespace note4_ui
}  // namespace esphome
#endif
