# Validation — 0.8.8

Date: 2026-12-17. This is a source update, not a prebuilt binary release. All data used in previews and tests is synthetic.

## Tests completed

- `tools/test.ps1`: control, LCD, language/NVS, thermal analysis, network/MQTT Discovery and access-policy suites passed.
- Language persistence uses the real storage implementation with simulated NVS. Tests include missing/invalid data, failed writes/commits and Czech → English → restart → Czech. LCD raster tests cover both languages, decimal comma/point, Czech accents, invalid readings, extreme values, all four rotations and framebuffer bounds.
- `tests/web.cjs`: all browser assertions passed in Microsoft Edge. Clean and migrated browser profiles passed Czech → English → reload → Czech; LCD language persisted independently. Tests cover English settings at 320/1440 px, five responsive widths (320–1440 px), PIN login/expiry, Wi-Fi/AP order, MQTT, forms/errors/accessibility, stale revisions, draft preservation, model import/export, sensor roles, rotations, null/offline states and simulated OTA preparation/upload/identity/preservation. No JavaScript errors were reported.
- The browser runner initially stalled during shutdown after all assertions passed. Its bounded shutdown was corrected and separately smoke-tested to exit successfully; the full assertion suite was not repeated for that teardown-only change.
- `python tests/ota_migration_tests.py`: both offline tests passed for known 30/32/44-parameter model shapes. Existing values/revisions must remain identical; only documented defaults may be appended. Changed or unknown shapes are rejected. Analysis tests also cover old storage formats without rewriting NVS on load.
- ESP-IDF 5.3.1 cross-compilation and packaging succeeded. `python tools/verify.py` checks the image/chip, partitions, SHA-256, source/staging identity, embedded web assets, HA templates, SVG and documentation links.
- Regulation, probe and relay implementation files and partition tables are unchanged. Existing newer analysis fixes are retained as advisory outputs, separate from pump control.

## Memory and image sizes

| Item | Result |
| --- | ---: |
| Application image | 1,306,944 B |
| OTA application slot | 1,966,080 B |
| Remaining slot space | 659,136 B (about 34%) |
| Static DRAM (data + BSS) | 47,892 B |
| Remaining linker DRAM | 132,844 B |
| IRAM used / remaining | 101,222 / 29,850 B |
| Flash read-only data | 412,128 B |

Linker space is **not** measured free heap. The existing LCD framebuffer allocates 64,800 B at runtime; stacks, networking and fragmentation require additional RAM. Web translations are stored in flash and processed in the browser, with no second framebuffer or device-side translation cache. Runtime heap, concurrent OTA/network peaks and long-duration behaviour were not measured.

## Locally built application SHA-256

`esp_termostat_solo.bin`: `d4469365000eb0fe044365d0a2b90b84afbfe07c2fb8abf91aba17ad566ddb2f`

This identifies the locally checked image, not a public binary download or bit-for-bit reproducibility guarantee.

## Scope and limits

Host tests ran on Windows with MSVC 2022, Node.js, Python and Edge. The installed ESP-IDF 5.3.1 SDK reports a dirty working tree (an unused Bluetooth submodule and example-script file types). `CONFIG_BT_ENABLED` is disabled; this remains the ordinary Solo firmware, not the separate BLE variant.

No USB/OTA upload, physical board, live HA, real sensor or personal configuration was used. Upgrade tests simulate browser/API and stored configuration behaviour; physical NVS migration, connected-probe OTA, rollback and power-loss recovery still require bench verification. The current OTA client verifies known appended model defaults; an older 0.8.5 web page may report a changed configuration digest after migration. See [OTA and recovery](docs/OTA.md) before updating. There are no signed firmware assets or binary release attachments for this source-only channel.
