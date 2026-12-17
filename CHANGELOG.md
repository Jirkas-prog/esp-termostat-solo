# Changelog

## 0.8.8 — 2026-12-17

- Add saved Czech/English web language and a separate PIN-protected LCD language setting. Preserve drafts, user data and all control settings.
- Translate forms, accessibility labels, sensor/network errors, analysis captions and OTA feedback. Add accented LCD text and localised decimals without a second framebuffer.
- Include the existing 0.8.6/0.8.7 analysis improvements: sustained thermal-trend confirmation, optional refuelling advisory and append-only migration from analysis formats 1/2. Control thresholds/protections are unchanged; refuelling advice is disabled by default.
- Verify known analysis migrations in the OTA client and retain the LCD language. Keep connected-probe preparation, image validation and rollback rules.
- Add migration, NVS and bilingual browser/raster tests; bilingual documentation and source-card metadata. No device deployment or prebuilt binary distribution.

## 0.8.5

Previous public source snapshot. Versions 0.8.6/0.8.7 were not separate public releases here.
