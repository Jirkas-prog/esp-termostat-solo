# ESP Thermostat Solo

[Project catalog](https://github.com/Jirkas-prog/Jirkas-prog/blob/main/catalog.md) · [Home Assistant and MQTT](home-assistant/README.md) · [Changelog](CHANGELOG.md)

Source version **0.8.8** for the original LILYGO / TTGO T-Display (ESP32, ST7789 135 × 240). One controller reads two DS18B20 probes, displays inlet/outlet temperatures and their difference, and offers a local web interface and MQTT Discovery. Relay output is optional and defaults to **none** (simulation).

![Web interface with synthetic measurements](docs/previews/overview-en.png)

This is independent of the [two-controller ESP Thermostat](https://github.com/Jirkas-prog/esp-thermostat). Do not use its topology, configuration or pin assignment. Solo uses GPIO27 and GPIO26 for probes; GPIO25/GPIO33 are reserved for the optional output. Follow the [wiring diagram](docs/ZAPOJENI.svg) and [wiring notes](docs/ZAPOJENI.md). The T-Display S3 needs a different port.

<a id="sestavení-a-nastavení"></a>
## Build and setup

Use ESP-IDF **5.3.1**, target `esp32`, PowerShell 7 and the matching IDF Python/compiler environment. Build paths can be supplied through `-IdfPath`, `-ToolsPath`, `-PythonEnv` and `-StageRoot`. Host tests use Visual Studio C++ Build Tools; browser tests use Node.js, Playwright and installed Microsoft Edge (or `BROWSER_CHANNEL`). Python verification needs PyYAML and Jinja2.

```powershell
./tools/test.ps1
./tools/build.ps1
node tests/web.cjs
python tests/ota_migration_tests.py
python tools/verify.py
```

Make Playwright available to Node (for example install it locally with `npm install --no-save --package-lock=false playwright`). Build outputs are local under `releases/0.8.8/`; this repository remains a source-only distribution. `tools/build.ps1` builds and packages without uploading.

For a new board only, use the matching factory image at `0x0` and verify the serial port and board yourself. **Factory installation overwrites NVS.** Set up Wi-Fi, AP and MQTT through the fallback hotspot, then open the configured host name (default `http://ter01.local`). Existing boards are updated over **OTA**, not routine USB flashing. Keep both probes connected and use the preparation handshake. See [OTA and recovery](docs/OTA.md).

Never connect a 5 V pull-up to the ESP32 data pins. Probe data uses 3.3 V; firmware retains the requested internal pull-ups. Wiring and independent mechanical/electrical protections must be verified before enabling a real relay. Trends and estimated flow do not prove that the pump is running.

## Languages and settings

The **Web language** selector is available above the overview, including before PIN login. It persists per browser using `cs` or `en`; Czech is the default. **Settings → Display → LCD language** saves a separate device choice in NVS. The physical keypad exposes the same LCD choice at item 22/22. A language change does not alter thresholds, calibration, Wi-Fi order, passwords, MQTT topics or analysis parameters. Czech numbers use a decimal comma; English numbers use a point.

PIN-protected settings retain the existing one-second attempt limit, hourly limit after ten failures, display timeout and five-minute inactivity expiry. Names, credentials and protocol values are never translated. The optional MQTT PIN entity keeps its existing name/identity so existing HA configurations remain valid.

## Updates and migration

Build the new version, retain a copy of the previous image and export the analysis parameters. From the current checkout, run `python tools/ota.py releases/0.8.8/esp_termostat_solo.bin --url http://ter01.local` only when deliberately performing an update. This audit did not run that command against a board. The script checks the image SHA-256, chip/project, preparation, changed boot/slot, exact image identity, startup confirmation and preserved settings.

Upgrades from 0.8.5 keep all existing control/network settings and analysis values. Analysis storage formats 1 and 2 are read without rewriting NVS; new parameters receive defaults. The longer confirmed trend prevents second-by-second warming/cooling changes. Optional refuelling advice defaults to disabled; calibrate it for the installation before use. See [the analysis model](docs/ANALYSIS.md).

Use the current OTA script for the 0.8.5 migration. Because appended analysis fields change the configuration digest, it requests a new PIN after reboot and verifies the preserved values plus the exact new defaults. An older web page may instead report a configuration mismatch; reload the current UI and verify the settings. Normal later web OTA checks also preserve the LCD language.

## Recovery and removal

OTA writes the inactive application slot and leaves NVS/partitioning intact. Failed image validation does not select the new slot; a failed unconfirmed boot rolls back. Network mistakes can be corrected through the fallback AP. Preserve the previous image and use an isolated bench for recovery if neither network nor AP works. A factory erase requires complete reconfiguration and calibration.

Rollback does not roll back NVS. Merely loading an old analysis format does not rewrite it; after saving the new format, an older firmware may require restoration of its earlier analysis export. Control settings use their existing format. Remove the controller only after restoring an independent working pump-control arrangement.

## Validation and terms

[VALIDATION.md](VALIDATION.md) reports build, host/browser simulation and memory limits. No board, live HA installation or household data was used in this validation. Firmware is experimental and does not replace heating-system protection. There is no project-wide licence declaration for the original code; existing third-party notices are in [NOTICE.md](NOTICE.md).

[Profile](https://github.com/Jirkas-prog) · [ESP32 projects](https://github.com/Jirkas-prog/Jirkas-prog/blob/main/esp32.md) · [Redundant thermostat](https://github.com/Jirkas-prog/esp-thermostat)
