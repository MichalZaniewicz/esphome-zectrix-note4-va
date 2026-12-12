# Screens and buttons

The Note 4 shows one screen at a time. Most of the day that is the **page of
the day**; a conversation takes over the screen while it runs; UP and DOWN step
through a few more pages. The skin sets the look; the content is the same in
every skin.

## The pages

### Page of the day

<img src="media/skin-atlas.webp" alt="The page of the day in the atlas skin" width="400">

The resting screen. Depending on the skin it shows:

- the clock, the weekday and the date;
- the weather now (condition and temperature from `weather_entity`, plus today's
  high and low if you set those sensors);
- the **"Now" card**: an alarm, something to do, or a one-sentence day brief
  (from the ["Now" card blueprint](blueprints.md#now-card));
- today's events as a timeline and the next event with how soon it starts
  (from the [calendar blueprint](blueprints.md#todays-events));
- a running timer, in whole minutes;
- the room name, the battery, and a mark when Wi-Fi or Home Assistant is
  missing;
- how to start a conversation: `Say "Alexa"` while the wake word listens, or
  "Press OK and ask" while it is off (see [Battery and power](power.md)).

The clock ticks with fast partial refreshes. An alarm on the "Now" card brings
this page up from any other page, except during a conversation.

### Today's plan

<img src="media/screen-agenda.png" alt="Today's plan" width="400">

All-day items on top, then the timed events as a day view: blocks as tall as
they last, on hour lines, with a line at "now". Overlapping events share the
width. On a day too busy for readable blocks, the page shows a list instead.

### Tomorrow's forecast

<img src="media/screen-forecast.png" alt="Tomorrow's forecast" width="400">

High and low, the hourly temperature from 6:00 to 24:00, rain per hour and when
it starts, wind, humidity, sunrise and sunset. Filled by the
[forecast blueprint](blueprints.md#tomorrows-forecast).

### The house

<img src="media/screen-home.png" alt="The house page" width="400">

Up to eight cells, each with a pictogram, a label and a value. A cell that needs
attention is inverted, and the header says "All fine" or names what needs
attention. This page only joins the UP/DOWN pages once the
[house blueprint](blueprints.md#the-house-page) has sent data.

### Timer

<img src="media/screen-timer.png" alt="The timer screen" width="400">

Reachable with UP/DOWN while a voice timer runs, and shown by itself when a
timer finishes. Ask the assistant for a timer ("set a timer for ten minutes"); the page
of the day also shows it in whole minutes. When it finishes, the alarm rings on
the Note 4's own speaker, whatever **TTS output** says, and repeats until you
silence it: press OK, hold OK for 2 s, say "Stop", or turn off the **Timer
ringing** switch in Home Assistant. It stops by itself after 15 minutes.

### Night clock

<img src="media/screen-night.png" alt="The night clock" width="400">

Between `night_start` and `night_end` (23:00 to 6:00 by default) a big quiet
clock replaces the page of the day, with a line about tomorrow: the evening day
brief, or else tomorrow's high, low and rain. Turn it off with the **Night
page** switch. It only ever replaces the page of the day; a conversation, the
forecast or a timer is never taken over.

With **Sleep at night** on, the device on battery goes to deep sleep through
these hours. The page then shows "Asleep until 6:00" instead of the clock, which
would stop the minute it fell asleep. See [Battery and power](power.md#deep-sleep-at-night).

Today's plan, the house and the night clock are shared pages: every skin shows
them in the same neutral design.

## Conversation screens

A conversation starts with the wake word or a short press on OK. The green LED
next to the buttons is on while the device listens, since the e-paper needs a
moment to say the same.

| Screen | | What it shows |
|---|---|---|
| Listening | <img src="media/screen-listen.png" alt="Listening screen" width="200"> | A live waveform of your voice and a seconds counter. |
| Thinking | <img src="media/screen-think.png" alt="Thinking screen" width="200"> | What it heard, and the step it is on: speech recognised, asking Home Assistant, writing the answer. |
| Answer | <img src="media/screen-answer.png" alt="Answer screen" width="200"> | The question on top and the answer, typed word by word while it is spoken, then settled with one full refresh. |

The top bar of these screens shows the three steps: a tick for a step done, a
dot for the one under way, a ring for one to come. The answer is set as large as
it fits.

After the reply, the question and answer stay up for 20 seconds
(`ui_return_idle`), then the page of the day comes back. A conversation that
ends without an answer (nothing heard, or cancelled) goes straight back. An
error is written where the answer would be.

To cut a reply short, press OK or say "Stop". The wake word also works while the
device is talking (barge-in).

## Announcements

An announcement from Home Assistant ([the announcement blueprint](blueprints.md#announcement-on-paper),
or anything HA speaks to the device with `assist_satellite.announce`) stays on
the screen until someone presses OK. It takes the place of the page of the day,
with the clock still ticking in its corner. Four styles: a plain **note**,
**important** (a heavy frame and a black bar), **urgent** (the whole screen in
negative) and **good news** (confetti). It is the same design in every skin, a
1-bit screen, so it comes up quickly while it is being said.

While it waits for OK, the green LED by the buttons gives a short blink every
4 seconds, so you can see from across the room that there is something to read.
It is a 60 ms flash (1.5% of the time), which costs the battery next to nothing.
It stays dark between `night_start` and `night_end` and during a conversation,
when the LED means "listening". The **Notice blink** switch turns it off.

## Buttons

| Button | Short press | Hold |
|---|---|---|
| **OK** | Silences a ringing alarm; on an announcement, marks it read; otherwise stops a conversation or reply in progress; otherwise starts a conversation. | 2 s: silences the alarm. |
| **UP** | Previous page. | |
| **DOWN** | Next page. | 3 s: power off (on battery). |

- **UP/DOWN** step through: page of the day, today's plan, tomorrow's forecast,
  the house (once it has data), the timer (while one runs), and around again.
  From a conversation screen, the first press goes to the page of the day.
- They are ignored while a conversation runs, while a reply plays and while the
  alarm rings, so a stray press cannot hide what is going on.
- The forecast, plan and house pages go back to the page of the day by
  themselves after 5 minutes (`weather_return_idle`).
- **DOWN is the power key.** Holding it switches the board on. Presses in the
  first 4 seconds after boot are ignored (the press that switched it on is still
  down). Holding it for 3 seconds switches the board off when it runs on
  battery; on USB power the board keeps running, so the hold seems to do
  nothing. The **Power off** button in Home Assistant does the same.
- OK only starts a conversation while Home Assistant is connected and the
  **Mute** switch is off.

## Skins

Nine skins, one firmware. Set the boot default with `skin:` in the thin config
and switch live with the **Skin** select in Home Assistant. Only skins whose
package is listed in your thin config are compiled in; choosing another one
keeps the current skin and the select jumps back.

| Skin | | Character |
|---|---|---|
| `atlas` | <img src="media/skin-atlas.webp" alt="atlas skin" width="200"> | The flagship, designed on the panel itself. 16-grey page of the day and forecast, greys carrying the hierarchy (the "now" band, the day track), the clock ticking on white; conversation and timer in pure black and white. Inter Tight and Inter. |
| `paper` | <img src="media/skin-paper.webp" alt="paper skin" width="200"> | Warm and editorial, like an e-book reader: Literata serif, Atkinson Hyperlegible labels, thin rounded frames, one negative card. |
| `swiss` | <img src="media/skin-swiss.webp" alt="swiss skin" width="200"> | Strict grid, huge Inter Tight numerals, thick rules, no icons, one black block per screen. |
| `instrument` | <img src="media/skin-instrument.webp" alt="instrument skin" width="200"> | A measuring device: IBM Plex Mono, numbered fields, scales, a dot grid, a label for every number. |
| `tiles` | <img src="media/skin-tiles.webp" alt="tiles skin" width="200"> | Rounded tiles in several greys, big friendly Manrope numbers, pill buttons. Uses the greys the most. |
| `poster` | <img src="media/skin-poster.webp" alt="poster skin" width="200"> | Poster geometry: the clock in a big black circle, quarter circles, black bars. Archivo Black and Archivo. |
| `dial` | <img src="media/skin-dial.webp" alt="dial skin" width="200"> | Like a good watch: an analogue dial with hands, a date window, sub-dials for weather and timer, tomorrow as a 24-hour dial. Barlow. |
| `pixel` | <img src="media/skin-pixel.webp" alt="pixel skin" width="200"> | A retro handheld console: pixel fonts (Press Start 2P, VT323), double-framed windows, pixel icons, time bars like a health bar. |
| `quiet` | <img src="media/skin-quiet.webp" alt="quiet skin" width="200"> | Almost empty: one big thing, the rest whispered in grey, no frames, no icons. Instrument Serif and Instrument Sans. |

## Languages

Everything drawn on the screen comes in six languages. Set it with `language:`
in the thin config and reflash; there is no entity for it.

| Code | Language | |
|---|---|---|
| `en` | English | default |
| `pl` | Polish | native |
| `de` | German | written without a native speaker, review welcome |
| `nl` | Dutch | written without a native speaker, review welcome |
| `fr` | French | written without a native speaker, review welcome |
| `es` | Spanish | written without a native speaker, review welcome |

The language covers only the on-screen text: labels, weekday and month names,
weather words, hints. Entity names in Home Assistant stay English, and what the
assistant hears and says is the language of the Assist pipeline. Text that Home
Assistant sends (event titles, the "Now" card, the forecast summary) is shown as
sent, so set the blueprints' **Language** input to the same code. Corrections go
to [`components/note4_ui/strings.cpp`](../components/note4_ui/strings.cpp).

## Settings in Home Assistant

The device page in Home Assistant shows these (names as they appear there). Home
Assistant adds its own voice assistant settings as well, such as the Assist
pipeline and the wake word.

### Look and screen

| Entity | Type | Default | What it does |
|---|---|---|---|
| **Skin** | select | `skin:` | The look, live. |
| **Screen language** | select | `language:` | Everything drawn on the screen: `en`, `pl`, `de`, `nl`, `fr` or `es`, live. |
| **Room** | text | `room:` | The room on the page of the day. |
| **Set up again** | button | | Asks on the screen again for the language, the room, listening on battery and the look (the first-run setup), and sets the four entities above and **Battery saver**. |
| **16 greys** | switch | on | On: the forecast, plan, house and page of the day get 16-grey full refreshes (about 6.6 s), with the clock ticking on top. Off: everything is black and white, with a dot raster for greys. |
| **Night page** | switch | on | The night clock between the night hours. |
| **Notice blink** | switch | on | A short green blink every 4 s while an announcement waits for OK. |
| **Fast refresh** | switch | off | Experimental. Full black-and-white screen changes (listening, thinking, answer) use a faster waveform, at some cost in contrast and ghosting. |

### Listening and sound

| Entity | Type | Default | What it does |
|---|---|---|---|
| **Battery saver** | switch | off | No wake word while on battery. See [Battery and power](power.md). |
| **Quiet at night** | switch | off | No wake word during the night hours. |
| **Sleep at night** | switch | off | Deep sleep on battery during the night hours, until `night_end`. See [Battery and power](power.md#deep-sleep-at-night). |
| **Mute** | switch | off | Mutes the microphone, so nothing is heard and OK does not start a conversation. |
| **Wake sound** | switch | on | A short beep when the wake word is heard. |
| **Boot sound** | switch | on | A chime when the device is first ready after a boot (not between 22:00 and 7:00). |
| **Stop word** | switch | on | "Stop" on its own silences an alarm or cuts a reply short. Only with the wake word running on the device. |
| **Speaker enable** | switch | on | The speaker amplifier. Hidden (disabled) in Home Assistant by default. |
| **TTS output** | select | `This device` | Where spoken replies come out: `This device`, `External player` or `Both`. The timer alarm always rings on the device. |
| **Wake word engine location** | select | `On device` | `On device` runs the wake word on the Note 4; `In Home Assistant` streams audio to Home Assistant instead. |
| **Wake word cutoff** | number | 0.7 | Detection threshold for all three wake words. Lower is more sensitive. |
| **Wake word gain** | number | 4 | Gain applied to the wake word's input only. |
| **Mic gain** | number | 0 dB | Microphone gain after echo cancellation; also what speech-to-text hears. |
| **AEC mode** | select | `sr_low_cost` | Echo canceller mode. A diagnostic knob, not kept across reboots. |
| **Timer ringing** | switch | off | On while the alarm rings; turn it off to silence it from an automation. |
| Media player | media player | | Volume and mute of the Note 4's speaker. |

### Device

| Entity | Type | What it does |
|---|---|---|
| **Restart** | button | Reboots the device. |
| **Power off** | button | Releases the power latch: switches off on battery, does nothing visible on USB. |
| **Battery**, **Battery voltage** | sensors | See [Battery and power](power.md#what-home-assistant-sees). |
| **Charging**, **Charged** | binary sensors | The charger's two status lines. |
| **Diag: full refresh (1-bit)**, **Diag: full refresh (16 grey)**, **Diag: partial refresh** | sensors | How long the last refresh of each kind took, in ms. |
| **Wi-Fi signal**, **Diag: free heap**, **Diag: largest free block**, **Diag: loop time max**, **Diag: free PSRAM** | sensors | Disabled by default; enable them while measuring something. |
