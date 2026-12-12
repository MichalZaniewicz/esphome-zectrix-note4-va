# Changelog

## [Unreleased]

### Announcements on paper (2026-12-12)
Home Assistant can leave a message on the Note 4: it is said out loud and stays on the screen until someone presses OK.
- **`Screen::NOTICE`** (`components/note4_ui/notice.cpp`): one design for every skin, 1-bit, in four styles: a plain note, important (a heavy frame and a black bar), urgent (the whole screen in negative) and good news (confetti). The headline takes the largest of four sizes that fits (new fonts `notice_xl`, `notice_l`, `notice_m`). The clock ticks in its corner.
- **46 icons** from Material Design Icons, named as Home Assistant names them, rendered at the sizes the screen uses by `tools/notice_icons.py` into `notice_icons.h`.
- **Device actions** `show_notice` (`message`, `title`, `icon`, `style`, `sender`) and `clear_notice`. An announcement spoken with `assist_satellite.announce` alone goes up too, as a note with the bullhorn (`on_tts_start` tells it from a reply).
- **While it is up** it stands in for the page of the day and the night clock; pages, conversations and timers come and go over it, and an alarm on the "Now" card wins. Kept in RTC memory over the night's deep sleep.
- **OK** takes it down and fires `esphome.note4_notice_read` (`device`, `message`, `title`).
- **The green LED blinks** for 60 ms every 4 seconds while it waits for OK: 1.5% of the time, so the battery hardly notices. Not at night, not during a conversation; the **Notice blink** switch turns it off.
- **Blueprint** `blueprints/script/note4_announce.yaml`: a script that shows it and says it on the satellites you pick. It says the title and then the message, or only the message when that already contains the title ("Laundry" / "Laundry is done" is not read twice).

### Announcements in the README and the video (2026-12-12)
- **New loop** `docs/media/notice.webp` and still `docs/media/notice-styles.png` in "See it in motion", captured from the panel with sample data: the four styles, the LED blinking, OK taking it down.
- **The video** gained an announcements chapter, and its blueprints part now names six.

### Media for 1.0 (2026-12-12)
- **New loops in the README**, captured from the panel with sample data: the first-run setup on the device's own screen (`docs/media/setup.webp`) and pictures with the answer (`docs/media/visual.webp`).
- **How it works** (`docs/media/how-it-works.webp`) now shows five blueprints, including the picture tool, and the `show_visual` action.
- **The video** gained two chapters, pictures with the answer and installing from the browser, and its ending now names version 1.0 and battery life.

## [1.0.0] - 2026-12-12

First release. **Running on hardware since 2026-11-29**: boots, joins Wi-Fi and
Home Assistant, wake word, STT, TTS and AEC work, all eight skins render. See
"Bring-up" below for what that took.

### The install page (2026-12-12)
The second part of the new installer: a page on GitHub Pages (`site/`) that puts the ready-made firmware on a Note 4 from Chrome or Edge, with ESP Web Tools, and sends it Wi-Fi over the cable (Improv). Beside the steps, a picture of the device to try its setup on, with its own texts in all six languages and the real page of the day in every skin. Then the Home Assistant step, with every blueprint one click away.
- **`.github/workflows/pages.yml`** builds `firmware/note4.yaml` on every firmware change on `main` and publishes the page, the factory and OTA images and `manifest.json`. The configurator is published beside it, at `/wizard/`.
- **Updates from Home Assistant**: the ready-made firmware has a **Firmware** update entity (`update: http_request`) that reads the same manifest; the version is the date and commit of the last firmware change.

### One firmware for every Note 4, set up on its own screen (2026-12-12)
The first part of the new installer: a ready-made image (`firmware/note4.yaml`, built by CI as an artifact) that the install page will flash from the browser. Nothing in it is anybody's own, so the device asks the rest itself. Tested on the device in Polish and German.
- **First-run setup on the screen** (`components/note4_ui/onboard.cpp`, `Screen::SETUP`): the screen language (each in itself, and the whole screen turns into the highlighted one), the room, whether to listen for the wake word on battery (with the battery life each way), and the look (the real page of the day in every skin, with a sample day where Home Assistant has sent nothing yet). UP / DOWN choose, OK confirms. Moving the highlight is a partial refresh, no flash. The last screen says how Home Assistant finds the device, or how to get it on Wi-Fi, and its name for the blueprints. Until it is done no other screen can take over. Six languages.
- **New entities**: **Screen language** (select), **Room** (text), **Set up again** (button). The `language:` and `room:` substitutions are now only their first values, and both change live.
- **`first_run_setup`** substitution, `"false"` by default (a thin config already says everything); `"true"` in the ready-made firmware.
- **The ready-made firmware**: the name ends in the MAC address (`note4-3909e4`), Wi-Fi over the USB cable (Improv) or the hotspot, no Wi-Fi built in, all nine skins, "take control" in the ESPHome dashboard (`dashboard_import`).
- **`set_weather_now` action**, sent by the forecast blueprint, which now also runs when the weather changes: the weather on the page of the day for a device without its own `weather_entity`.

### Battery life measured (2026-12-12)
One full charge with **Battery saver** and **Sleep at night** on, 1 to 6 December 2026: 98 % to 6 % in 113 hours of ordinary use plus some development, so about 4.5 to 5 days, against about a day always listening. Days cost 0.5 to 1.1 % an hour, a deep-sleep night 0 to 2 %; the codec rail held on through deep sleep is not worth cutting. README and `docs/power.md` updated.

### Deep sleep at night (2026-12-02)
A **Sleep at night** switch (off by default): on battery, through the night hours, the chip goes into deep sleep instead of idling, and the e-paper keeps the night page without power. Tested on the device: asleep, woken by OK, and woken by the RTC alarm on the minute.
- **What wakes it**: the PCF8563 alarm at `night_end` (INT on GPIO5), OK or DOWN (two minutes awake, then asleep again), USB plugged in (stays up), and a backup timer 10 minutes after the alarm. No boot chime after a night wake.
- **Only when nothing goes on**: no conversation, timer or playback, the page of the day or the night clock on screen, no button for two minutes, three since boot; re-checked just before sleeping.
- **The board stays on**: GPIO17 (power latch) is an RTC pin, held through deep sleep; the amplifier and the e-paper power are held off.
- **The night page** shows "Asleep until 6:00" instead of a clock that would stop; six languages.
- **The alarm in the RTC's own time (UTC)**, set right before sleeping and cleared at boot, because ESPHome's `pcf8563` component writes back every register from its copy on each time sync.
- **Night page fixes**: the forecast and the evening brief now redraw it when they arrive after it (the "TOMORROW" label stood over nothing). A brief that does not start with "Tomorrow" is the morning's, about today, and is no longer shown there: the forecast is, under the label.
- **The brief's label on the page of the day** says "Tomorrow" for the evening brief (atlas, swiss, tiles, pixel, quiet): "TODAY" stood over "Tomorrow a chemistry quiz…". Shared as `uu::brief_label`.

### README and docs from the real device (2026-12-01)
- **README rewritten** for a device that runs: work in progress instead of concept, nine skins, four blueprints, the plan, house and night pages, the battery saver.
- **Every picture is a real frame** captured from the panel's buffer (English sample data), placed on the manufacturer's photo: hero, how it works, the conversation and "Now" card loops, all nine skins, six languages, eight screens, the trailer.
- **Documentation in `docs/`**: installation, blueprints, screens and buttons, battery and power, troubleshooting, architecture. `docs/HARDWARE.md` updated with what the device confirmed.
- **atlas**: the "TOMORROW · …" label on the page of the day shows the summary only when it fits whole ("RAIN FRO…" before).
- **Lighter pictures**: stills as WebP at the size they are shown (hero 1.5 MB to 50 KB), loops at 600 px and 8 fps, no trailer under the video: `docs/media` from 31 MB to 6 MB.
- **Wiki**: a copy of `docs/`, written by `tools/sync_wiki.py` (links and images rewritten, sidebar, footer). `docs/` stays the source.
- **dial**: tomorrow's date line falls back to the date alone rather than "tomorrow, 2 Decem…".

### Tomorrow's forecast with a wide temperature pair (2026-12-01)
"-7°" ran into the wind and humidity in atlas; a pair like "-12° -18°" broke four skins. Checked on the device with "0° -7°" and "-12° -18°".
- **atlas**: the right column keeps 12 px from the temperatures. What does not fit moves to the line under the summary, wind first, then humidity, then sunrise and sunset; a bare "95%" never stands alone.
- **swiss**: the summary column starts after a low that reaches into it.
- **poster**: the summary drops 6 px when the low hangs over it.
- **quiet**: with no room beside the pair for the summary ("Bez desz…"), the low heads the summary column instead.
- **dial**: the wind alone rather than "Wind 28 km/h NW · …".

### Light sleep while nothing listens (2026-12-01)
With the wake word off on battery (battery saver, or quiet at night), the chip now sleeps between the main loop's ticks and the Wi-Fi beacons, and stays connected. Measured with ESP-IDF's power-management profiling: asleep 74-83 % of the time, against never before.
- **Only off USB and with the wake word off** (`Note4UI::set_light_sleep`, decided in `listen_policy`). Plugging in USB turns it off again, so USB logging keeps working.
- **Every pin keeps its state in sleep.** ESP-IDF isolates them by default on the S3, which would release GPIO17 and switch the board off.
- **Buttons and charger lines are polled** instead of interrupt-driven: an edge is not a wake-up source, and a press while the chip slept could be lost.
- **Fewer messages to HA:** battery voltage every 5 min or on a jump instead of every 30 s; the battery percentage and the refresh-time diagnostics only when they change.

### Fewer full refreshes (2026-12-01)
Counted in Home Assistant: the page of the day flashed in full about 4 times an hour, close to 100 times a day at 6.6 s each.
- **The grey frame is renewed every hour** under the ticking clock instead of every 30 minutes, and on the night clock every 3 hours.
- **Data that can wait waits**: the weather, the day brief and "in 2 h" on the page of the day are drawn at once if the last full refresh is 15 minutes old, else with the next one at most 15 minutes later (`Note4UI::changed_lazy`). An alarm, a to-do, a timer, Wi-Fi or HA lost, and anything on the plan page still redraw at once; so does everything in the first 3 minutes after boot.
- **"How soon" in fewer steps**: hours, then "in 30 min", then "soon" (was every quarter of an hour).
- **Word spaces in letter-spaced caps** are as wide as in plain text (half an "n"): a 2 px space was hardly wider than the gap between letters, so "1 GRUDNIA" read "1GRUDNIA" and "ZA 1 H" read "ZA1H".

### Today's plan as a day view (2026-12-01)
- **Day view.** The timed events are drawn as blocks as tall as they last, on hour lines, with a line at "now". The hours shown run from an hour before the first event to an hour after the last, at least four, so two events fill the page instead of sitting in its top quarter.
- **Overlaps.** Overlapping events share the width, and a long title in a narrow block steps down a size.
- **Busy days.** When a block would be too short to read, the page falls back to the list.
- **The list's "now" line** now sits only between a finished event and the next. Above the first row it ran into the header's rule.

### The house page, redesigned (2026-12-01)
- **Layout:**
  - Cells on hairlines instead of eight identical grey boxes.
  - Each cell has a pictogram, a caps label and the value.
  - Numbers are set large, with the decimals and unit smaller ("21,5°"), in a new digits-only font (`page_value`).
- **Pictograms:** temperature, humidity, window and door (each shut or open), vacuum, power, leak, smoke, light, lock and plant.
  - The house blueprint sends the right one per entity in a new action, `set_home_icons`.
  - `set_home` is unchanged, so an older blueprint still works and its cells guess the pictogram from the value.
- **Status line:** the header says "All fine", or "Alert! Kitchen window" (+N more).
- **Alerts:** a cell that needs attention is inverted.

### Battery (2026-12-01)
Measured on battery: about 4.2 %/h, a day on a charge, flat with no spikes.
The always-on microphone and wake word inference are most of that.
- **"Quiet at night"** (switch, off by default): no wake word during the night
  page's hours.
- **"Battery saver"** (switch, off by default): no wake word while on battery
  (neither charging nor charged). The OK button still starts a conversation,
  and the page of the day says so ("Press OK and ask") where it showed the
  wake word.
- **The CPU scales its frequency:** 240 MHz while the wake word, audio or a
  refresh needs it, 80 MHz when idle (`note4_ui: cpu_min_mhz`).
- **The panel's charge pump is off between refreshes**
  (`power_off_between_refreshes`).

### Every skin polished to the atlas standard (2026-11-30)
- **All nine skins:**
  - The conversation steps sit in the top bar of listening, thinking and answer (`uu::steps_strip`).
  - Thinking and answer share one head, and the thinking page says the current step in words instead of a big step list.
  - The answer is sized to its length (`uu::pick_answer_type`). Each skin got at most two new answer fonts in its own family.
  - Small text is black on grey fills. Secondary grey is no lighter than 80. Grey that became white on 1-bit screens is black.
  - The timer screen shows "7:32", not "07:32".
- **A running timer on the page of the day** shows whole minutes and refreshes once a minute. It used to cost a partial every second, plus a 6.6 s grey renew every 30 of them.
- **Driver: distant live rects refresh as separate windows.** The panel refreshes one window per partial and drives everything in it 1-bit. The clock at the top and a timer at the bottom made that window cover most of a grey page, and its bands and fills came out as outlines and specks. When the rects' union is more than 1.5x their area, each rect gets its own refresh.
- **Driver: after a grey refresh, the remembered image uses the 1-bit threshold** (level 10, was 8). Glyph edge pixels at levels 8-9 were driven black by every partial: the specks on tiles' digits.
- **Shared pages:**
  - Darker secondary grey.
  - Past events readable (120, was 150).
  - Room names on the house page in black.
  - School calendar prefixes ("[kartkówka] ...") become a small label over the title.
- **The battery is read at boot**, so the first page no longer shows "–" for 30 s.
- **No-break and thin spaces are drawn as plain spaces.** School data uses them, and fonts without the glyph drew "Językangielski".
- **Line breaks keep a number with its unit** ("4 mm", "12 km/h") as well as one-letter words with the next word (`glue_to_next`).
- **A space is at least half an "n" wide.** Manrope and Barlow have 2 px spaces at 11-12 px, and "Język angielski" read as one word.
- **Now card (blueprint):** an event's title drops its device's name ("Szkoła Kacpra Nowa ocena" -> "Nowa ocena"). The label already says the kind, and the long form was cut on every skin.
- **Timer screens:**
  - Dial: the readout no longer touches the dial's numerals.
  - Poster: no grey corner, which became a stray outline arc on 1-bit.
- **Atlas:**
  - A long answer steps down to 15 px before it is cut.
  - A long next-event title steps down a size before it is cut.

### Fast refresh, experimental (2026-11-30)
- "Fast refresh" switch (config, off by default): full black-and-white
  screen changes use the fast external waveform from Zectrix Lab's driver
  (ported from macau-bus, MIT), 350-560 ms instead of ~1250 ms.
- The fast waveform's four tables are a transition map, like the OTP
  partial: code = (old << 1) | new. The upstream driver writes 00 for white
  and 10 for black, which never drives black back to white (on the panel a
  ticking digit piled up into a black block). So a fast refresh needs the
  old image and runs only from a 1-bit screen.
- Partials stay on the OTP waveform: fast partials repeated every second
  (the listening waveform) ate into the content next to their window.
- The fast session (internal power on, waveform resident) closes after 5 s
  idle.

### Fix: "without HA" while HA was connected (2026-11-30)
- The HA link on screen counted every API client: closing `esphome logs` or
  an OTA upload showed "without HA" until the next reboot. Now only a client
  subscribed to states (Home Assistant) counts, checked every 2 s.
- The answer goes back to the page of the day 20 s after the reply ends
  (was 60 s: long enough to look stuck).
- The thinking screen shows all three steps with any agent: "composing the
  answer" lights at the end of the intent too, not only when an LLM streams.
  (Holding the answer until that step had been seen was tried and dropped:
  the reply was heard first, and the page of the day flashed in between.)
- Atlas: the three steps live in the top bar of every conversation screen
  (listening, thinking, answer): a tick for done, a dot for under way, a
  ring for to come. With an agent that answers in one piece, "answer" gets
  its tick as the answer appears, so no step needs time of its own to be
  seen. Thinking and answer share one head (the question, a rule), so the
  answer is written into the same page; the thinking page says the current
  step in words instead of the old three-row list.
- Atlas: the answer is set as large as it fits: 46 px for a word or two
  ("Five."), 32 px for a sentence, 24 px for a few, 19 px for a paragraph.
  Chosen from the whole answer, so the size does not change while typing.
- One-letter words ("a", "w", "i", "z", and runs like "a w") no longer end a
  line, in every wrapped text: Polish typography.
- Atlas: secondary grey text is darker (80, was 110), and the now band's
  detail ("6 · English") is black: grey on the grey band all but vanished.

### Flagship skin "atlas" (2026-11-30)
- Designed on the panel: the page of the day and the forecast are 16-grey
  pages (the clock and a running timer tick on white), greys carry the
  hierarchy (the "now" band, the day track with elapsed time and events, the
  forecast area), conversation and timer screens are pure black and white.
- The "Now" card blueprint describes an event in words ("6 · German" from an
  event's value and subject) instead of its raw type.

### New pages (2026-11-30)
- **Today's plan** (AGENDA): all-day items as chips, timed events as rows
  (finished ones grey, the running one marked, a "now" line), in 16 greys.
- **The house** (HOME): up to eight cells from a new `set_home` action and the
  `note4_home` blueprint (room temperatures by area, windows as "open 12 min",
  vacuum states, alarms drawn inverted).
- **Night clock** (NIGHT): replaces the page of the day between `night_start`
  and `night_end` ("Night page" switch); a big quiet clock and what tomorrow
  starts with.
- UP/DOWN now step through page of the day, plan, forecast, house and timer.
- The calendar blueprint also sends all-day items (`set_allday`), each once.
- Every skin gets these pages in a shared design (`pages.cpp`, fonts
  `page_*`); a skin can draw its own (`Skin::own_page`).
- **Grey page of the day**: with "16 greys" on, the page of the day is drawn in
  16 greys and its clock ticks as partial refreshes on top (the vendor driver
  forbids it; clean on the panel).

### Bring-up on the real device (2026-11-29)
- **Audio bus at 48 kHz by default.** At 16 kHz the speaker was never heard
  through esp_audio_stack; at 48 kHz the assistant speaks (`audio_bus_rate`).
- **1-bit rendering rebuilt around the panel** (`zectrix_epd`), checked frame
  by frame on the device:
  - ink is thresholded at grey 10 instead of 8, so small and grey text keeps
    its strokes;
  - a 1 px halo around ink on a fill, relative to the fill, so text on a
    raster stays readable and light text on a dark fill is not hollowed out;
  - light fills become white with a 1 px outline and dark fills solid black;
    only mid greys keep the Bayer raster, which read as dirt otherwise;
  - thin strokes over a fill and sub-pixel hairlines (serif italics) are kept
    whole instead of breaking into dots.
- **Text is always ink** (`canvas`): glyphs and their anti-aliased edges never
  go through the raster, whatever colour a skin asks for.
- **Small fonts (16 px and below) are 1-bit** (`bpp: 1`), so FreeType hints
  them onto the pixel grid.
- **Layout**: letter-spaced labels are spaced on the glyphs' ink; sentences
  that do not fit end at a clause or a sentence instead of a word cut in half;
  summaries wrap instead of ending in an ellipsis; empty "today" cards and
  missing high/low sensors no longer leave blank or "-/-" spots.
- **Screenshot server** (`screenshot_port`, off by default): the frame the
  panel last got, as a PGM, plus `?raw` for the draw buffer. Every screen was
  reviewed through it.
- Polish "partly cloudy" is now "Przejaśnienia" (fits every skin).
- **Experimental**: `set_partial_after_gray()` / `set_gray_live()` keep
  partial refreshes going on top of a 16-grey page (off by default; the
  vendor driver forbids it, the panel accepted it in the first test).
- The "Now" card blueprint also writes an evening brief about tomorrow.

### Added
- **Screen languages** German (`de`), Dutch (`nl`), French (`fr`) and Spanish (`es`), besides English and Polish; also in the blueprints. Written without native speakers; review welcome.
- **Home Assistant blueprints** (`blueprints/automation/`): the "Now" card with its priority rules and an AI day brief, tomorrow's forecast and today's events.
- The device skips `set_now`, `set_forecast` and `set_events` calls that change nothing, so scheduled resends cost no e-paper refresh.
- **Core** (`base/core.yaml`), ported from the ESP32-S3-BOX-3 voice assistant:
  the same esp_audio_stack + esp_aec full-duplex audio, media player, three
  wake words plus the internal "Stop" word, the Assist pipeline with barge-in,
  TTS routing to an external speaker, voice timers with their alarm, the
  deaf-device watchdog and the live tuning entities (mic gain, wake word
  cutoff and gain, AEC mode, wake word engine, TTS output).
- **ES8311 digital-feedback echo reference**: one codec as microphone and
  speaker, the DAC copy on the right channel of a stereo bus.
- **E-paper UI wiring**: the `zectrix_epd` display and the `note4_ui` model,
  driven from the pipeline - listening with a live waveform, the heard
  question, the answer typed while it is spoken, back to the page of the day a
  minute later. Timers and a tomorrow-forecast screen.
  UP/DOWN step through the screens, OK talks or stops, a 2 s hold on OK
  silences the alarm.
- **Home Assistant actions**: `set_now`, `set_forecast`, `set_events`,
  `show_screen`.
- **Board support**: power latch and audio rail at boot, PCF8563 RTC kept in
  sync with Home Assistant, battery voltage and percentage (vendor curve),
  charging state, status LED, a Power off button.
- **Skin** select (eight skins) and a **16 greys** switch.
- **Screen language**: English by default, Polish with `language: pl`. Every
  phrase the skins and the core draw comes from one table per language
  (`components/note4_ui/strings.cpp`).
- CI: `.github/workflows/build.yml` validates and compiles `ci/local.yaml`.

### Not carried over from the Box-3
- LVGL, the touchscreen, characters, screens, night mode, the backlight and
  the hello screen: none of it applies to an e-paper panel. The language
  packages are replaced by the C++ string table above.
