# Blueprints

The device only draws. Home Assistant decides what is worth showing and pushes
it with a few device actions. Four blueprints in
[`blueprints/automation/`](../blueprints/automation/) do that for you: import the
ones you want, then create one automation from each.

| Blueprint | Feeds | Import |
|---|---|---|
| ["Now" card](#now-card) | The card on the page of the day: the one thing that matters right now. | [![Import](https://my.home-assistant.io/badges/blueprint_import.svg)](https://my.home-assistant.io/redirect/blueprint_import/?blueprint_url=https%3A%2F%2Fgithub.com%2FMichalZaniewicz%2Fesphome-zectrix-note4-va%2Fblob%2Fmain%2Fblueprints%2Fautomation%2Fnote4_now_card.yaml) |
| [Tomorrow's forecast](#tomorrows-forecast) | The forecast page, and the night clock's line about tomorrow. | [![Import](https://my.home-assistant.io/badges/blueprint_import.svg)](https://my.home-assistant.io/redirect/blueprint_import/?blueprint_url=https%3A%2F%2Fgithub.com%2FMichalZaniewicz%2Fesphome-zectrix-note4-va%2Fblob%2Fmain%2Fblueprints%2Fautomation%2Fnote4_forecast.yaml) |
| [Today's events](#todays-events) | The day timeline and "next" line on the page of the day, and the plan page. | [![Import](https://my.home-assistant.io/badges/blueprint_import.svg)](https://my.home-assistant.io/redirect/blueprint_import/?blueprint_url=https%3A%2F%2Fgithub.com%2FMichalZaniewicz%2Fesphome-zectrix-note4-va%2Fblob%2Fmain%2Fblueprints%2Fautomation%2Fnote4_calendar.yaml) |
| [The house page](#the-house-page) | Up to eight cells: temperatures, windows, the vacuum, anything. | [![Import](https://my.home-assistant.io/badges/blueprint_import.svg)](https://my.home-assistant.io/redirect/blueprint_import/?blueprint_url=https%3A%2F%2Fgithub.com%2FMichalZaniewicz%2Fesphome-zectrix-note4-va%2Fblob%2Fmain%2Fblueprints%2Fautomation%2Fnote4_home.yaml) |

## Inputs every blueprint shares

| Input | What to enter |
|---|---|
| **Device name** | The ESPHome `name` with dashes turned into underscores: `note4-va` becomes `note4_va`. Home Assistant names the device's actions after it (`esphome.note4_va_set_forecast`). |
| **Note 4 online entity** | Optional. Any entity of the Note 4, such as its **Battery** sensor. When it comes back from `unavailable` (after a restart or an update) the blueprint sends its data at once instead of waiting for its next scheduled run. |
| **Language** | `en`, `pl`, `de`, `nl`, `fr` or `es`. The language of the texts the blueprint writes (day names, "Rain from 15:00", "in 2 h", "open 12 min"). Set it to the device's `language:`. |

## Resends cost nothing

The blueprints run on a schedule as well as on changes. That is safe: the device
compares every call with what it already has and ignores one that changes
nothing, so the e-paper only refreshes when the content does.

## "Now" card

[`note4_now_card.yaml`](../blueprints/automation/note4_now_card.yaml), Home
Assistant 2025.8 or newer.

Picks one item, highest priority first, and sends it with `set_now`:

| Level | When | How it looks |
|---|---|---|
| 2, alarm | Any of the alarm sensors is on. | Drawn in negative, and brings the page of the day up from any other page. |
| 1, to do | A window or door open longer than the set time, a weather warning, a vacuum in error, a plant with a problem, or an event entity that fired recently (in that order). | Drawn at once. |
| 0, brief | Nothing of the above. | One sentence about the day. |

Every section is optional:

| Section | Inputs |
|---|---|
| Alarms | **Alarm sensors**: binary sensors of class smoke, gas, carbon monoxide, moisture or safety. |
| Things to do | **Windows and doors** and **Open for at least** (default 10 min); **Weather warnings** (binary sensors such as MeteoAlarm; the `headline` or `event` attribute becomes the title); **Vacuums** (shown in `error`); **Plants** (shown in `problem`); **Events** (event entities) and **Show events for** (default 3 h). |
| Day brief | **AI Task entity** and **Text helper for the brief** (an `input_text` with max length 255), both needed for an AI-written sentence; **Write the brief at** (default 06:30) for today; **Write tomorrow's brief at** (default 19:00) for tomorrow; **Calendars** and **Weather** the brief may mention. Without an AI Task entity a plain default sentence is shown. |

Runs on any change of the chosen entities, every 5 minutes, at Home Assistant
start, and at the two brief times.

The night clock shows the day brief under the clock (in the evening, the one
about tomorrow); without a brief it shows tomorrow's forecast instead.

## Tomorrow's forecast

[`note4_forecast.yaml`](../blueprints/automation/note4_forecast.yaml), Home
Assistant 2024.10 or newer.

| Input | |
|---|---|
| **Weather** | A weather entity that offers both hourly and daily forecasts (Met.no does). |

Sends with `set_forecast`: the day name and date, high and low, the hourly
temperature and rain for 6:00 to 24:00 tomorrow, when rain starts (or "No
rain") and the total, wind, humidity, sunrise and sunset (from `sun.sun`).

Runs every 30 minutes and at Home Assistant start.

## Today's events

[`note4_calendar.yaml`](../blueprints/automation/note4_calendar.yaml), Home
Assistant 2024.10 or newer.

| Input | |
|---|---|
| **Calendars** | One or more calendar entities, for example `calendar.family`. |

Sends two things:

- `set_events`: today's timed events (start, end, title) for the day timeline
  and the plan page, and the "next" line: the next event's time, title and how
  soon it starts. "How soon" is coarse on purpose ("in 2 h", then "in 30 min",
  then "soon"), so the page is not redrawn every few minutes.
- `set_allday`: today's all-day items, shown on the plan page. An item that
  appears in two calendars (with or without a prefix) is sent once.

Runs every 10 minutes, whenever a calendar changes state, and at Home Assistant
start.

## The house page

[`note4_home.yaml`](../blueprints/automation/note4_home.yaml), Home Assistant
2025.8 or newer.

| Input | |
|---|---|
| **Entities** | Up to eight, in the order they should appear (left to right, top to bottom). |
| **Labels** | Optional, in the same order. Left empty, a temperature or humidity sensor is named after its area ("Kitchen") and anything else after the entity. |

Each entity becomes a cell with a pictogram, a label and a value formatted for a
glance: numbers with one decimal and their unit, windows and doors as "open 12
min" or "closed", leaks and smoke as alarms, vacuum states in words. A cell is
drawn inverted when something needs attention: an opening that is open, a leak,
smoke or gas, a problem sensor, a vacuum in error.

Sends `set_home` (labels, values, alerts) and `set_home_icons` (one pictogram
per cell). The house page joins the UP/DOWN pages once it has data.

Runs when any of the entities changes, every 5 minutes, and at Home Assistant
start.

## Device actions

Home Assistant shows them as `esphome.<device name>_<action>`, for example
`esphome.note4_va_set_now`. You can call them from your own automations too.

| Action | Variables | What it does |
|---|---|---|
| `set_now` | `level` (0 brief, 1 to do, 2 alarm), `title`, `body`, `detail`, `icon` | The "Now" card. Icons: `window`, `wind`, `plant`, `vacuum`, `school`, `flood`, `smoke`, `brief`. Level 2 brings the page of the day up. |
| `set_forecast` | `day`, `date`, `hi`, `lo`, `summary`, `detail`, `temps` (19 floats), `rain` (19 floats, mm), `rain_start` (hour as a float, negative for none), `wind`, `humidity`, `sunrise`, `sunset` | Tomorrow's forecast. `temps` and `rain` are hourly for 6:00 to 24:00. |
| `set_events` | `starts`, `ends` (hours as floats, 9.5 = 9:30), `titles`, `next_time`, `next_title`, `next_in` | Today's timed events and the "next" line. |
| `set_allday` | `titles` | Today's all-day items. |
| `set_home` | `labels`, `values`, `alerts` (booleans) | The house page, up to eight cells. |
| `set_home_icons` | `icons` | One pictogram per `set_home` cell: `temp`, `humidity`, `window`, `window_open`, `door`, `door_open`, `vacuum`, `power`, `leak`, `smoke`, `light`, `lock`, `plant`, or empty. |
| `show_screen` | `name`: `idle`, `agenda`, `weather`, `home`, `night`, `timer` | Switches the screen. Ignored during a conversation; `timer` only while a timer runs. |

An example:

```yaml
action: esphome.note4_va_set_now
data:
  level: 1
  title: "Window open"
  body: "Bathroom · 12 min"
  detail: "open since 14:05"
  icon: window
```

Text you send is shown as sent, so write it in the device's screen language.
