# Architecture

For contributors. This page describes how the firmware is put together, as the
code shows it. The long comments in [`base/core.yaml`](../base/core.yaml) and
the component sources say why things are the way they are; read them before
changing timing or audio code.

## Repository layout

```
note4-va.yaml              the user's thin config: substitutions, pulls the rest from GitHub
secrets.example.yaml       copied to secrets.yaml by the user
base/
  core.yaml                the core: board, audio, voice assistant, UI wiring, entities
  skins/<id>.yaml          one package per skin: its fonts and its registration
  sounds/                  wake beep, boot chime, timer alarm (baked into flash)
components/
  zectrix_epd/             e-paper display platform (SSD2683), ported from Zectrix's driver
  note4_ui/                UI model, refresh policy, skins, shared pages, string tables
blueprints/automation/     the four Home Assistant blueprints
blueprints/script/         the conversation agent's tool for pictures with the answer
ci/local.yaml              builds everything from the working tree (used by CI)
.github/workflows/build.yml  validates and compiles ci/local.yaml (pushes to main, pull requests)
docs/                      these pages, HARDWARE.md, media
```

The thin config pulls `base/core.yaml` and the skin packages as a remote
package, and the two components as external components, both from `main`.
[`ci/local.yaml`](../ci/local.yaml) takes all of them from disk instead, with
every skin, so a branch builds what it contains:

```sh
esphome config ci/local.yaml
esphome compile ci/local.yaml
```

## The core

[`base/core.yaml`](../base/core.yaml) is one file, in this order:

| Part | What it does |
|---|---|
| `substitutions` | Everything a user might change, with the reasons for each default. |
| `on_boot` | Priority 1100: power latch (GPIO17) and codec rail (GPIO42) before the I2C bus. 250: installs the refresh handler that maps UI refreshes onto the driver, sets the language and the shared-page fonts. -100: applies the restored mic gain. -500: applies the restored skin, after the skin packages have registered. |
| `api: actions` | `set_now`, `set_forecast`, `set_events`, `set_allday`, `set_home`, `set_home_icons`, `set_weather_now`, `show_visual`, `show_screen`. Each fills the UI model, returns early when nothing changed, and asks for the cheapest refresh that shows the change. |
| `time` | The PCF8563 real-time clock with the POSIX `timezone`, and Home Assistant's time, written back to the RTC on every sync. |
| `display`, `note4_ui` | The panel (`update_interval: never`: it only refreshes when the UI asks) and the UI component. |
| Audio | `esp_audio_stack`, `esp_aec`, microphone, speaker, media player. See [Audio](#audio). |
| `micro_wake_word`, `voice_assistant` | Three wake words plus an internal "Stop" word; the pipeline handlers drive the conversation screens. |
| `script` | Screen changes (`ui_*`), the listening policy, stop, press-to-talk. Every screen change goes through these, so the rules about which refresh to spend live in one place. |
| `interval` | Listening policy (30 s), Home Assistant link (2 s), stop word (250 ms), waveform (200 ms), amplifier safety (30 s), deaf-device watchdog (10 s). |
| Entities | Buttons, sensors, switches, selects, numbers (see [Screens](screens.md#settings-in-home-assistant)). |

## The e-paper driver

[`components/zectrix_epd`](../components/zectrix_epd/) is an ESPHome display
platform for the 400x300 SSD2683 panel, ported from Zectrix's ESP-IDF
`zectrix_epd` component (MIT, see `LICENSE-zectrix-epd`). Its
[README](../components/zectrix_epd/README.md) has the YAML and C++ API.

- **Draw buffer.** One byte per pixel in PSRAM: a grey level 0-15 and a "tone"
  flag. `ink(g)` (alpha 0) is text, lines and solid shapes, thresholded on a
  1-bit refresh. `tone(g)` (alpha 255) is a flat grey fill: real grey on a
  16-grey refresh; on a 1-bit refresh light fills become white with an outline,
  dark ones black, and mid greys an 8x8 Bayer raster.
- **Its own task.** Panel transfers and BUSY waits run in a FreeRTOS task, so
  the main loop (API, audio) does not stall. If a refresh is still running, only
  the latest frame is queued.
- **Three refresh modes**, as measured on the device:

  | Mode | Time | |
  |---|---|---|
  | `FULL_MONO` | about 1.3 s | Black and white, visible flash. |
  | `FULL_GRAY` | about 6.6 s | 16 greys, visible flash. |
  | `PARTIAL` | about 0.8 s | 1-bit, no flash, only the given rectangles. |

  The **Diag: ...** sensors report the last time of each.
- **Partial on top of a grey page.** The vendor driver forbids a partial refresh
  after a 16-grey one. `set_partial_after_gray(true)` allows it: the grey frame,
  thresholded, becomes the base for the partials, and it is clean on the panel
  as long as the partial window holds only black and white. Without it, a
  partial after a grey refresh runs as `FULL_MONO`.
- **Partial windows.** The panel refreshes one window per partial. The driver
  uses the union of the rectangles, or one refresh per rectangle when the union
  is more than 1.5 times their combined area (a clock at the top and a timer at
  the bottom of a grey page). Windows are widened to 8 px in x.
- **Ghosting guard.** After `full_refresh_every` partials (30) the next partial
  becomes a `FULL_MONO`. On a grey base it stands down, and the UI renews the
  grey frame itself.
- **Fast mono (experiment).** `set_fast_mono(true)` uses Zectrix Lab's fast
  external waveform for full black-and-white refreshes from a 1-bit screen,
  about 0.4 s. Partials, the ghosting guard and grey frames keep the usual
  waveforms. Exposed as the **Fast refresh** switch.
- **Screenshot server.** `screenshot_port: <port>` on the display serves
  `GET /screenshot`, the frame the panel last got as a PGM, and
  `/screenshot?raw` for the draw buffer. Off by default; useful for checking
  a layout without a camera.

## The UI component

[`components/note4_ui`](../components/note4_ui/) owns what is drawn and decides
which refresh it costs. [`note4_ui.h`](../components/note4_ui/note4_ui.h) is the
contract: the core, the framework and every skin are written against it.

### Model and screens

`Model` holds everything a screen can show: clock and status, weather now, the
"Now" card, events and all-day items, the house rows, the conversation (question,
answer, words typed so far, pipeline step, microphone history), tomorrow's
forecast, the timer, and the active string table. The core writes it; skins only
read it.

`Screen` is one of `IDLE` (page of the day), `LISTEN`, `THINK`, `ANSWER`,
`WEATHER`, `TIMER`, `AGENDA`, `HOME`, `NIGHT`.

### Refresh policy

The core never refreshes the panel directly. It tells `Note4UI` what changed:

| Call | Meaning | Refresh |
|---|---|---|
| `show(screen)` | A new screen. | Full. |
| `changed(true)` | Only live regions moved (clock digits, timer, waveform, typed words). | Partial, over the skin's `live_regions()`. |
| `changed(false)` | The layout of the current screen changed. | Full. |
| `changed_lazy()` | Page-of-the-day data that can wait (weather, day brief, events, "in 2 h"). | Full, at once if the last full refresh is at least 15 minutes old or the device booted less than 3 minutes ago; otherwise with the next full refresh, at the latest 15 minutes after the last one. Dropped when another screen is up, since the page is redrawn when it returns. |

`Note4UI::loop()` turns pending requests into one refresh at a time, no more
often than every 250 ms, so bursts coalesce. A full request supersedes pending
partial ones.

A full refresh is 16-grey when the **16 greys** switch is on and either the
skin's `gray_allowed(screen)` is true and the screen has no live regions
(`WEATHER`, `AGENDA`, `HOME` by default), or the screen is `IDLE` or `NIGHT`
with "grey live" on. Otherwise it is 1-bit. An answer that is still being typed
is never grey.

**Grey live.** With `set_gray_live(true)` (tied to the **16 greys** switch) the
page of the day and the night clock are grey pages whose clock ticks as partial
refreshes on top. After `GRAY_LIVE_RENEW` (60) partials on the page of the day,
or `GRAY_NIGHT_RENEW` (180) on the night clock, the UI renews the grey frame
with a full grey refresh: about hourly and every 3 hours, since the clock ticks
once a minute.

Rule for skins: live regions must sit on pure white or pure black. A partial
refresh is 1-bit, and grey under it turns into dots.

### Power management

`cpu_min_mhz` in the `note4_ui:` block turns on ESP-IDF dynamic frequency
scaling (and the tickless idle that light sleep needs).
`Note4UI::set_light_sleep()` reconfigures power management with light sleep on
or off; before turning it on it disables pin isolation during sleep for every
GPIO, so the power latch holds. The core's `listen_policy` script decides when.
See [Battery and power](power.md).

## Skins

A skin is a class derived from `Skin` in
[`note4_ui.h`](../components/note4_ui/note4_ui.h):

| Method | |
|---|---|
| `id()` | The id used by `skin:` and the **Skin** select (`"swiss"`). |
| `draw(display, screen, model)` | Draws a whole screen. |
| `live_regions(screen, model)` | The rectangles that change between full refreshes on that screen. They must lie on white or black. |
| `gray_allowed(screen)` | May this screen use a 16-grey full refresh? Default: `WEATHER`, `AGENDA`, `HOME`. |
| `own_page(screen)` | Does the skin draw `AGENDA`, `HOME` or `NIGHT` itself? Default false: the shared pages are used. |

Each skin has `skin_<id>.h` / `skin_<id>.cpp` in `components/note4_ui` and a
package `base/skins/<id>.yaml`. The package declares the skin's fonts (prefixed
with the skin id, so several skins can be compiled in together; text fonts use
`GF_Latin_Core` so every screen language is covered), and registers the skin
from an `on_boot` lambda at priority -50:

```cpp
note4_ui::SwissFonts f;
f.title = id(swiss_title);
// ...
id(ui).add_skin(new note4_ui::SwissSkin(f));
```

The core applies the restored **Skin** choice at -500, after every package has
registered. A skin that is not compiled in is refused by `set_skin()`.

Shared code:

| File | |
|---|---|
| [`canvas.cpp`](../components/note4_ui/canvas.cpp) | The drawing helpers declared in `note4_ui.h`: text at a baseline with letter spacing, wrapping, fixed-width digits, rectangles, circles, arcs, polygons, bitmaps. No anti-aliasing of shapes. |
| [`ui_util.h`](../components/note4_ui/ui_util.h) / `.cpp` | Helpers in namespace `uu`: case mapping, fitting and wrapping phrases, number formats, forecast maths, the answer layout and typing rectangles, the conversation steps strip, answer sizing by length. |
| [`skin_efgh.h`](../components/note4_ui/skin_efgh.h) | Header-only helpers shared by poster, dial, pixel and quiet. |

To add a skin: write the class and its package, add its id to the `skin_select`
options in `core.yaml`, and add the package to `ci/local.yaml` and to the
`files:` list in `note4-va.yaml`.

## Shared pages

[`pages.cpp`](../components/note4_ui/pages.cpp) draws today's plan (`AGENDA`),
the house (`HOME`) and the night clock (`NIGHT`) for every skin that does not
draw them itself (none does at the moment). They use their own fonts, the
`page_*` fonts declared in `core.yaml` and handed over with
`set_page_fonts()` / `set_page_value_font()`. `AGENDA` and `HOME` are static
16-grey pages; `NIGHT` is a grey page whose clock is its one live region.

## Strings and translations

Every phrase the skins and the core draw comes from a `Strings` table
([`strings.h`](../components/note4_ui/strings.h),
[`strings.cpp`](../components/note4_ui/strings.cpp)), one per language:
`en`, `pl`, `de`, `nl`, `fr`, `es`. `Note4UI::set_language()` picks one from the
`language:` substitution at boot; skins read it as `const Strings &T = *m.tr;`.

The tables hold weekday and month names, the date format, the decimal
separator, weather condition words keyed by Home Assistant condition, labels,
hints and patterns with `{}` placeholders (filled with `subst()`). Phrases are
stored in sentence case; each skin applies its own case with the UTF-8 helpers,
which cover ASCII, Latin-1 and Latin Extended-A.

To add a language: copy `make_en()` in `strings.cpp`, translate every field and
add it to `strings_for()`. Every glyph must exist in the skins' text fonts; the
few fonts restricted to listed glyphs need the new letters added. Latin scripts
only for now.

## Audio

The audio comes from an external component, a fork of
[esphome-audio-stack](https://github.com/n-IA-hane/esphome-audio-stack) pinned
to a tag (`esp_audio_stack` and `esp_aec`). It owns the I2S bus and the ES8311
codec directly.

- **One codec, both directions.** The ES8311 is both the microphone ADC and the
  speaker DAC.
- **Echo reference from the codec itself.** With `no_dac_ref: false` the ES8311
  runs in "digital feedback" mode: the I2S RX frame is stereo, left the
  microphone, right what the DAC is playing, sample-aligned. The stack runs a
  2-channel bus with `use_stereo_aec_reference: true` and
  `reference_channel: right`, and `esp_aec` cancels the device's own voice from
  the microphone. That is what lets the wake word work while the device talks.
  [HARDWARE.md](HARDWARE.md#audio-es8311-digital-feedback) has the details.
- **Rates.** The bus runs at 48 kHz (`audio_bus_rate`), the only rate confirmed
  working end to end on the device; the stack decimates the microphone to the
  16 kHz that `esp_aec`, the wake word and speech-to-text use.
- **AEC mode** `sr_low_cost` by default, switchable live but not restored at
  boot (re-initialising the canceller is a large DMA allocation).
- **Wake word.** `micro_wake_word` runs on the raw microphone stream with its
  own gain (`mww_gain_factor`), gated by VAD. Three models (`alexa`,
  `okay_nabu`, `hey_jarvis`; Home Assistant picks one) and an internal "Stop"
  model that is enabled only while something rings, replies or plays.
- **Media player.** The `speaker` media player plays replies and the three
  sounds, which are fetched at compile time and stored in flash, so the alarm
  needs no network. Its presence is also what makes Home Assistant offer the
  wake word picker.
- **Replies elsewhere.** With **TTS output** set to `External player` the reply
  URL goes to `external_media_player_id`, and the amplifier (GPIO46) is cut
  for the local copy rather than stopping its playback.
- **Barge-in and safety nets.** A wake word heard mid-reply stops the reply and
  starts a new conversation; the wake word is restarted at TTS start so it
  listens during the reply. A watchdog restarts the wake word when it has been
  off for 40 s with the assistant idle, and the amplifier is switched back on
  every 30 s while no reply plays.

The audio stack, the pipeline handlers, barge-in, the stop word, the timer
alarm, TTS routing and the watchdog are ported from the ESP32-S3-BOX-3 voice
assistant core
([esphome-esp32-s3-box-3-va](https://github.com/MichalZaniewicz/esphome-esp32-s3-box-3-va));
many comments carry measurements from that device and say so.
