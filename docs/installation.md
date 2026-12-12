# Installation

This page takes you from a Note 4 in its box to a voice assistant in Home
Assistant. Expect the first build to take a while: ESPHome downloads the
toolchain, the fonts of every skin you keep, and the audio components.

## The quick way: install from the browser

The [install page](https://michalzaniewicz.github.io/esphome-zectrix-note4-va/)
flashes a ready-made firmware (`firmware/note4.yaml`, built by the *Install
page* workflow on every change to the firmware) with
[ESP Web Tools](https://esphome.github.io/esp-web-tools/). You need Chrome or
Edge on a computer and a USB-C data cable; nothing to install or build.

1. **Connect and install.** Pick the Note 4's serial port. Coming from the
   factory firmware, choose to erase the device (back it up first, see below).
2. **Wi-Fi.** When the image is written, the same window asks for your network
   and sends it to the device over the cable (Improv). Without the cable, the
   device opens its own access point after a minute, named like
   `note4-3909e4`, with a captive portal.
3. **On the device.** It asks for its screen language, room, whether to listen
   for the wake word on battery, and its skin. ▲ ▼ choose, OK confirms. The
   last screen gives its name in Home Assistant (`Note 4 3909e4`) and in the
   blueprints (`note4_3909e4`).
4. **Home Assistant** discovers it: add it, then follow
   [Adding it to Home Assistant](#adding-it-to-home-assistant). Import the
   forecast blueprint in any case: with no `weather_entity` of its own, the
   ready-made firmware gets the weather from it.

New builds appear in Home Assistant as the device's **Firmware** update entity
and install over Wi-Fi. **Take control** in the ESPHome Device Builder turns
the device into a thin config of your own (the rest of this page), from then on
built by you.

## What you need (your own config)

| | |
|---|---|
| Device | A Zectrix Note 4 (ESP32-S3 with 16 MB flash and 8 MB octal PSRAM). See [HARDWARE.md](HARDWARE.md). |
| Cable | A USB-C cable that carries data, not only power. |
| ESPHome | 2026.7.0 or newer (the core's `min_version`), as the ESPHome Device Builder add-on in Home Assistant or the `esphome` command line. |
| Home Assistant | With the ESPHome integration and an Assist pipeline (speech-to-text, a conversation agent, text-to-speech). |
| Wi-Fi | A 2.4 GHz network. The ESP32-S3 has no 5 GHz radio. |
| Optional | `esptool`, to back up the factory firmware first (recommended). |

## Back up the factory firmware first

Recommended before anything else. The Note 4 ships with the vendor's own
firmware, and flashing ESPHome overwrites it. A full image of the 16 MB flash
lets you go back.

Connect the Note 4 by USB-C and read the whole flash:

```sh
esptool --chip esp32s3 --port <PORT> read_flash 0 0x1000000 note4-factory.bin
```

`<PORT>` is the board's serial port, for example `COM5` on Windows or
`/dev/ttyACM0` on Linux. Older esptool installs call the command `esptool.py`.
The read takes a few minutes. Keep the file somewhere safe; to restore it later:

```sh
esptool --chip esp32s3 --port <PORT> write_flash 0 note4-factory.bin
```

[HARDWARE.md](HARDWARE.md#what-the-community-firmware-already-found) has notes on
the factory flash layout.

## The config files

You keep two files. Everything else (the core, the skins and the two custom
components) is pulled from GitHub when you build.

1. Copy [`secrets.example.yaml`](../secrets.example.yaml) to `secrets.yaml` and
   fill in your Wi-Fi:

   ```yaml
   wifi_ssid: "YOUR_WIFI_SSID"
   wifi_password: "YOUR_WIFI_PASSWORD"
   ```

2. Copy [`note4-va.yaml`](../note4-va.yaml) next to it. This is the "thin
   config": a `substitutions:` block you edit, plus the lines that pull in
   [`base/core.yaml`](../base/core.yaml) and the skins.

3. Edit the `substitutions:` at the top (see below).

4. Under `packages: core: files:`, delete the lines of skins you will never use.
   Every skin listed is compiled in and costs flash and build time. Keep at
   least the one named in `skin:`.

The native API is unencrypted by default (a LAN-only device). To encrypt it,
uncomment the `api: encryption: key:` block at the end of `note4-va.yaml` and
put a base64 key in `secrets.yaml` as `api_encryption_key`.

## Substitutions

### In the thin config

These are already in `note4-va.yaml`:

| Substitution | Default | What it does |
|---|---|---|
| `name` | `note4-va` | The ESPHome device name. Changing it later re-creates every entity in Home Assistant. The blueprints need it with dashes turned into underscores (`note4_va`). |
| `friendly_name` | `Note 4 Voice` | The name Home Assistant shows; entity ids are built from it (`switch.note_4_voice_battery_saver`). |
| `skin` | `swiss` | The look the device boots with: `atlas`, `paper`, `swiss`, `instrument`, `tiles`, `poster`, `dial`, `pixel` or `quiet`. You can switch it live later with the **Skin** select. See [Screens](screens.md#skins). |
| `room` | `Kitchen` | Shown on the page of the day. |
| `language` | `en` | Language of everything drawn on the screen: `en`, `pl`, `de`, `nl`, `fr` or `es`. What the assistant hears and says is set by the Assist pipeline in Home Assistant. |
| `weather_entity` | `weather.forecast_home` | Weather now on the page of the day: its state is the condition, its `temperature` attribute the temperature. |
| `weather_high_entity`, `weather_low_entity` | `sensor.none` | Optional sensors for today's high and low. Left on `sensor.none`, they stay blank. |
| `timezone` | `CET-1CEST,M3.5.0,M10.5.0/3` | POSIX timezone for the battery-backed clock, so the time is right after a reboot before Home Assistant connects. Once it does, Home Assistant's timezone is used. UK: `GMT0BST,M3.5.0/1,M10.5.0`. |
| `volume_min`, `volume_max` | `0.5`, `1.0` | Clamps of the media player volume (0 to 1). Lower `volume_max` if the speaker distorts at the top. |
| `external_media_player_id` | `media_player.none` | Another speaker in the room that spoken replies can go to (the **TTS output** select). Leave it if the Note 4 is the only speaker. Do not point it at the Note 4's own media player. |
| `tts_output_default` | `This device` | Boot default of the **TTS output** select: `This device`, `External player` or `Both`. |

### In the core, worth knowing

Any substitution in [`base/core.yaml`](../base/core.yaml) can be overridden by
adding it to the `substitutions:` of your thin config. The ones you are most
likely to want:

| Substitution | Default | What it does |
|---|---|---|
| `night_start`, `night_end` | `'23'`, `'6'` | The night hours, in whole hours of local time. The night clock replaces the page of the day between them (the **Night page** switch), and **Quiet at night** turns the wake word off between them. |
| `ui_return_idle` | `20s` | How long a question and its answer stay up after the reply before the page of the day comes back. |
| `weather_return_idle` | `5min` | How long the forecast, plan and house pages stay up before the page of the day comes back. |
| `hidden_ssid` | `'false'` | Set to `'true'` if your Wi-Fi network is hidden (turns on `fast_connect`). |
| `alexa_probability_cutoff`, `okay_nabu_probability_cutoff`, `hey_jarvis_probability_cutoff` | `'0.7'` | Wake word thresholds. Easier to tune live with the **Wake word cutoff** number. |
| `mww_gain_factor` | `'4'` | Input gain for the wake word only (also live: **Wake word gain**). |
| `mic_gain_default` | `'0'` | Microphone gain in dB after echo cancellation (also live: **Mic gain**). |
| `audio_bus_rate` | `'48000'` | The I2S bus rate. 48 kHz is the rate confirmed working on the device; leave it. |
| `answer_words_per_second` | `'2.6'` | How fast the answer is typed on screen while it is spoken. |

The three wake words (`alexa`, `okay_nabu`, `hey_jarvis`) are all compiled in;
you pick one in Home Assistant, not here.

## First flash over USB

The first install has to go over the board's USB-C port. After that, updates go
over Wi-Fi.

**ESPHome Device Builder (dashboard).** Add a new device, replace its YAML with
your `note4-va.yaml`, put your Wi-Fi in the dashboard's secrets, then
**Install** and pick a USB option ("Plug into this computer" works from a
browser with Web Serial, or "Manual download" for a file you flash yourself).

**Command line.** With `note4-va.yaml` and `secrets.yaml` in one folder:

```sh
esphome run note4-va.yaml
```

When asked, pick the USB serial port. The first build compiles everything; later
builds are much faster.

## Later updates over the air

Once the device is on your network, `esphome run note4-va.yaml` (or **Install >
Wirelessly** in the dashboard) builds and uploads over Wi-Fi.

The thin config pulls the core from the `main` branch on GitHub. If a rebuild
does not seem to pick up a change in the core, run `esphome clean note4-va.yaml`
first: otherwise ESPHome may reuse its cached copy of the package.

## Adding it to Home Assistant

1. Home Assistant discovers the new ESPHome device on the network. Open
   **Settings > Devices & services**, find it under **Discovered** and add it.
   If you turned on API encryption, it asks for the key.
2. Open the device page and set up the voice assistant: pick the **Assist
   pipeline** and the **wake word** (`Alexa`, `Okay Nabu` or `Hey Jarvis`).
3. If you set `external_media_player_id`, open the ESPHome integration's
   options for this device and allow it to perform Home Assistant actions. The
   device starts and stops the external speaker through them. Nothing else
   needs this.
4. Import the [blueprints](blueprints.md) and create an automation from each one
   you want. Without them the page of the day shows the clock and the weather,
   but no events, forecast or "Now" card.

## First boot

What to expect the first time it starts:

- The panel draws the page of the day in the skin you set. On battery, the
  board stays on by itself; DOWN is the power key (see [Screens](screens.md#buttons)).
- Until Wi-Fi and Home Assistant are up, the status area says so (for example
  "NO WI-FI" or "NO HA", depending on the skin).
- When Home Assistant connects for the first time after a boot, the wake word
  starts and, if the **Boot sound** switch is on, a short chime plays (not
  between 22:00 and 7:00).
- The weather now comes straight from `weather_entity`. Events, tomorrow's
  forecast, the "Now" card and the house page appear once the blueprints have
  run; in the first three minutes after a boot the page redraws as soon as
  their data arrives.
- Say the wake word, or press OK, and ask something.

If Wi-Fi does not connect, the device opens its own access point named after the
device after about a minute, with a captive portal where you can enter Wi-Fi
details. See [Troubleshooting](troubleshooting.md).
