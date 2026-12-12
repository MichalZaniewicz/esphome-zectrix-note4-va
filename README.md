<div align="center">

<img src="docs/media/hero.webp" alt="Voice assistant on e-paper: the Zectrix Note 4 showing a typed answer" width="100%">

# ESPHome Voice Assistant for the Zectrix Note 4

**Ask out loud. Hear the answer. Find it typed on paper, on your fridge.**

A Home Assistant voice satellite for the Zectrix Note 4 e-paper device:<br>
an on-device wake word, the full Assist pipeline, and a page of the day that stays on the screen without power.

[![Install from the browser](https://img.shields.io/badge/INSTALL%20FROM%20THE%20BROWSER-F08A4B?style=for-the-badge&logo=googlechrome&logoColor=white)](https://michalzaniewicz.github.io/esphome-zectrix-note4-va/)

<sub>A USB-C cable and Chrome or Edge, nothing to build. The Note 4 asks for its language, room and look on its own screen.</sub>

[![Build](https://img.shields.io/github/actions/workflow/status/MichalZaniewicz/esphome-zectrix-note4-va/build.yml?branch=main&style=flat-square&label=build&logo=github)](https://github.com/MichalZaniewicz/esphome-zectrix-note4-va/actions)
[![Release](https://img.shields.io/github/v/release/MichalZaniewicz/esphome-zectrix-note4-va?style=flat-square&label=release&color=2e7d32)](https://github.com/MichalZaniewicz/esphome-zectrix-note4-va/releases/latest)
[![ESPHome 2026.7+](https://img.shields.io/badge/ESPHome-2026.7%2B-000000?style=flat-square&logo=esphome&logoColor=white)](https://esphome.io)
[![Home Assistant](https://img.shields.io/badge/Home%20Assistant-Assist-18BCF2?style=flat-square&logo=homeassistant&logoColor=white)](https://www.home-assistant.io/voice_control/)
[![Skins: 9](https://img.shields.io/badge/skins-9-555555?style=flat-square)](#nine-skins)
[![Languages: 6](https://img.shields.io/badge/screen%20languages-6-555555?style=flat-square)](#six-languages)
[![License: MIT](https://img.shields.io/badge/license-MIT-555555?style=flat-square)](LICENSE)

[**Video**](#video) · [**How it works**](#how-it-works) · [**Screens**](#see-it-in-motion) · [**Skins**](#nine-skins) · [**Blueprints**](#home-assistant-blueprints) · [**Install**](https://michalzaniewicz.github.io/esphome-zectrix-note4-va/) · [**Quick start**](#quick-start) · [**Docs**](docs/README.md) · [**Roadmap**](#roadmap)

</div>

> [!NOTE]
> **Version 1.0.0 is out.** The firmware has run on a Note 4 since 29 November
> 2026, and everything on this page works and was tested there: the wake word
> and Assist conversations, every screen, all nine skins, the blueprints, timers
> and the battery saver. Every screen shown here is a real frame captured from
> the panel. [Install it from the browser](https://michalzaniewicz.github.io/esphome-zectrix-note4-va/),
> or build your own config.

> [!TIP]
> ⭐ **Like where this is going?** A star is real motivation to keep it going.
>
> ☕ Want to say thanks another way? You can [buy me a coffee](https://buymeacoffee.com/zanula).

<!-- The badges live OUTSIDE the alert on purpose: Home Assistant rewrites a
GitHub alert into <ha-alert> and drops every child whose textContent is empty,
which silently removes any <img> placed inside it. -->

<div align="center">

[![Star this repo](https://img.shields.io/github/stars/MichalZaniewicz/esphome-zectrix-note4-va?style=for-the-badge&logo=github&label=STAR%20THIS%20REPO&labelColor=555555&color=ffc107)](https://github.com/MichalZaniewicz/esphome-zectrix-note4-va) [![Buy me a coffee](https://img.shields.io/badge/BUY%20ME%20A%20COFFEE-FFDD00?style=for-the-badge&logo=buymeacoffee&logoColor=black)](https://buymeacoffee.com/zanula)

</div>

## Video

<div align="center">





https://github.com/user-attachments/assets/0dd5dfe8-e414-4737-845b-c709990e853d







<sub>Every screen is a real frame from the panel, placed on the manufacturer's photo of the device.</sub>

</div>

## How it works

<div align="center">
<img src="docs/media/how-it-works.webp" alt="How it works: your voice goes to the Note 4, Home Assistant Assist answers, the answer is typed on paper; blueprints feed the forecast, events, the Now card, the house and a picture with the answer" width="100%">
</div>

The wake word runs on the device. Your question goes to the Home Assistant Assist
pipeline you already use (speech-to-text, a conversation agent or an LLM,
text-to-speech). While the reply is spoken, the e-paper types it out a few words
per partial refresh, and the answer stays on the screen until you look away. An
LLM agent can also draw with it: bars for the week's weather, a line for
electricity prices, a timetable, recipe steps or one big number, laid out by the
device. The
rest of the time the device shows a **page of the day** that Home Assistant keeps
current through four blueprints, with today's plan, tomorrow's forecast and the
house one button away. Home Assistant can also leave an **announcement on paper**:
"Dinner is ready" or "Laundry is done", with an icon and a style, spoken and kept
on the screen until someone presses OK. While it waits, the green LED gives a
short blink every few seconds, so you can see from across the room that there is
something to read.

## See it in motion

<table>
<tr>
<td width="50%" align="center"><img src="docs/media/conversation.webp" alt="A conversation: wake word, live waveform, thinking, the answer typed while it is spoken" width="100%"><br><b>A conversation</b><br><sub>"Alexa" → live waveform → what it heard and each Assist step → the answer typed while it is spoken.</sub></td>
<td width="50%" align="center"><img src="docs/media/now-card.webp" alt="The Now card: a day brief, a window left open, a water-leak alarm in negative" width="100%"><br><b>The "Now" card</b><br><sub>One thing that matters right now: a day brief, a window left open, or an alarm drawn in negative.</sub></td>
</tr>
<tr>
<td width="50%" align="center"><img src="docs/media/visual.webp" alt="Pictures with the answer: bars for the week's rain, a line for today's temperature, a list, one big figure" width="100%"><br><b>A picture with the answer</b><br><sub>Your LLM agent sends the values; the device draws bars, a line, a list or one big figure.</sub></td>
<td width="50%" align="center"><img src="docs/media/setup.webp" alt="Setup on the device: language, room, listening on battery, look" width="100%"><br><b>Set up on its own screen</b><br><sub>After the browser install: language, room, listening on battery and the look, with the button.</sub></td>
</tr>
<tr>
<td width="50%" align="center"><img src="docs/media/notice.webp" alt="Announcements on paper: a note, important, urgent and good news, the LED blinking until OK" width="100%"><br><b>Announcements on paper</b><br><sub>Said out loud and kept until OK; the LED blinks while it waits. OK tells Home Assistant it was read.</sub></td>
<td width="50%" align="center"><img src="docs/media/notice-styles.png" alt="The four announcement styles: a note, important, urgent in negative, good news with confetti" width="100%"><br><b>Four styles, 46 icons</b><br><sub>A note, important, urgent (in negative) and good news, with the icons named as in Home Assistant.</sub></td>
</tr>
</table>

<table>
<tr>
<td width="25%" align="center"><img src="docs/media/screen-listen.png" alt="Listening screen" width="100%"><br><sub><b>Listening</b>, a live waveform</sub></td>
<td width="25%" align="center"><img src="docs/media/screen-think.png" alt="Thinking screen" width="100%"><br><sub><b>Thinking</b>, each Assist step</sub></td>
<td width="25%" align="center"><img src="docs/media/screen-answer.png" alt="Answer screen" width="100%"><br><sub><b>Answer</b>, with its key facts</sub></td>
<td width="25%" align="center"><img src="docs/media/screen-timer.png" alt="Timer screen" width="100%"><br><sub><b>Timer</b>, set by voice</sub></td>
</tr>
<tr>
<td width="25%" align="center"><img src="docs/media/screen-forecast.png" alt="Tomorrow's forecast" width="100%"><br><sub><b>Tomorrow</b>, hour by hour</sub></td>
<td width="25%" align="center"><img src="docs/media/screen-agenda.png" alt="Today's plan" width="100%"><br><sub><b>Today's plan</b>, as a day view</sub></td>
<td width="25%" align="center"><img src="docs/media/screen-home.png" alt="The house page" width="100%"><br><sub><b>The house</b>, up to eight cells</sub></td>
<td width="25%" align="center"><img src="docs/media/screen-night.png" alt="Night clock" width="100%"><br><sub><b>Night clock</b>, 23:00 to 6:00</sub></td>
</tr>
</table>

## Nine skins

One firmware, nine looks. Pick one with `skin:` in your config, or switch live
with the **Skin** select in Home Assistant. The plan, house and night pages are
shared by all of them.

<div align="center">
<img src="docs/media/skins.webp" alt="The page of the day cycling through all nine skins" width="80%">
</div>

<table>
<tr>
<td width="33%" align="center"><img src="docs/media/skin-atlas.webp" alt="atlas skin" width="100%"><br><b><code>atlas</code></b><br><sub>The flagship, designed on the panel: grey bands, a day track.</sub></td>
<td width="33%" align="center"><img src="docs/media/skin-paper.webp" alt="paper skin" width="100%"><br><b><code>paper</code></b><br><sub>Serif, editorial, a notebook on the fridge.</sub></td>
<td width="33%" align="center"><img src="docs/media/skin-swiss.webp" alt="swiss skin" width="100%"><br><b><code>swiss</code></b><br><sub>Strict grid, huge numerals, one black block.</sub></td>
</tr>
<tr>
<td width="33%" align="center"><img src="docs/media/skin-instrument.webp" alt="instrument skin" width="100%"><br><b><code>instrument</code></b><br><sub>Monospace, numbered fields, a lab instrument.</sub></td>
<td width="33%" align="center"><img src="docs/media/skin-tiles.webp" alt="tiles skin" width="100%"><br><b><code>tiles</code></b><br><sub>Rounded tiles in greys, friendly widgets.</sub></td>
<td width="33%" align="center"><img src="docs/media/skin-poster.webp" alt="poster skin" width="100%"><br><b><code>poster</code></b><br><sub>Bold geometry, the clock in a black circle.</sub></td>
</tr>
<tr>
<td width="33%" align="center"><img src="docs/media/skin-dial.webp" alt="dial skin" width="100%"><br><b><code>dial</code></b><br><sub>An analogue watch face with sub-dials.</sub></td>
<td width="33%" align="center"><img src="docs/media/skin-pixel.webp" alt="pixel skin" width="100%"><br><b><code>pixel</code></b><br><sub>Pixel fonts and windows, a retro handheld.</sub></td>
<td width="33%" align="center"><img src="docs/media/skin-quiet.webp" alt="quiet skin" width="100%"><br><b><code>quiet</code></b><br><sub>Almost empty: one big thing, the rest a whisper.</sub></td>
</tr>
</table>

## Six languages

<div align="center">
<img src="docs/media/languages.webp" alt="The same page of the day in English, Polish, German, Dutch, French and Spanish" width="100%">
</div>

Everything the panel draws is English by default. Set `language:` in the thin
config's `substitutions:` for another one:

```yaml
substitutions:
  language: de    # en (default), pl, de, nl, fr, es
```

| Code | Language | |
|---|---|---|
| `en` | English | default |
| `pl` | Polish | native |
| `de` | German | review by native speakers welcome |
| `nl` | Dutch | review by native speakers welcome |
| `fr` | French | review by native speakers welcome |
| `es` | Spanish | review by native speakers welcome |

The German, Dutch, French and Spanish tables were written without a native
speaker. If a word reads wrong or a better short form exists, a pull request
against [components/note4_ui/strings.cpp](components/note4_ui/strings.cpp) is
the fix.

<details>
<summary>What the language setting covers</summary>

<br>

Only the on-screen text: labels, weekday and month names, weather words, hints.
Home Assistant entity names stay English, and what the assistant hears and says
is the language of the Assist pipeline you pick in Home Assistant. Text you push
with the actions (event titles, the "Now" card, the forecast summary) is shown as
sent, so send it in the same language; the blueprints take the same language
codes. A new language is one more table in
[components/note4_ui/strings.cpp](components/note4_ui/strings.cpp). Latin
scripts only for now: some skin fonts have no Cyrillic or Greek, and CJK fonts do
not fit in flash.

</details>

## What it does

- **Voice assistant.** On-device wake word (`alexa`, `okay nabu`, `hey jarvis`,
  picked in Home Assistant) via `micro_wake_word`, the full Assist pipeline, and
  "Stop" on its own to silence an alarm or cut a reply short.
- **Full duplex.** Through
  [esp_audio_stack](https://github.com/MichalZaniewicz/esphome-audio-stack) and
  esp_aec, with the ES8311's own DAC feedback as the echo reference, so the wake
  word works while the device is talking.
- **An e-paper interface.** Listening (live waveform), thinking (the heard
  question and each step), answering (typed while it is spoken, with its key
  facts), then back to the page of the day. The clock ticks and the answer types
  with partial refreshes, so the panel only flashes when the page changes.
- **Five pages, one button apart.** The page of the day (clock, weather, today's
  timeline, what's next, the "Now" card), today's plan as a day view, tomorrow's
  forecast hour by hour, the house, and a running timer. Between 23:00 and 6:00
  a quiet night clock.
- **Voice timers** with an alarm that always rings on the device.
- **Replies on another speaker** if the room has one (`TTS output` select).
- **Buttons.** OK talks (or stops whatever is going on), a 2 s hold silences the
  alarm; UP/DOWN step through the pages; DOWN is the power key (hold 3 s to
  switch off on battery).
- **Battery.** A **Battery saver** switch turns the wake word off on battery (OK
  still talks) and lets the chip sleep between Wi-Fi beacons; **Sleep at night**
  puts it into deep sleep until morning. With both on, one charge lasts about
  five days (measured: 98 % to 6 % in 113 hours of ordinary use), against about
  a day always listening. **Quiet at night** turns the wake word off for the
  night hours only. Details in [Battery and power](docs/power.md).

## Home Assistant blueprints

The device only draws; these blueprints feed it. Import them, then create one
automation from each you want. They write their texts in any of the six screen
languages and can run as often as they like: the device ignores a resend that
changes nothing, so the e-paper only refreshes when the content does. More in
[docs/blueprints.md](docs/blueprints.md).

| Blueprint | What it sends | |
|---|---|---|
| ["Now" card](blueprints/automation/note4_now_card.yaml) | The one thing that matters: an alarm (smoke, gas, CO, leak), then a window open too long, a weather warning, a vacuum in error, a plant with a problem or a recent event, else a one-sentence day brief written by AI Task every morning. | [![Import](https://my.home-assistant.io/badges/blueprint_import.svg)](https://my.home-assistant.io/redirect/blueprint_import/?blueprint_url=https%3A%2F%2Fgithub.com%2FMichalZaniewicz%2Fesphome-zectrix-note4-va%2Fblob%2Fmain%2Fblueprints%2Fautomation%2Fnote4_now_card.yaml) |
| [Tomorrow's forecast](blueprints/automation/note4_forecast.yaml) | Hourly temperature and rain for 6:00-24:00 tomorrow, high/low, when rain starts, wind, humidity, sunrise and sunset, from any weather entity with hourly and daily forecasts. | [![Import](https://my.home-assistant.io/badges/blueprint_import.svg)](https://my.home-assistant.io/redirect/blueprint_import/?blueprint_url=https%3A%2F%2Fgithub.com%2FMichalZaniewicz%2Fesphome-zectrix-note4-va%2Fblob%2Fmain%2Fblueprints%2Fautomation%2Fnote4_forecast.yaml) |
| [Today's events](blueprints/automation/note4_calendar.yaml) | The day timeline, all-day items and the "next" line from one or more calendars. | [![Import](https://my.home-assistant.io/badges/blueprint_import.svg)](https://my.home-assistant.io/redirect/blueprint_import/?blueprint_url=https%3A%2F%2Fgithub.com%2FMichalZaniewicz%2Fesphome-zectrix-note4-va%2Fblob%2Fmain%2Fblueprints%2Fautomation%2Fnote4_calendar.yaml) |
| [A picture with the answer](blueprints/script/note4_visual.yaml) | Not an automation but a tool for your LLM conversation agent: while it answers, it can put bars, a line, a list or one big number on the screen, and the device does the layout. | [![Import](https://my.home-assistant.io/badges/blueprint_import.svg)](https://my.home-assistant.io/redirect/blueprint_import/?blueprint_url=https%3A%2F%2Fgithub.com%2FMichalZaniewicz%2Fesphome-zectrix-note4-va%2Fblob%2Fmain%2Fblueprints%2Fscript%2Fnote4_visual.yaml) |
| [Announcement on paper](blueprints/script/note4_announce.yaml) | A script to call from any automation: a message with an icon (46, named as in Home Assistant) and a style (note, important, urgent, good news), said out loud and kept on the screen until someone presses OK. | [![Import](https://my.home-assistant.io/badges/blueprint_import.svg)](https://my.home-assistant.io/redirect/blueprint_import/?blueprint_url=https%3A%2F%2Fgithub.com%2FMichalZaniewicz%2Fesphome-zectrix-note4-va%2Fblob%2Fmain%2Fblueprints%2Fscript%2Fnote4_announce.yaml) |
| [The house](blueprints/automation/note4_home.yaml) | Up to eight entities for the house page (temperatures, humidity, windows, doors, locks, the vacuum, power), each with its pictogram, and alerts when something needs attention. | [![Import](https://my.home-assistant.io/badges/blueprint_import.svg)](https://my.home-assistant.io/redirect/blueprint_import/?blueprint_url=https%3A%2F%2Fgithub.com%2FMichalZaniewicz%2Fesphome-zectrix-note4-va%2Fblob%2Fmain%2Fblueprints%2Fautomation%2Fnote4_home.yaml) |

Every blueprint asks for the **device name**: the ESPHome `name` with dashes
turned into underscores (`note4-va` becomes `note4_va`), which is how Home
Assistant names the device's actions.

## Quick start

**From the browser, nothing to build.** Open the
[install page](https://michalzaniewicz.github.io/esphome-zectrix-note4-va/) in
Chrome or Edge, plug the Note 4 in by USB-C and press **Connect and install**.
The page puts the ready-made firmware on it and gives it your Wi-Fi over the
cable; then the Note 4 asks for its language, room, listening and look on its
own screen. Home Assistant finds it, and new versions arrive there as a
firmware update.

**Your own config in ESPHome.** For everything the substitutions offer (wake
word sound, timezone, an external speaker, only the skins you want). Requires
**ESPHome 2026.7.0+**. The full walk-through, including a backup of the factory
firmware first, is in [docs/installation.md](docs/installation.md).

1. Copy `secrets.example.yaml` to `secrets.yaml` and fill in your Wi-Fi (2.4 GHz).
2. Copy **`note4-va.yaml`** next to it and edit the `substitutions:` at the top
   (name, skin, room, language, weather entity, timezone). Delete the skin lines
   you will never use: each one costs flash and build time.
3. First flash over USB, then updates go wireless:
   ```
   esphome run note4-va.yaml
   ```
4. In Home Assistant the new ESPHome device appears; open **Configure** and
   assign an Assist pipeline.
5. Import the blueprints above and create an automation from each.
6. Say "Alexa", or press OK.

After changing anything in the core, run `esphome clean` before the next build,
otherwise ESPHome reuses the cached copy of the remote package.

## Documentation

The same pages are mirrored in the [wiki](https://github.com/MichalZaniewicz/esphome-zectrix-note4-va/wiki).

| | |
|---|---|
| [Installation](docs/installation.md) | Backup, the thin config, first flash, updates, adding it to Home Assistant |
| [Blueprints](docs/blueprints.md) | The blueprints and every device action they call |
| [Screens and buttons](docs/screens.md) | Every screen, the buttons, the skins, the languages, the settings in Home Assistant |
| [Battery and power](docs/power.md) | Measured battery life, the battery saver, light sleep, how often the panel refreshes |
| [Troubleshooting](docs/troubleshooting.md) | Wi-Fi, "No HA", a wake word that does not react, no sound, ghosting, logs |
| [Architecture](docs/architecture.md) | For contributors: the driver, the refresh policy, the skin API, translations, audio |
| [Hardware notes](docs/HARDWARE.md) | Pin map, power latch, battery curve, codec, what other Note 4 projects found |

## Roadmap

- [x] E-paper driver ported from Zectrix's reference (full 1-bit, partial 1-bit, full 16 greys), on its own task
- [x] Voice side ported from the [Box-3 project](https://github.com/MichalZaniewicz/esphome-esp32-s3-box-3-va): wake word, echo cancellation, timers, "Stop"
- [x] Runs on a Note 4: power latch, speaker and microphone at 48 kHz, echo-cancellation reference, refresh timings ([bring-up](docs/HARDWARE.md#bring-up-checklist))
- [x] Nine skins tuned on the real panel, partial refreshes on top of a 16-grey page
- [x] Today's plan, the house page and the night clock
- [x] Four Home Assistant blueprints
- [x] Pictures with the answer: the LLM agent draws bars, lines, lists and numbers
- [x] Announcements on paper: icons, four styles, kept until OK
- [x] Battery saver with light sleep, fewer full refreshes
- [x] Battery life over a full charge, measured: about five days with the battery saver and deep sleep at night
- [x] Install from the browser, then set up on the device's own screen; a [configurator](https://michalzaniewicz.github.io/esphome-zectrix-note4-va/wizard/) for a config of your own
- [x] First release: [1.0.0](https://github.com/MichalZaniewicz/esphome-zectrix-note4-va/releases/tag/v1.0.0)

## Reference

<details>
<summary><b>Home Assistant actions</b></summary>

<br>

Home Assistant pushes what the pages show. The actions appear as
`esphome.<name>_<action>`, e.g. `esphome.note4_va_set_now`. The blueprints call
them for you; [docs/blueprints.md](docs/blueprints.md) has the details.

| Action | Variables | What it does |
|---|---|---|
| `set_now` | `level` int (0 brief, 1 to do, 2 alarm), `title`, `body`, `detail`, `icon` | The "Now" card. Level 2 is drawn in negative and brings the page of the day up. Icons: `window`, `wind`, `plant`, `vacuum`, `school`, `flood`, `smoke`, `brief` |
| `set_forecast` | `day`, `date`, `hi` float, `lo` float, `summary`, `detail`, `temps` float[19], `rain` float[19], `rain_start` float, `wind`, `humidity`, `sunrise`, `sunset` | Tomorrow's forecast. `temps` / `rain` (mm) are hourly for 6:00-24:00; `rain_start` is an hour (15.5 = 15:30), negative for none |
| `set_events` | `starts` float[], `ends` float[], `titles` string[], `next_time`, `next_title`, `next_in` | Today's timeline (hours as floats) and the "next" line |
| `set_allday` | `titles` string[] | Today's all-day items |
| `set_home` | `labels` string[], `values` string[], `alerts` bool[] | The house page, up to eight cells |
| `set_home_icons` | `icons` string[] | One pictogram per house cell |
| `set_weather_now` | `condition`, `temperature` float, `high` float, `low` float (NaN for none) | Weather now on the page of the day, for a device without its own `weather_entity`. The forecast blueprint sends it |
| `show_notice` | `message`, `title`, `icon`, `style` (`note`, `important`, `urgent`, `joy`), `sender` | An announcement on paper, kept until OK; then HA gets the `esphome.note4_notice_read` event. Silent: the announcement blueprint speaks it |
| `clear_notice` | | Takes the announcement down |
| `show_screen` | `name`: `idle`, `agenda`, `weather`, `home`, `night`, `timer` | Switch screen. Ignored during a conversation |

```yaml
action: esphome.note4_va_set_now
data:
  level: 1
  title: "Window open"
  body: "Bathroom · 12 min"
  detail: "heating paused"
  icon: window
```

Weather now comes from `weather_entity` on its own (its state and its
`temperature` attribute); today's high/low from the optional
`weather_high_entity` / `weather_low_entity` sensors.

</details>

<details>
<summary><b>Grey or black and white</b></summary>

<br>

The panel draws 16 greys only on a full refresh, which takes about 6.6 s;
partial refreshes (about 0.8 s) are 1-bit. On the real panel a 1-bit partial on
top of a grey page turned out clean, so the page of the day is a 16-grey page
with the clock ticking on top, renewed once an hour. Conversation and timer
screens stay black and white for speed. The **16 greys** switch turns all of it
1-bit. [docs/HARDWARE.md](docs/HARDWARE.md) and
[docs/architecture.md](docs/architecture.md) have the details.

</details>

<details>
<summary><b>Repository layout</b></summary>

<br>

```
note4-va.yaml            # YOUR config: copy + edit this (pulls the rest from GitHub)
secrets.example.yaml     # copy to secrets.yaml
base/
  core.yaml              # the always-on core, pulled as a remote package
  skins/<name>.yaml      # one package per skin (fonts + registration)
  sounds/                # wake beep, boot chime, timer alarm
components/
  zectrix_epd/           # e-paper display driver (SSD2683, ported from Zectrix)
  note4_ui/              # UI model, refresh policy, skins, shared pages, string tables
blueprints/automation/   # the four Home Assistant blueprints
blueprints/script/       # the agent's picture tool, announcements on paper
ci/local.yaml            # validates/compiles the working tree (CI uses this)
docs/                    # documentation, hardware notes, media
```

</details>

## Credits

The e-paper panel driver is ported from Zectrix's ESP-IDF `zectrix_epd`
component (MIT, see `components/zectrix_epd/LICENSE-zectrix-epd`). Audio:
[n-IA-hane/esphome-audio-stack](https://github.com/n-IA-hane/esphome-audio-stack).
The timer sound is Home Assistant Voice PE's. Device photo: Zectrix; the screens
on it are real frames captured from the panel. Hardware notes owe a lot to the
NOTE4 community firmware projects listed in [docs/HARDWARE.md](docs/HARDWARE.md).

## License

MIT, see [LICENSE](LICENSE).
