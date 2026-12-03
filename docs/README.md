# Documentation

Firmware for using the Zectrix Note 4 as a Home Assistant voice assistant. It
is a work in progress, but everything these pages describe works on the device.

| Page | What it covers |
|---|---|
| [Installation](installation.md) | What you need, backing up the factory firmware, the thin config, first flash over USB, updates over the air, adding the device to Home Assistant. |
| [Blueprints](blueprints.md) | The four Home Assistant blueprints that feed the screen (the "Now" card, tomorrow's forecast, today's events, the house page), the conversation agent's tool for pictures with the answer, and the device actions they call. |
| [Screens and buttons](screens.md) | Every screen, how the buttons move between them, the nine skins, the six screen languages and the settings Home Assistant shows for the device. |
| [Battery and power](power.md) | Measured battery life, the "Battery saver" and "Quiet at night" switches, light sleep, CPU frequency scaling and how often the e-paper does a full refresh. |
| [Troubleshooting](troubleshooting.md) | No Wi-Fi or "No HA" on screen, a wake word that does not react, no sound, ghosting, blueprint data that does not appear, reading logs. |
| [Architecture](architecture.md) | For contributors: repository layout, the e-paper driver, the UI refresh policy, the skin API, translations and the audio stack. |
| [Hardware notes](HARDWARE.md) | Board, pin map, I2C map, power latch, battery curve, the codec's echo reference and what other Note 4 projects found. |
