# Updating ESP Thermostat Solo over Wi-Fi

Use over-the-air (OTA) updates for routine upgrades starting with 0.5.3. The
default address is `http://ter01.local`. Upload only the application image
`esp_termostat_solo.bin`. Never upload `factory.bin`, the bootloader or the
partition table through OTA.

```powershell
python tools/ota.py releases/0.8.8/esp_termostat_solo.bin
```

For another host or IP address, add a URL such as `--url http://192.0.2.58`. The
script uses only the Python standard library. Before uploading, it verifies the
chip, project, version and SHA-256 checksum. After uploading, it checks that the
board rebooted, switched slots, started successfully and confirmed the expected
ELF hash. It also compares the settings and both probe calibrations. Since 0.6.0,
it checks the analysis revision and parameters. The network configuration stays
intact, and since 0.7.0 the script also compares it and its revision. The client
sends the image in 4 KB blocks with a short pause and an explicit HTTP body
length. It does not use chunked encoding.

Since 0.7.0 you can also open **Settings → OTA update** in the web interface. The
web client checks the BIN header, performs the preparation handshake, shows
progress and verifies the new boot, ELF identity and preserved settings. The
ESP32 verifies the image hash before activation.

## What happens during an update

Keep both probes physically connected. Before sending the image, the script asks
the board to prepare. The sensor tasks finish their transactions, release the RMT
channels and mark the readings invalid with the status `updating`. The GPIOs
remain inputs with pull-ups. Control continues and requests ON because the
readings are invalid. In `none` mode this is a simulation. After an error, the
firmware recreates the buses and requires three readings before marking them
valid again. After a successful write, the board restarts. This briefly interrupts
measurement, networking and software control.

Since 0.8, preparation and upload both require PIN authentication. The script asks
the board to display the PIN and hides your input in the terminal. The optional
`--session-file` stores only a short-lived session and never the PIN. In the web
interface, sign in before opening the OTA tab. A restart ends the session.
Configuration fingerprints from `/api/info` allow verification to finish without
changing permissions. On the first migration from 0.7, the script requests a new
PIN to compare the migrated configuration. Subsequent routine updates also
compare SHA-256 configuration fingerprints. NVS retains the PIN and failed
attempts.

## Partitions and rollback

| Partition | Offset | Size |
|---|---:|---:|
| NVS | `0x9000` | `0x6000` |
| PHY | `0xf000` | `0x1000` |
| ota_0 | `0x10000` | `0x1e0000` |
| ota_1 | `0x1f0000` | `0x1e0000` |
| otadata | `0x3d0000` | `0x2000` |

The layout fits within the 4 MB flash. Each application slot holds 1,966,080 bytes.
An update erases the inactive slot one sector at a time and writes the new image
there. Interrupted transfers are discarded. Failed validation leaves the selected
boot slot unchanged.

The bootloader has rollback enabled. The new application can confirm startup
only after at least 10 seconds of operation and once all of these conditions hold.

- The control loop is running.
- The thermostat settings, network configuration and access PIN have been saved.
- Wi-Fi is connected or the access point is working.
- The web interface and LCD have started.
- Both sensor tasks have attempted at least three readings each.

Valid temperatures and Home Assistant (HA) acknowledgements are optional for
this check. A disconnected sensor still produces a sensor fault. If the checks
have not passed within 60 seconds, the application requests rollback. A reset or
crash before confirmation triggers rollback at the next boot. On the first USB
installation, the same checks establish the initial valid slot. See
[ESP-IDF OTA and rollback](https://docs.espressif.com/projects/esp-idf/en/v5.3.1/esp32/api-reference/system/ota.html).

Rollback restores the application while keeping the stored configuration format.
Future settings migrations must therefore remain compatible with the previous
version. OTA leaves the bootloader and partition layout unchanged. You can upload
this version repeatedly without changing NVS.

The firmware closes rejected POST transfers immediately and reserves enough
network sockets for simultaneous web pages, OTA, MQTT and mDNS.

## HTTP interface

`GET /api/info` returns an `ota` object containing `supported`, `max_size`,
`slot`, `pending_verify`, `rollback_available`, `prepare_required`, `version` and
`elf_sha256`.

Both preparation and upload require the current `X-Thermostat-Token` from
`/api/info` and a valid `X-Thermostat-Session` header.

1. Send `POST /api/update/prepare` with an empty body. Wait for `ready`, which
   confirms that both probes have released their RMT channels.
2. Within 10 seconds of that confirmation, send the binary image to
   `POST /api/update` with content type `application/octet-stream`.

If the client disappears after preparation, measurements resume automatically
within 150 seconds. The transfer has a 120-second limit and a separate timeout
while waiting for data. Other error paths resume readings immediately. The script
does not blindly retry after a connection loss.

As with settings requests, the device verifies the Host header and a token to
guard against requests from other websites. CORS is disabled. Use the interface
on a trusted LAN. PIN authentication has been available since 0.8. These checks
do not establish a cryptographic publisher signature.

The device rejects images for a different chip or project, factory images, an
incorrect length or SHA-256 checksum, and versions earlier than 0.5.3. It also
rejects transfers while awaiting startup confirmation or a settings save.

## One-time migration from 0.4.x

The older firmware has one application partition and lacks OTA support. Back up
the current flash and NVS, verify the board's identity and use USB to write only
the following files from the current version.

```text
0x1000   bootloader.bin
0x8000   partition-table.bin
0x10000  esp_termostat_solo.bin
0x3d0000 ota_data_initial.bin
```

**Do not write a factory image or erase NVS.** The new layout preserves the
position and size of NVS and PHY. After boot, check both probes, the original
settings and network connectivity. Then perform an actual OTA update with the
script and verify that the second slot boots and confirms startup. Use Wi-Fi for
later updates. Reserve USB for explicitly agreed recovery work.

On the bench in `none` mode, you can test rejection of malformed transfers before
a valid OTA update. **The live test writes invalid data to the inactive slot.**
Always follow it with a valid OTA update to restore a usable rollback target.

```powershell
python tests/ota_live.py releases/0.8.8/esp_termostat_solo.bin
python tools/ota.py releases/0.8.8/esp_termostat_solo.bin
python tools/check_sensors.py --sensor 1 --samples 10
python tools/check_sensors.py --sensor 2 --samples 10
```

## Language settings and migration from 0.8.5

The LCD language has its own NVS namespace and survives an update. The browser
stores the web language. The new analysis model adds parameters, so use the
script from the current version. If the analysis fingerprint changes, the script
asks you to sign in again after reboot. It verifies every original parameter and
the exact defaults for all new ones. An older web page may report this expected
change as a configuration mismatch.

This source distribution provides no signed binary release. SHA-256 checks
integrity, but cannot establish who published the image. The tests in
`tools/test.ps1`, `tests/web.cjs` and `tests/ota_migration_tests.py` run offline.
**`tests/ota_live.py` writes to a real device.** Exclude it from offline
simulations.
