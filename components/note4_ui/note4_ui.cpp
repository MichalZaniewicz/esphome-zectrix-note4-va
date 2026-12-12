#include "note4_ui.h"

#include <algorithm>

#include "notice.h"
#include "onboard.h"
#include "pages.h"
#include "visual.h"

#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#ifdef USE_NOTE4_PM
#include "driver/gpio.h"
#include "esp_pm.h"
#endif

namespace esphome {
namespace note4_ui {

static const char *const TAG = "note4_ui";

// Never call the refresh handler more often than this.
static const uint32_t MIN_REQUEST_GAP_MS = 250;

[[maybe_unused]] static const char *refresh_name(Refresh r) {
  switch (r) {
    case Refresh::FULL_MONO:
      return "full mono";
    case Refresh::FULL_GRAY:
      return "full gray";
    case Refresh::PARTIAL:
      return "partial";
  }
  return "?";
}

// Word count of the answer, the same split the skins use (runs of spaces).
static int count_words(const std::string &s) {
  int n = 0;
  bool in_word = false;
  for (char ch : s) {
    bool sp = ch == ' ' || ch == '\n' || ch == '\t';
    if (!sp && !in_word)
      n++;
    in_word = !sp;
  }
  return n;
}

static bool answer_typing(const Model &m) {
  return m.answer_words_shown >= 0 && m.answer_words_shown < count_words(m.answer);
}

// ---------------------------------------------------------------------------
bool Skin::gray_allowed(Screen s) const {
  switch (s) {
    // Not ANSWER: a 16-grey refresh takes ~7.3 s on this panel (weather-glass
    // log), far too long to flash right after a spoken reply. Only the screens
    // you look at for a while get grey.
    case Screen::WEATHER:
    case Screen::AGENDA:  // static pages you read for a while
    case Screen::HOME:
      return true;
    default:
      return false;
  }
}

// ---------------------------------------------------------------------------
void Note4UI::setup() {
  // Dynamic frequency scaling: full speed while there is work (the wake word,
  // audio, a refresh), down to cpu_min_mhz when idle. Light sleep only on
  // request (set_light_sleep): the microphone and USB must keep running.
  // Drivers that need a fixed clock (I2S, SPI) hold their own power-management
  // locks.
  this->pm_apply_(false);
  if (this->skin_ == nullptr && !this->skins_.empty())
    this->skin_ = this->skins_.front();
  // An announcement still up when the device went to sleep for the night.
  if (notice_restore(this->model_)) {
    ESP_LOGI(TAG, "Announcement kept over the night: \"%s\"", this->model_.notice.message.c_str());
    if (this->screen_ == Screen::IDLE || this->screen_ == Screen::NIGHT)
      this->screen_ = Screen::NOTICE;
  }
  // First picture after boot.
  this->dirty_full_ = true;
  this->dirty_live_ = false;
}

void Note4UI::pm_apply_(bool light_sleep) {
#ifdef USE_NOTE4_PM
  if (this->cpu_min_mhz_ <= 0)
    return;
  if (light_sleep) {
    // ESP-IDF isolates every pin while the chip sleeps (a workaround for
    // resets on S3 inputs). Here that would drop GPIO17, which holds the power
    // on, the codec rail and the pull-ups of the buttons: the board would
    // switch itself off. Every pin keeps its configuration instead. (The
    // resets need a >6 V static pulse on a bare input; ours sit behind
    // buttons and the charger, and the worst case is a reboot.)
    for (int pin = 0; pin < GPIO_NUM_MAX; pin++) {
      if (GPIO_IS_VALID_GPIO(pin))
        gpio_sleep_sel_dis((gpio_num_t) pin);
    }
  }
  esp_pm_config_t pm = {};
  pm.max_freq_mhz = CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ;
  pm.min_freq_mhz = this->cpu_min_mhz_;
  pm.light_sleep_enable = light_sleep;
  const esp_err_t err = esp_pm_configure(&pm);
  if (err == ESP_OK)
    this->light_sleep_ = light_sleep;
  ESP_LOGI(TAG, "CPU %d-%d MHz, light sleep %s: %s", pm.min_freq_mhz, pm.max_freq_mhz, light_sleep ? "on" : "off",
           esp_err_to_name(err));
#endif
}

void Note4UI::set_light_sleep(bool on) {
  if (on != this->light_sleep_)
    this->pm_apply_(on);
}

void Note4UI::add_skin(Skin *s) {
  if (s == nullptr)
    return;
  for (auto *k : this->skins_) {
    if (std::string(k->id()) == s->id()) {
      ESP_LOGW(TAG, "Skin '%s' added twice, ignoring", s->id());
      return;
    }
  }
  this->skins_.push_back(s);
  ESP_LOGD(TAG, "Skin '%s' added", s->id());
  if (this->skin_ == nullptr) {
    this->skin_ = s;
    this->dirty_full_ = true;
    this->dirty_live_ = false;
  }
}

bool Note4UI::set_skin(const std::string &id) {
  for (auto *k : this->skins_) {
    if (id == k->id()) {
      if (k != this->skin_) {
        this->skin_ = k;
        ESP_LOGI(TAG, "Skin: %s", k->id());
      }
      this->dirty_full_ = true;
      this->dirty_live_ = false;
      this->loop();
      return true;
    }
  }
  ESP_LOGW(TAG, "Skin '%s' is not compiled in", id.c_str());
  return false;
}

const std::string &Note4UI::skin_id() const {
  // The header returns a reference; keep the last answer in a static.
  static std::string current;
  current = this->skin_ != nullptr ? this->skin_->id() : "";
  return current;
}

std::vector<std::string> Note4UI::skin_ids() const {
  std::vector<std::string> out;
  out.reserve(this->skins_.size());
  for (auto *k : this->skins_)
    out.emplace_back(k->id());
  return out;
}

bool Note4UI::set_language(const std::string &code) {
  const Strings *t = strings_for(code);
  if (t == nullptr) {
    ESP_LOGW(TAG, "Language '%s' is not available (en, pl, de, nl, fr, es); keeping '%s'", code.c_str(), this->model_.tr->code);
    return false;
  }
  this->model_.tr = t;
  ESP_LOGI(TAG, "Language: %s", t->code);
  this->dirty_full_ = true;
  this->dirty_live_ = false;
  return true;
}

void Note4UI::show(Screen s) {
  // The first-run setup keeps the screen until it is done (onboard.cpp).
  if (this->onboarding_ && s != Screen::SETUP) {
    ESP_LOGD(TAG, "Setup on screen, not showing screen %d", (int) s);
    return;
  }
  // An announcement stands in for the page of the day and the night clock,
  // until it is read. An alarm on the "Now" card still wins.
  if ((s == Screen::IDLE || s == Screen::NIGHT) && this->model_.notice.active &&
      this->model_.now_level != NowLevel::ALARM)
    s = Screen::NOTICE;
  if (s == Screen::NOTICE && !this->model_.notice.active)
    s = Screen::IDLE;
  this->screen_ = s;
  this->dirty_full_ = true;
  this->dirty_live_ = false;
  this->loop();
}

void Note4UI::changed(bool live) {
  if (live) {
    // A pending full refresh already covers it.
    if (!this->dirty_full_)
      this->dirty_live_ = true;
  } else {
    // A full request supersedes pending partial ones.
    this->dirty_full_ = true;
    this->dirty_live_ = false;
  }
  this->loop();
}

void Note4UI::changed_lazy() {
  this->dirty_lazy_ = true;
  this->loop();
}

void Note4UI::loop() {
  if (this->dirty_lazy_ && !this->dirty_full_) {
    if (this->screen_ != Screen::IDLE) {
      this->dirty_lazy_ = false;  // the page of the day is redrawn in full when it comes back
    } else if (this->last_full_ms_ == 0 || millis() - this->last_full_ms_ >= LAZY_GAP_MS ||
               millis() < LAZY_AFTER_BOOT_MS) {
      // Right after boot HA refills everything, and an empty page must not
      // wait a quarter of an hour for it.
      this->dirty_full_ = true;
      this->dirty_live_ = false;
    }
  }
  if (!this->dirty_full_ && !this->dirty_live_)
    return;
  if (!this->refresh_)
    return;  // keep the request until the driver hook is set
  const uint32_t now = millis();
  if (this->last_request_ms_ != 0 && now - this->last_request_ms_ < MIN_REQUEST_GAP_MS)
    return;  // coalesce; loop() picks it up later

  std::vector<Rect> rects;
  Refresh mode = Refresh::FULL_MONO;
  bool full = this->dirty_full_;
  // Grey page with partial ticks on top: the driver's ghosting guard would
  // repaint it 1-bit, so the UI renews the grey frame itself.
  if (!full && this->gray_live_ && (this->screen_ == Screen::IDLE || this->screen_ == Screen::NIGHT) &&
      this->partials_since_full_ >= (this->screen_ == Screen::NIGHT ? GRAY_NIGHT_RENEW : GRAY_LIVE_RENEW))
    full = true;
  if (!full) {
    if (this->skin_ != nullptr)
      rects = this->live_(this->screen_);
    // A screen without live regions has nothing to refresh partially.
    if (rects.empty())
      full = true;
  }
  if (full) {
    rects.clear();
    bool gray = this->gray_enabled_ && this->skin_ != nullptr &&
                ((this->skin_->gray_allowed(this->screen_) && this->live_(this->screen_).empty()) ||
                 (this->gray_live_ && (this->screen_ == Screen::IDLE || this->screen_ == Screen::NIGHT)));
    if (gray && this->screen_ == Screen::ANSWER && answer_typing(this->model_))
      gray = false;
    mode = gray ? Refresh::FULL_GRAY : Refresh::FULL_MONO;
  } else {
    mode = Refresh::PARTIAL;
    // Clip to the panel; drop empty rects.
    std::vector<Rect> clipped;
    for (const auto &r : rects) {
      int x0 = std::max(0, r.x), y0 = std::max(0, r.y);
      int x1 = std::min(W, r.x + r.w), y1 = std::min(H, r.y + r.h);
      if (x1 > x0 && y1 > y0)
        clipped.push_back(Rect{x0, y0, x1 - x0, y1 - y0});
    }
    rects.swap(clipped);
    if (rects.empty()) {
      this->dirty_live_ = false;
      return;
    }
  }
  this->request_(mode, rects);
}

void Note4UI::request_(Refresh r, const std::vector<Rect> &rects) {
  this->dirty_full_ = false;
  this->dirty_live_ = false;
  this->partials_since_full_ = r == Refresh::PARTIAL ? this->partials_since_full_ + 1 : 0;
  ESP_LOGV(TAG, "Refresh: %s, %u rect(s)", refresh_name(r), (unsigned) rects.size());
  this->refresh_(r, rects);
  uint32_t t = millis();
  this->last_request_ms_ = t != 0 ? t : 1;
  if (r != Refresh::PARTIAL) {
    // A full refresh draws whatever data was waiting.
    this->last_full_ms_ = this->last_request_ms_;
    this->dirty_lazy_ = false;
  }
}

std::vector<Rect> Note4UI::live_(Screen s) const {
  // Setup: a moved highlight (and on the first step the language of every
  // word) is a partial refresh of the whole 1-bit screen; the look is a page
  // of its own, always in full.
  if (s == Screen::SETUP) {
    const auto st = this->model_.onboard.step;
    if (st == OnboardStep::LOOK || st == OnboardStep::DONE)
      return {};
    return {Rect{0, 0, W, H}};
  }
  if (s == Screen::NOTICE)
    return notice_live(this->model_);
  if (page_screen(s) && !(this->skin_ != nullptr && this->skin_->own_page(s)))
    return pages_live(s, this->model_);
  return this->skin_ != nullptr ? this->skin_->live_regions(s, this->model_) : std::vector<Rect>{};
}

void Note4UI::set_page_fonts(Font *clock, Font *title, Font *time, Font *body, Font *small, Font *label) {
  if (this->page_fonts_ == nullptr)
    this->page_fonts_ = new PageFonts();  // NOLINT(cppcoreguidelines-owning-memory): lives as long as the UI
  *this->page_fonts_ = PageFonts{clock, title, time, body, small, label, nullptr, nullptr};
}

void Note4UI::set_page_value_font(Font *value) {
  if (this->page_fonts_ != nullptr)
    this->page_fonts_->value = value;
}

void Note4UI::set_page_big_font(Font *big) {
  if (this->page_fonts_ != nullptr)
    this->page_fonts_->big = big;
}

void Note4UI::set_notice_fonts(Font *xl, Font *l, Font *m) {
  if (this->page_fonts_ == nullptr)
    return;
  this->page_fonts_->notice_xl = xl;
  this->page_fonts_->notice_l = l;
  this->page_fonts_->notice_m = m;
}

void Note4UI::notice_set(const std::string &message, const std::string &title, const std::string &icon,
                         const std::string &style, const std::string &sender) {
  auto &n = this->model_.notice;
  n.active = true;
  n.message = message;
  n.title = title;
  n.icon = notice_icon_name(icon.empty() ? "bullhorn" : icon);
  n.style = notice_style(style);
  n.sender = sender;
  n.hour = this->model_.hour;
  n.minute = this->model_.minute;
  notice_save(this->model_);
  ESP_LOGI(TAG, "Announcement (%s, %s): \"%s\"", notice_style_name(n.style), n.icon.c_str(), message.c_str());
}

void Note4UI::notice_clear() {
  this->model_.notice.active = false;
  notice_save(this->model_);
}

void Note4UI::draw(Display &d) {
  d.fill(paper());
  if (this->screen_ == Screen::NOTICE) {
    if (this->page_fonts_ != nullptr)
      notice_draw(d, this->model_, *this->page_fonts_);
    return;
  }
  if (this->screen_ == Screen::SETUP) {
    if (this->page_fonts_ == nullptr)
      return;
    if (this->model_.onboard.step == OnboardStep::LOOK && this->skin_ != nullptr) {
      // The real page of the day in this skin, with the choice over its foot.
      this->skin_->draw(d, Screen::IDLE, onboard_preview_model(this->model_));
      int n = 1;
      for (size_t i = 0; i < this->skins_.size(); i++)
        if (this->skins_[i] == this->skin_)
          n = i + 1;
      onboard_look_bar(d, this->model_, *this->page_fonts_, this->skin_->id(), n, this->skins_.size());
    } else {
      onboard_draw(d, this->model_, *this->page_fonts_);
    }
    return;
  }
  if (page_screen(this->screen_) && !(this->skin_ != nullptr && this->skin_->own_page(this->screen_))) {
    if (this->page_fonts_ != nullptr)
      pages_draw(d, this->screen_, this->model_, *this->page_fonts_);
    return;
  }
  if (this->skin_ != nullptr)
    this->skin_->draw(d, this->screen_, this->model_);
  // A picture for the answer: the skin's answer above, the picture below in
  // one shared design (the skin has kept its answer out of that half).
  if (this->screen_ == Screen::ANSWER && has_visual(this->model_) && this->page_fonts_ != nullptr)
    visual_draw(d, this->model_, *this->page_fonts_);
}

}  // namespace note4_ui
}  // namespace esphome
