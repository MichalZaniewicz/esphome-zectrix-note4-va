#include "onboard.h"

#include <algorithm>
#include <cmath>

#include "pages.h"

#include "esphome/core/log.h"

namespace esphome {
namespace note4_ui {

static const char *const TAG = "note4_ui.setup";

const char *const ONBOARD_LANGS[6] = {"en", "pl", "de", "nl", "fr", "es"};

namespace {

const Color K = ink(0);
const Color WH = ink(255);
const int MX = 18;           // left and right margin
const int FOOT_Y = 288;      // baseline of the button hints
const int ROW_ONE = 27;      // an option on one line
const int ROW_TWO = 44;      // an option with a line under it

struct Option {
  std::string label, sub;
};

std::vector<Option> options(const Model &m) {
  const Strings &T = *m.tr;
  std::vector<Option> out;
  switch (m.onboard.step) {
    case OnboardStep::LANGUAGE:
      // Each language in itself, so whoever reads it finds their own.
      for (const char *code : ONBOARD_LANGS) {
        const Strings *t = strings_for(code);
        out.push_back({t != nullptr ? t->language_name : code, ""});
      }
      break;
    case OnboardStep::ROOM:
      for (const char *r : T.ob_rooms)
        out.push_back({r, ""});
      break;
    case OnboardStep::LISTEN:
      out.push_back({T.ob_listen_always, T.ob_listen_always_sub});
      out.push_back({T.ob_listen_ok, T.ob_listen_ok_sub});
      break;
    default:
      break;
  }
  return out;
}

const char *question(const Model &m) {
  const Strings &T = *m.tr;
  switch (m.onboard.step) {
    case OnboardStep::LANGUAGE:
      return T.ob_lang_q;  // m.tr follows the highlight on this step
    case OnboardStep::ROOM:
      return T.ob_room_q;
    case OnboardStep::LISTEN:
      return T.ob_listen_q;
    default:
      return "";
  }
}

// The four steps across the top: done ones filled, the current one a thick
// ring, the rest a thin one.
void header(Display &d, const Model &m, const PageFonts &f) {
  const Strings &T = *m.tr;
  const int cur = (int) m.onboard.step;
  int x = MX;
  for (int i = 0; i < 4; i++) {
    const float cx = x + 4.5f, cy = 17.5f;
    if (i < cur)  // done: a tick
      polyline(d, {{cx - 4.0f, cy}, {cx - 1.0f, cy + 3.5f}, {cx + 5.0f, cy - 4.0f}}, 2.0f, K);
    else if (i == cur)  // here: a dot
      fill_circle(d, cx, cy, 4.5f, K);
    else  // still to come: a ring
      ring(d, cx, cy, 4.0f, 1.0f, K);
    const std::string label = to_upper(T.ob_steps[i]);
    text(d, f.label, x + 14, 22, K, label, Align::LEFT, WH, 1.0f);
    x += 14 + measure(f.label, label, 1.0f) + 16;
  }
  hline(d, MX, W - MX, 31, K, 2);
}

// ▲ ▼ choose ... OK confirm
void footer(Display &d, const Model &m, const PageFonts &f, bool choose, const char *ok_word) {
  const Strings &T = *m.tr;
  if (choose) {
    sym(d, Sym::UP, MX, FOOT_Y, 10, K);
    sym(d, Sym::DOWN, MX + 14, FOOT_Y, 10, K);
    text(d, f.label, MX + 32, FOOT_Y, K, to_upper(T.ob_choose), Align::LEFT, WH, 1.0f);
  }
  const std::string word = to_upper(ok_word);
  const int ww = measure(f.label, word, 1.0f);
  text(d, f.label, W - MX, FOOT_Y, K, word, Align::RIGHT, WH, 1.0f);
  // "OK" as a key cap: white on a small black box.
  const int kx = W - MX - ww - 8 - 26;
  fill_round(d, kx, FOOT_Y - 12, 24, 16, 3, K);
  text(d, f.label, kx + 12, FOOT_Y - 1, WH, "OK", Align::CENTER, K);
}

void list_step(Display &d, const Model &m, const PageFonts &f) {
  const std::vector<std::string> q = wrap(f.title, question(m), W - 2 * MX);
  int y = 62;
  for (size_t i = 0; i < q.size() && i < 2; i++, y += 28)
    text(d, f.title, MX, y, K, q[i]);
  int top = y - 28 + 14;
  const std::vector<Option> opts = options(m);
  bool two = false;
  for (const auto &o : opts)
    two = two || !o.sub.empty();
  const int rh = two ? ROW_TWO : ROW_ONE;
  for (size_t i = 0; i < opts.size(); i++, top += rh) {
    const bool on = (int) i == m.onboard.sel;
    const Color fg = on ? WH : K, bg = on ? K : WH;
    if (on)
      fill_round(d, MX - 6, top, W - 2 * MX + 12, rh - 3, 4, K);
    text(d, f.body, MX + 4, top + 19, fg, opts[i].label, Align::LEFT, bg);
    if (!opts[i].sub.empty())
      text(d, f.small, MX + 4, top + 36, fg, opts[i].sub, Align::LEFT, bg);
  }
  footer(d, m, f, true, m.tr->ob_confirm);
}

void done_step(Display &d, const Model &m, const PageFonts &f) {
  const Strings &T = *m.tr;
  text(d, f.title, MX, 74, K, T.ob_hello);
  text(d, f.body, MX, 102, K, m.onboard.friendly_name + " \xc2\xb7 " + m.room);
  int y = 136;
  std::string name = m.onboard.name;
  std::replace(name.begin(), name.end(), '-', '_');
  // The name in quotes stays on one line: no-break spaces.
  std::string friendly;
  for (char ch : m.onboard.friendly_name)
    friendly += ch == ' ' ? std::string("\xc2\xa0") : std::string(1, ch);
  const std::string how = !m.wifi ? subst(T.ob_wifi, m.onboard.name)
                          : m.ha  ? subst(T.ob_ha_on, friendly)
                                  : subst(T.ob_ha, friendly);
  const std::string paras[2] = {how, subst(T.ob_blueprint_name, name)};
  for (const auto &p : paras) {
    for (const auto &line : wrap(f.small, p, W - 2 * MX)) {
      text(d, f.small, MX, y, K, line);
      y += 18;
    }
    y += 10;
  }
  footer(d, m, f, false, T.step_done);
}

}  // namespace

void onboard_draw(Display &d, const Model &m, const PageFonts &f) {
  if (f.title == nullptr || f.body == nullptr || f.small == nullptr || f.label == nullptr)
    return;
  header(d, m, f);
  if (m.onboard.step == OnboardStep::DONE)
    done_step(d, m, f);
  else
    list_step(d, m, f);
}

void onboard_look_bar(Display &d, const Model &m, const PageFonts &f, const std::string &skin, int n, int total) {
  if (f.body == nullptr || f.label == nullptr)
    return;
  const int top = H - 28;
  fill_rect(d, 0, top, W, 28, K);
  sym(d, Sym::UP, MX, H - 9, 10, WH);
  sym(d, Sym::DOWN, MX + 14, H - 9, 10, WH);
  char count[16];
  snprintf(count, sizeof(count), "  %d/%d", n, total);
  text(d, f.body, MX + 32, H - 9, WH, skin + count, Align::LEFT, K);
  const std::string word = to_upper(m.tr->ob_keep);
  const int ww = measure(f.label, word, 1.0f);
  text(d, f.label, W - MX, H - 10, WH, word, Align::RIGHT, K, 1.0f);
  const int kx = W - MX - ww - 8 - 26;
  stroke_round(d, kx, H - 22, 24, 16, 3, WH);
  text(d, f.label, kx + 12, H - 10, WH, "OK", Align::CENTER, K);
}

Model onboard_preview_model(const Model &m) {
  Model p = m;
  const Strings &T = *m.tr;
  if (p.date.empty()) {
    // No valid time yet (a fresh RTC): a morning on the 1st of December.
    p.hour = 9;
    p.minute = 41;
    p.weekday = T.weekday[1];
    p.date = format_date(T, 1, 12);
  }
  if (std::isnan(p.temp_now)) {
    p.temp_now = 7;
    p.temp_hi = 9;
    p.temp_lo = 2;
    p.condition_icon = "partlycloudy";
    p.condition = condition_text(T, "partlycloudy");
  }
  if (p.events.empty())
    p.events = {{8.0f, 9.5f, ""}, {12.5f, 13.25f, ""}, {17.0f, 18.5f, ""}};
  if (p.next_time.empty())
    p.next_time = "17:00";
  if (p.now_body.empty()) {
    p.now_level = NowLevel::BRIEF;
    p.now_body = T.press_ok;
  }
  if (p.battery < 0)
    p.battery = 100;
  return p;
}

// ---------------------------------------------------------------------------
// The steps (Note4UI members)

int Note4UI::onboard_options_() const {
  switch (this->model_.onboard.step) {
    case OnboardStep::LANGUAGE:
      return 6;
    case OnboardStep::ROOM:
      return 6;
    case OnboardStep::LISTEN:
      return 2;
    case OnboardStep::LOOK:
      return std::max<int>(1, this->skins_.size());
    default:
      return 1;
  }
}

void Note4UI::onboard_start(const std::string &name, const std::string &friendly_name, bool battery_saver) {
  auto &o = this->model_.onboard;
  o.step = OnboardStep::LANGUAGE;
  o.sel = 0;
  for (int i = 0; i < 6; i++)
    if (std::string(ONBOARD_LANGS[i]) == this->model_.tr->code)
      o.sel = i;
  o.name = name;
  o.friendly_name = friendly_name;
  this->onboard_saver_ = battery_saver;
  this->onboarding_ = true;
  ESP_LOGI(TAG, "First-run setup on the screen");
  this->screen_ = Screen::SETUP;
  this->dirty_full_ = true;
  this->dirty_live_ = false;
  this->loop();
}

void Note4UI::onboard_button(Button b) {
  if (!this->onboarding_)
    return;
  auto &m = this->model_;
  auto &o = m.onboard;
  const int n = this->onboard_options_();

  if (b != Button::OK) {
    if (o.step == OnboardStep::DONE)
      return;
    o.sel = (o.sel + (b == Button::UP ? -1 : 1) + n) % n;
    if (o.step == OnboardStep::LANGUAGE) {
      // The whole screen turns into the highlighted language.
      const Strings *t = strings_for(ONBOARD_LANGS[o.sel]);
      if (t != nullptr)
        m.tr = t;
    }
    if (o.step == OnboardStep::LOOK && !this->skins_.empty()) {
      // A different page altogether: a full refresh.
      this->skin_ = this->skins_[o.sel % this->skins_.size()];
      this->changed(false);
    } else {
      this->changed(true);
    }
    return;
  }

  switch (o.step) {
    case OnboardStep::LANGUAGE: {
      o.step = OnboardStep::ROOM;
      o.sel = 0;
      for (int i = 0; i < 6; i++)
        if (m.room == m.tr->ob_rooms[i])
          o.sel = i;
      break;
    }
    case OnboardStep::ROOM:
      m.room = m.tr->ob_rooms[o.sel];
      o.step = OnboardStep::LISTEN;
      o.sel = this->onboard_saver_ ? 1 : 0;
      break;
    case OnboardStep::LISTEN:
      this->onboard_saver_ = o.sel == 1;
      o.step = OnboardStep::LOOK;
      o.sel = 0;
      for (size_t i = 0; i < this->skins_.size(); i++)
        if (this->skins_[i] == this->skin_)
          o.sel = i;
      break;
    case OnboardStep::LOOK: {
      o.step = OnboardStep::DONE;
      o.sel = 0;
      OnboardResult r{m.tr->code, m.room, this->skin_ != nullptr ? this->skin_->id() : "", this->onboard_saver_};
      ESP_LOGI(TAG, "Language %s, room \"%s\", skin %s, battery saver %s", r.language.c_str(), r.room.c_str(),
               r.skin.c_str(), r.battery_saver ? "on" : "off");
      if (this->onboard_done_)
        this->onboard_done_(r);
      break;
    }
    case OnboardStep::DONE:
      ESP_LOGI(TAG, "First-run setup done");
      this->onboarding_ = false;
      this->show(Screen::IDLE);
      return;
  }
  this->changed(false);
}

}  // namespace note4_ui
}  // namespace esphome
