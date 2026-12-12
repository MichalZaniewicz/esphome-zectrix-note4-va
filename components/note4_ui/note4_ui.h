// Note 4 e-paper UI: screen model, skin interface and drawing helpers.
//
// CONTRACT FILE. core.yaml, the framework (note4_ui.cpp, canvas.cpp) and every
// skin are written against this header. Change it only together with all of
// them.
//
// Colour convention (read by the zectrix_epd driver):
//   ink(g)  = Color(g, g, g, 0)    text, lines, solid shapes. On a 1-bit refresh
//                                  thresholded (crisp).
//   tone(g) = Color(g, g, g, 255)  flat grey fills. On a 16-grey refresh drawn as
//                                  grey; on a 1-bit refresh rendered as an 8x8
//                                  Bayer raster.
// Anti-aliased font edges blend the w channel too, so text over a tone keeps
// mixed edges. Always pass the surface colour as `bg` when printing over a fill.
//
// Live regions (anything refreshed partially: clock, timer, waveform, typing)
// must sit on pure white or pure black, never on a grey fill: partial refresh
// is 1-bit, and a grey there turns into dots.
#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "esphome/core/color.h"
#include "esphome/core/component.h"
#include "esphome/components/display/display.h"
#include "esphome/components/font/font.h"

#include "strings.h"

namespace esphome {
namespace note4_ui {

using display::Display;
using font::Font;

static const int W = 400;
static const int H = 300;

inline Color ink(uint8_t g = 0) { return Color(g, g, g, 0); }
inline Color tone(uint8_t g) { return Color(g, g, g, 255); }
inline Color paper() { return Color(255, 255, 255, 0); }

struct Rect {
  int x, y, w, h;
};

enum class Screen : uint8_t {
  IDLE,      // page of the day: clock, date, weather, day timeline, cards
  LISTEN,    // woken, recording: waveform + elapsed seconds
  THINK,     // STT done: heard question + pipeline steps
  ANSWER,    // question + answer, typed word by word while TTS plays
  WEATHER,   // tomorrow's forecast card
  TIMER,     // running timer
  AGENDA,    // today's plan: timed events and all-day items, in full
  HOME,      // the house at a glance: rows HA sends with set_home
  NIGHT,     // late hours: big quiet clock, what tomorrow starts with
  SETUP,     // first run: the device asks for its language, room, listening and look (onboard.cpp)
  NOTICE,    // an announcement from Home Assistant, kept until OK (notice.cpp)
};

// The steps of the first-run setup, in order.
enum class OnboardStep : uint8_t { LANGUAGE, ROOM, LISTEN, LOOK, DONE };

// What the first-run setup decided, handed to core.yaml to keep (the
// "Screen language" and "Skin" selects, the "Room" text, "Battery saver").
struct OnboardResult {
  std::string language;  // "pl"
  std::string room;      // "Kuchnia"
  std::string skin;      // "atlas"
  bool battery_saver;    // true: on battery the wake word is off, OK talks
};

enum class Refresh : uint8_t { FULL_MONO, FULL_GRAY, PARTIAL };

// How an announcement looks (notice.cpp): a plain note, important (a heavy
// frame and a black bar), urgent (the whole screen in negative), good news.
enum class NoticeStyle : uint8_t { NOTE = 0, IMPORTANT = 1, URGENT = 2, JOY = 3 };

// The "Now" card (what matters right now). HA picks one item by priority and
// sends it.
enum class NowLevel : uint8_t {
  BRIEF = 0,  // nothing urgent: one-sentence day brief (AI Task)
  TODO = 1,   // window open, MeteoAlarm, plant, vacuum, school grade ...
  ALARM = 2,  // smoke, flood: drawn in negative, the loudest thing on screen
};

struct Model {
  // clock / status
  int hour = 0, minute = 0, second = 0;
  std::string weekday;       // "Tuesday", in the active language (core.yaml)
  std::string date;          // "17 November"
  std::string room = "Kitchen";
  int battery = -1;          // %, -1 unknown
  bool charging = false;
  bool wifi = false;
  bool ha = false;
  std::string wake_word = "Alexa";
  bool listening = true;  // false: the wake word is off (quiet hours, battery saver), the OK button talks

  // weather now (idle)
  float temp_now = NAN, temp_hi = NAN, temp_lo = NAN;
  std::string condition;     // "Fog, then sun"
  std::string condition_icon;  // HA condition: "fog", "rainy", "sunny", ...

  // day timeline + next event
  struct Event { float start_h, end_h; std::string title; };
  std::vector<Event> events;           // today, hours as float (9.5 = 9:30)
  std::vector<std::string> allday;     // today's all-day items ("Kacper: quiz in Polish")

  // the house (set_home): one row per entity HA picked
  // icon: what the cell shows (temp, humidity, window, window_open, door, door_open, vacuum,
  // power, leak, smoke, light, lock, plant), sent by the house blueprint; empty = guessed
  // from the value ("21,5°" a temperature, "45%" humidity) or none.
  struct HomeRow { std::string label, value; bool alert; std::string icon; };
  std::vector<HomeRow> home;
  std::string next_time, next_title, next_in;  // "17:00", "Parcel pickup", "in 2 h 18 min" (all from HA)

  // the "Now" card
  NowLevel now_level = NowLevel::BRIEF;
  std::string now_title;   // "Window open"
  std::string now_body;    // "Bathroom · 12 min"
  std::string now_detail;  // "heating paused"
  std::string now_icon;    // "window", "wind", "plant", "vacuum", "school", "flood", "smoke", "brief"

  // conversation
  std::string question;
  std::string answer;
  int answer_words_shown = -1;   // -1 = all; >=0 while typing
  int pipeline_step = 0;         // 0 stt, 1 asking HA, 2 composing, 3 answered
  std::array<float, 92> mic_history{};  // 0..1, newest last
  int listen_seconds = 0;
  std::vector<std::pair<std::string, std::string>> facts;  // answer key facts ("15:00", "rain starts")
  // A picture for the answer (core.yaml show_visual, visual.cpp): the agent
  // picks the kind and sends the data, the device does the layout. While one is
  // set, the skin draws its answer screen as always but keeps the answer above
  // Visual::TOP in a smaller size (uu::pick_answer_type), and the picture takes
  // the lower half, whatever the skin.
  struct Visual {
    static constexpr int TOP = 150;  // first row of the picture's half
    std::string kind;   // "bars", "line", "list", "number"; empty = none
    std::string title;  // "Warsaw this week"
    std::string unit;   // "°C", "%", "zł", "km"
    std::vector<std::string> labels, values;  // in step; a list may leave labels empty
  } visual;

  // tomorrow's forecast
  std::string fc_day, fc_date;            // "Wednesday", "18 November" (from HA)
  float fc_hi = NAN, fc_lo = NAN;
  std::string fc_summary;                 // "Rain from 15:00"
  std::string fc_detail;                  // "4 mm in total"
  std::array<float, 19> fc_temp{};        // hours 6..24
  std::array<float, 19> fc_rain{};        // mm per hour, hours 6..24
  float fc_rain_start_h = NAN;
  std::string fc_wind, fc_humidity, fc_sunset, fc_sunrise;

  // timer
  bool timer_active = false;
  // Night sleep (core.yaml night_sleep): the hour the device wakes at, drawn on
  // the night page instead of a clock that would stop. -1 = awake.
  int asleep_until = -1;
  std::string timer_name;   // "Pasta"
  int timer_remaining = 0;  // s
  int timer_total = 0;      // s
  std::string timer_start, timer_end;  // "17:35", "17:45"

  // First-run setup (Screen::SETUP): the step on screen and the highlighted
  // option, plus what the last screen tells about the device.
  struct Onboard {
    OnboardStep step = OnboardStep::LANGUAGE;
    int sel = 0;
    std::string name;           // ESPHome name: "note4-3909e4"
    std::string friendly_name;  // as Home Assistant lists it: "Note 4 3909e4"
  } onboard;

  // An announcement (Screen::NOTICE): Home Assistant's show_notice action, or
  // any announcement spoken to the device. While `active`, it stands in for the
  // page of the day and the night clock (Note4UI::show) until OK is pressed.
  struct Notice {
    bool active = false;
    NoticeStyle style = NoticeStyle::NOTE;
    std::string title;    // optional: "Laundry is done"; empty = the message is the headline
    std::string message;  // "Take it out before you go"
    std::string icon = "bullhorn";  // an MDI name compiled into notice_icons.h
    std::string sender;   // optional: "Mum", signed under it
    int hour = -1, minute = -1;  // when it came
  } notice;

  // On-screen language (strings.h). Skins draw every phrase from here:
  // `const Strings &T = *m.tr;`. Set with Note4UI::set_language().
  const Strings *tr = &strings_en();
};

// Drawing helpers (canvas.cpp). Angles in radians, 0 = 3 o'clock, clockwise
// (screen coordinates). TOP = -pi/2.
static const float TOP = -1.5707963f;
enum class Align : uint8_t { LEFT, CENTER, RIGHT };

// Text at a BASELINE, like the mockups. `ls` = extra letter spacing in px
// (drawn glyph by glyph when non-zero).
void text(Display &d, Font *f, int x, int y, Color c, const std::string &s, Align a = Align::LEFT,
          Color bg = paper(), float ls = 0);
int measure(Font *f, const std::string &s, float ls = 0);
std::vector<std::string> wrap(Font *f, const std::string &s, int max_w);
// Whether `prev` must not end a line before `next`: a one-letter word, or a
// number before its unit ("4 mm"). wrap() and the answer layout honour it.
bool glue_to_next(const std::string &prev, const std::string &next);
// Digits in fixed-width cells so a ticking clock does not jitter.
void fixed_digits(Display &d, Font *f, int cx, int y, Color c, const std::string &s, Color bg = paper());

void fill_rect(Display &d, int x, int y, int w, int h, Color c);
void stroke_rect(Display &d, int x, int y, int w, int h, Color c, int t = 1);
void fill_round(Display &d, int x, int y, int w, int h, int r, Color c);
void stroke_round(Display &d, int x, int y, int w, int h, int r, Color c, int t = 1);
void hline(Display &d, int x1, int x2, int y, Color c, int t = 1);
void vline(Display &d, int x, int y1, int y2, Color c, int t = 1);
void dotted_hline(Display &d, int x1, int x2, int y, Color c, int on = 2, int off = 2);
void dotted_vline(Display &d, int x, int y1, int y2, Color c, int on = 2, int off = 2);
void thick_line(Display &d, float x1, float y1, float x2, float y2, float w, Color c, bool round_caps = false);
void fill_circle(Display &d, float cx, float cy, float r, Color c);
void ring(Display &d, float cx, float cy, float r, float t, Color c);  // centred on r
void arc(Display &d, float cx, float cy, float r, float t, float a0, float a1, Color c, bool round_caps = false);
void wedge(Display &d, float cx, float cy, float r, float a0, float a1, Color c);
void fill_ellipse(Display &d, float cx, float cy, float rx, float ry, float rot, Color c);
void fill_poly(Display &d, const std::vector<std::pair<float, float>> &pts, Color c);
void polyline(Display &d, const std::vector<std::pair<float, float>> &pts, float w, Color c);
// rows of '0'/'1', scaled by s (pixel-art icons).
void bitmap(Display &d, const std::vector<const char *> &rows, int x, int y, int s, Color c);
// Glyph-style button hints: ▲ ▼ ● drawn as shapes.
enum class Sym : uint8_t { UP, DOWN, DOT };
void sym(Display &d, Sym s, int x, int y, int size, Color c);

std::string mmss(int seconds);   // "07:42"
std::string hhmm(int h, int m);  // "17:45"

// ---------------------------------------------------------------------------
class Skin {
 public:
  virtual ~Skin() = default;
  virtual const char *id() const = 0;  // "paper", "swiss", ...
  virtual void draw(Display &d, Screen s, const Model &m) = 0;
  // Regions that change between full refreshes on this screen (clock digits,
  // timer, waveform, current answer line). Must lie on white or black.
  virtual std::vector<Rect> live_regions(Screen s, const Model &m) const = 0;
  // May this screen use a 16-grey full refresh? Screens with live regions
  // cannot (the driver forbids partial refresh after a grey one).
  virtual bool gray_allowed(Screen s) const;
  // Does this skin draw AGENDA / HOME / NIGHT itself? Otherwise the shared
  // pages (pages.cpp) are drawn for them, whatever the skin.
  virtual bool own_page(Screen s) const { return false; }
};

struct PageFonts;

class Note4UI : public Component {
 public:
  void setup() override;
  void loop() override;
  float get_setup_priority() const override { return setup_priority::LATE; }

  void set_display(Display *d) { display_ = d; }
  // CPU frequency scaling: the CPU may drop to this many MHz when idle (0 = off).
  void set_cpu_min_mhz(int mhz) { cpu_min_mhz_ = mhz; }
  // Automatic light sleep: between the ticks of the main loop and the Wi-Fi
  // beacons the chip sleeps, and the connection stays up. Only while nothing
  // listens (the microphone would stop with it) and nothing is plugged in
  // (USB logging stops too); core.yaml listen_policy decides. Needs
  // cpu_min_mhz. Audio and SPI hold power-management locks of their own, so a
  // conversation started with the button runs awake.
  void set_light_sleep(bool on);
  bool light_sleep() const { return light_sleep_; }
  // Driver hook, set from YAML: performs the refresh the UI decided on.
  void set_refresh_handler(std::function<void(Refresh, const std::vector<Rect> &)> h) { refresh_ = std::move(h); }

  void add_skin(Skin *s);
  bool set_skin(const std::string &id);  // false if not compiled in
  const std::string &skin_id() const;
  std::vector<std::string> skin_ids() const;

  void show(Screen s);       // full refresh
  Screen screen() const { return screen_; }
  Model &model() { return model_; }
  // Something in the model changed. `live` = only live regions changed
  // (partial); otherwise the current screen is redrawn with a full refresh.
  void changed(bool live);
  // Data on the page of the day that is not urgent (the weather, "in 2 h",
  // the day brief): drawn at once when the last full refresh is at least
  // LAZY_GAP_MS old, otherwise with the next full refresh and at the latest
  // LAZY_GAP_MS after the last one. Changes on HA's schedule then cost one
  // flash together instead of one each. Urgent changes (an alarm, a to-do, a
  // timer, Wi-Fi or HA lost) call changed(false).
  void changed_lazy();
  // A refresh is wanted but not yet handed to the driver.
  bool pending() const { return dirty_full_ || dirty_live_ || dirty_lazy_; }
  static constexpr uint32_t LAZY_GAP_MS = 15 * 60 * 1000;
  static constexpr uint32_t LAZY_AFTER_BOOT_MS = 3 * 60 * 1000;
  void set_gray_enabled(bool on) { gray_enabled_ = on; }
  // Grey page of the day (pairs with zectrix_epd set_partial_after_gray): its
  // full refreshes are 16-grey although it has live regions; the clock keeps
  // ticking as partial refreshes on top, and every GRAY_LIVE_RENEW partials
  // (minutes) the grey frame is renewed (the driver's 1-bit ghosting guard
  // stands down); on the night clock, nobody watching, only every
  // GRAY_NIGHT_RENEW. The vendor driver forbids partial after grey; on the
  // panel it is clean (checked by eye, 2026-11-30).
  void set_gray_live(bool on) { gray_live_ = on; }
  static constexpr uint32_t GRAY_LIVE_RENEW = 60;
  static constexpr uint32_t GRAY_NIGHT_RENEW = 180;
  // On-screen language: "en" (default), "pl", "de", "nl", "fr", "es". False
  // (and the current one kept) for an unknown code. Call before the model is
  // filled (core.yaml on_boot).
  bool set_language(const std::string &code);
  const Strings &strings() const { return *model_.tr; }

  // FIRST-RUN SETUP (onboard.cpp). Shows Screen::SETUP and walks through
  // OnboardStep; until it is done every other show() is ignored, so Home
  // Assistant data or a status change cannot take the screen away. The
  // buttons go to onboard_button() meanwhile (core.yaml ui_nav, ok_short).
  // `battery_saver` is the switch's state now (the answer it preselects).
  void onboard_start(const std::string &name, const std::string &friendly_name, bool battery_saver);
  bool onboarding() const { return onboarding_; }
  enum class Button : uint8_t { UP, DOWN, OK };
  void onboard_button(Button b);
  // Called once the look is chosen, before the last screen: keep the answers.
  void set_onboard_handler(std::function<void(const OnboardResult &)> h) { onboard_done_ = std::move(h); }

  // Called from the display lambda.
  void draw(Display &d);

  // Fonts of the shared pages (core.yaml page_*).
  void set_page_fonts(Font *clock, Font *title, Font *time, Font *body, Font *small, Font *label);
  // Optional: the house page's numbers (digits and - , . only). Call after set_page_fonts.
  void set_page_value_font(Font *value);
  // Optional: the big number of a visual answer (digits and , . - + % :). Call after set_page_fonts.
  void set_page_big_font(Font *big);
  // The announcement's headline sizes (notice.cpp). Call after set_page_fonts.
  void set_notice_fonts(Font *xl, Font *l, Font *m);

  // ANNOUNCEMENTS. Put one up (or replace the one up), and take it down. show()
  // turns the page of the day and the night clock into Screen::NOTICE while one
  // is up, unless the "Now" card holds an alarm, which wins. Both keep a copy
  // in RTC memory for the night's deep sleep (notice.cpp).
  void notice_set(const std::string &message, const std::string &title, const std::string &icon,
                  const std::string &style, const std::string &sender);
  void notice_clear();

 protected:
  std::vector<Rect> live_(Screen s) const;
  PageFonts *page_fonts_{nullptr};
  void request_(Refresh r, const std::vector<Rect> &rects);
  Display *display_{nullptr};
  std::function<void(Refresh, const std::vector<Rect> &)> refresh_;
  std::vector<Skin *> skins_;
  Skin *skin_{nullptr};
  Screen screen_{Screen::IDLE};
  Model model_;
  bool gray_enabled_{true};
  bool gray_live_{false};
  int cpu_min_mhz_{0};
  bool light_sleep_{false};
  void pm_apply_(bool light_sleep);
  uint32_t partials_since_full_{0};
  bool dirty_full_{false}, dirty_live_{false}, dirty_lazy_{false};
  uint32_t last_request_ms_{0};
  uint32_t last_full_ms_{0};

  bool onboarding_{false};
  bool onboard_saver_{false};
  std::function<void(const OnboardResult &)> onboard_done_;
  int onboard_options_() const;
};

}  // namespace note4_ui
}  // namespace esphome
