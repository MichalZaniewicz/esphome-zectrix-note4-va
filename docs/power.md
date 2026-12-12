# Battery and power

The Note 4 runs from a Li-ion cell and charges over USB-C. Out of the box the
device always listens for its wake word, like any voice assistant, and that is
what empties the battery. Two switches let it stop listening when that matters
less, and the firmware saves what it can around them.

## Measured battery life

| Setup | Drain | Notes |
|---|---|---|
| Always listening (the default) | about 4 % per hour | About a day on a charge. Flat, no spikes. The always-on microphone and wake word inference are most of it. |
| **Battery saver** and **Sleep at night** on | about 0.8 % per hour on average | **About 4.5 to 5 days on a charge.** One full charge, measured from 1 to 6 December 2026: 98 % to 6 % in 113 hours. A day costs 0.5 to 1.1 % an hour (light sleep, wake word off, OK still talks); a night in deep sleep, 23:00 to 6:00, costs 0 to 2 % in all. |

The full charge was ordinary use plus some development: conversations, timers,
firmware updates over Wi-Fi and screenshot sessions. A device left alone does
a little better. The percentage is computed from the voltage (see
[HARDWARE.md](HARDWARE.md#battery)) and jitters by about 1 %, so short
stretches say little; the whole charge is the figure to go by.

## The two listening switches

Both are off by default, so the device always listens until you decide
otherwise. You find them under the device's configuration in Home Assistant.

| Switch | Wake word is off |
|---|---|
| **Battery saver** | While the device runs on battery, that is, while it is neither charging nor charged. Plug in USB and it listens again. |
| **Quiet at night** | During the night hours, `night_start` to `night_end` (23:00 to 6:00 by default). This follows the hours even when the **Night page** switch is off. |

While the wake word is off:

- **A conversation starts with the OK button.** A short press works as usual.
  The page of the day says so: "Press OK and ask" where it otherwise shows the
  wake word.
- A conversation that is already running when the switch takes effect ends
  normally; the wake word stays off afterwards.
- Everything else keeps working: the clock, Home Assistant's data, timers and
  the alarm.

The firmware re-checks the policy every 30 seconds (for the night hours), and at
once when a switch or the charger state changes.

## Light sleep

When nothing listens and the device runs on battery, the ESP32-S3 goes into
automatic light sleep: it sleeps between the ticks of the main loop and between
Wi-Fi beacons, and stays connected. Home Assistant keeps seeing it online and
the blueprints' data still arrives.

| Condition | Light sleep |
|---|---|
| On battery and the wake word off (Battery saver, or Quiet at night during the night) | on |
| USB plugged in | off (so logging over USB keeps working) |
| The wake word listening | off (the microphone would stop with it) |

Details, from `Note4UI::set_light_sleep` and `listen_policy` in
[`base/core.yaml`](../base/core.yaml):

- A conversation started with OK runs awake: the audio and the display's SPI
  bus hold power-management locks of their own.
- Every pin keeps its state while the chip sleeps. ESP-IDF would otherwise
  isolate them, which would release the power latch (GPIO17) and switch the
  board off.
- The buttons and the charger lines are polled rather than interrupt-driven, so
  a press while the chip sleeps is not lost. The main loop wakes the chip every
  16 ms anyway.
- The **Mute** switch on its own does not allow light sleep.

## Deep sleep at night

With the **Sleep at night** switch on (off by default), the device sleeps
through the night hours (`night_start` to `night_end`, 23:00 to 6:00 by
default) instead of idling. The chip is off but for its clock domain, and the
e-paper keeps the night page without power. The page says "Asleep until 6:00"
in place of the clock, with tomorrow's brief or forecast under it. A night
asleep costs 0 to 2 % of the battery, measured over four nights.

What wakes it:

| What | Then |
|---|---|
| The RTC alarm at `night_end` | A normal morning boot, without the chime. |
| OK or DOWN | Awake for two minutes (any button keeps it up), then asleep again until morning. |
| USB plugged in | Awake, and it stays awake while on USB. |
| A backup timer, 10 minutes after the alarm | Only should the alarm fail. |

It goes to sleep only when nothing is going on: on battery, no conversation,
timer or playback, the page of the day or the night clock on screen, no button
for two minutes and three since a boot. The firmware checks every 30 seconds.

While it sleeps, nothing is heard (no wake word, no OK conversation until it
wakes), Home Assistant shows the device unavailable, and the blueprints' data
waits for the morning; the device asks for it again when it is back. The
evening brief (19:00 in the "Now" card blueprint) comes before the night, so it
is on the sleeping page.

The night is taken from ESPHome's local time; on the two nights a year the
clocks change, the device wakes an hour early or late.

## CPU frequency

The CPU scales its clock: 240 MHz while the wake word, audio or a refresh needs
it, 80 MHz when idle. This is the `cpu_min_mhz: 80` line of the `note4_ui:`
block in the core. It accepts 40, 80 or 160; without it the CPU stays at full
speed and light sleep is not available.

The e-paper's charge pump is also switched off between refreshes
(`power_off_between_refreshes: true` on the display).

## How often the e-paper does a full refresh

A full refresh is the visible flash of an e-paper. A 16-grey one takes about
6.6 seconds, a black-and-white one about 1.3 seconds; the ticking clock uses
partial refreshes (about 0.8 seconds, no flash). The page of the day used to
flash in full about four times an hour; now:

| What | When it gets a full refresh |
|---|---|
| The grey page of the day (with **16 greys** on) | The grey frame is renewed once an hour under the ticking clock. |
| The night clock | Every 3 hours. |
| The page of the day with **16 greys** off | The display driver forces a black-and-white full refresh after 30 partial ones, so about every half hour. |
| The weather, the day brief, a moved event, "in 2 h" | They can wait: drawn at once if the last full refresh is at least 15 minutes old, otherwise together with the next one, at most 15 minutes later. |
| An alarm or a to-do on the "Now" card, a timer starting or ending, Wi-Fi or Home Assistant lost or back, midnight | At once. |
| Anything that changes on the plan, forecast or house page while you look at it | At once. |
| The first 3 minutes after a boot | Everything at once, so an empty page fills up quickly. |

Unchanged data from the blueprints causes no refresh at all: the device ignores
a resend that changes nothing. The battery level never causes a refresh of its
own; the mark updates with the next one.

## What Home Assistant sees

| Entity | Sent |
|---|---|
| **Battery voltage** | Read every 30 s and smoothed; sent every 5 minutes, or at once on a jump of 0.05 V (USB plugged in or out). Every message wakes the radio. |
| **Battery** (%) | Computed from the voltage with the vendor's curve (see [HARDWARE.md](HARDWARE.md#battery)); sent only when it changes. |
| **Charging**, **Charged** | The charger's two status lines, when they change. |

To switch the device off on battery, hold DOWN for 3 seconds or press the
**Power off** button in Home Assistant. On USB it keeps running.
