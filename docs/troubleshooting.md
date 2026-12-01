# Troubleshooting

Start with the log: most problems say what they are there. See
[Reading the logs](#reading-the-logs) at the end of this page.

## No Wi-Fi

The status area of the page of the day shows a mark such as "NO WI-FI" (the
wording depends on the skin and the language).

- **Use a 2.4 GHz network.** The ESP32-S3 has no 5 GHz radio, so a 5 GHz-only
  network is invisible to it.
- **Check `secrets.yaml`.** `wifi_ssid` and `wifi_password` are case-sensitive.
- **Hidden network?** Add `hidden_ssid: 'true'` to the `substitutions:` of your
  thin config and reflash over USB.
- **Fallback hotspot.** When the device cannot connect for about a minute, it
  opens an access point named after the device, with a captive portal. Join it
  from a phone to enter Wi-Fi details.

## "No HA" on the screen

Wi-Fi is up, but Home Assistant is not connected to the device.

- Add the device in Home Assistant (**Settings > Devices & services**, it
  appears under **Discovered**), or check that the ESPHome integration entry is
  not disabled or failing.
- If you turned on API encryption, the key in Home Assistant must match
  `api_encryption_key`.
- Only Home Assistant itself counts. An `esphome logs` session or an OTA upload
  is an API client too, but it does not clear the mark, and closing it does not
  set it. The device checks every 2 seconds.

Without Home Assistant the wake word is stopped and OK does not start a
conversation; the clock keeps running from the board's real-time clock.

## The wake word does not react

Work down the list:

1. **Is the wake word meant to be off?** With **Battery saver** on, the device
   does not listen on battery; with **Quiet at night** on, not during the night
   hours (23:00 to 6:00 by default). The page of the day then says "Press OK and
   ask". Press OK, or plug in USB, or turn the switch off. See
   [Battery and power](power.md).
2. **Mute** switch on? It mutes the microphone.
3. **Home Assistant connected?** See above.
4. **Which wake word?** Only the one picked in Home Assistant's voice assistant
   settings for the device is active: `Alexa`, `Okay Nabu` or `Hey Jarvis`.
5. **Wake word engine location** should be `On device` unless you mean to run
   the wake word in Home Assistant.
6. **Sensitivity.** Lower **Wake word cutoff** (more sensitive) or raise **Wake
   word gain**. The thresholds were tuned on other hardware; watch the log for
   detections while you test.

If the wake word stops by itself while the assistant is idle, a watchdog starts
it again after 40 seconds and logs "Wake word has been off for 40s".

## No sound

- **Volume and mute** of the device's media player in Home Assistant. Both
  survive reboots. When an alarm rings into a muted or very quiet player, the
  log says so.
- **Speaker enable** switch. It is the speaker amplifier and is hidden in Home
  Assistant by default (enable the entity to see it). A reply sent to an
  external player switches it off for that reply; the firmware turns it back on
  after the reply, before an alarm, and every 30 seconds while no reply plays,
  so it cannot stay off for long.
- **TTS output** select. `External player` sends spoken replies only to the
  speaker in `external_media_player_id`; the Note 4 stays silent. The timer
  alarm always rings on the device.
- **External player stays silent.** The ESPHome integration's options for this
  device must allow it to perform Home Assistant actions.
- Leave `audio_bus_rate` at `'48000'`. At 16 kHz the speaker was never heard
  on the device.

## Audio stops working until a reboot

The audio stack can get stuck in an I2S error state from which it does not
recover by itself, while Wi-Fi and the API stay up: the device shows the screen
and answers Home Assistant, but hears or plays nothing. Press the **Restart**
button entity in Home Assistant.

## Ghosting on the screen

Partial refreshes (the ticking clock, the typing, the waveform) leave a faint
trace of earlier content over time. A full refresh clears it, and the firmware
does one regularly: the grey page of the day is renewed every hour, the night
clock every 3 hours, and with **16 greys** off the driver forces one after 30
partial refreshes.

To clear it now, step to another page with UP or DOWN and back, or toggle the
**16 greys** switch (each change redraws the current screen with a full
refresh). If you turned **Fast refresh** on, try it off: that waveform trades
contrast and ghosting for speed.

## Blueprint data does not appear

- **Check the automation's trace** in Home Assistant (**Settings > Automations**,
  open the automation, **Traces**). A failed device action shows there.
- **Device name.** The blueprints call `esphome.<device name>_set_...`. With
  `name: note4-va` the device name is `note4_va`. If you changed `name`, change
  it in every automation. **Developer tools > Actions** lists the actions that
  exist, for example `esphome.note4_va_set_forecast`.
- **Entity ids.** Pick the entities again if you renamed any. The forecast
  blueprint needs a weather entity with both hourly and daily forecasts.
- **Home Assistant version.** The forecast and calendar blueprints need 2024.10
  or newer, the "Now" card and house blueprints 2025.8 or newer.
- **Not on screen yet?** Some changes on the page of the day wait for the next
  full refresh, up to 15 minutes (see [Battery and power](power.md#how-often-the-e-paper-does-a-full-refresh)).
  New forecast data is drawn at once only while the forecast page is up;
  elsewhere it appears with the next full refresh. The house page only joins
  UP/DOWN once it has data.
- **Nothing changes?** A resend with the same data is ignored on purpose.
- **After a restart** the device starts empty and gets its data at each
  blueprint's next run. Set the **Note 4 online entity** input so it is sent as
  soon as the device is back.

## The Skin select jumps back

The skin you picked is not compiled in. Add its line
(`base/skins/<skin>.yaml`) under `packages: core: files:` in your thin config
and reflash. The log says "Skin ... is not in this build".

## Reading the logs

Read them over Wi-Fi:

```sh
esphome logs note4-va.yaml
```

Add `--device <ip address>` if your network does not resolve the device's
name. The ESPHome dashboard's **Logs** button does the same.

Avoid the USB serial port for logs: opening it with DTR/RTS asserted, which many
serial monitors do, resets the board. Over Wi-Fi nothing is interrupted, and
the log stream does not count as a Home Assistant connection.

While the device is in light sleep (on battery, nothing listening), it is still
reachable over Wi-Fi; plugging in USB turns light sleep off.
