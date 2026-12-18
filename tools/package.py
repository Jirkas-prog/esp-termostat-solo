"""Package the SOLO build; never flash a connected device."""
import hashlib
import json
from pathlib import Path
import shutil
import sys

root = Path(__file__).resolve().parents[1]
out = Path(sys.argv[1])
release = root / 'releases' / '0.8.8'
release.mkdir(parents=True, exist_ok=True)
meta = json.loads((out / 'flasher_args.json').read_text())
factory = bytearray(b'\xff' * max(int(a, 0) + (out / p).stat().st_size for a, p in meta['flash_files'].items()))
for address, source in meta['flash_files'].items():
    data = (out / source).read_bytes()
    start = int(address, 0)
    factory[start:start+len(data)] = data
    shutil.copy2(out / source, release / Path(source).name)
(release / 'factory.bin').write_bytes(factory)
shutil.copy2(out / 'dependencies.lock', release / 'dependencies.lock')
manifest = {'project': 'ESP TERMOSTAT SOLO', 'version': '0.8.8', 'chip': 'esp32',
            'board': 'LILYGO TTGO T-Display original ESP32', 'flash_size': '4MB',
            'factory_offset': '0x0', 'update_transport': 'OTA', 'ota_min_version': '0.5.3', 'output_default': 'none', 'status': 'BENCH TEST REQUIRED',
            'sha256': {p.name: hashlib.sha256(p.read_bytes()).hexdigest() for p in release.glob('*.bin')}}
manifest['source_sha256'] = {p.relative_to(root).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
    for base in (root/'common', root/'firmware') for p in base.rglob('*')
    if p.is_file() and 'managed_components' not in p.parts and p.name not in ('sdkconfig','sdkconfig.old')}
(release/'manifest.json').write_text(json.dumps(manifest, indent=2)+'\n')
(release/'CTI-ME.txt').write_text(
    'ESP Thermostat Solo 0.8.8 / Original TTGO T-Display ESP32\n'
    'After connecting to Wi-Fi, open http://ter01.local/ and change the hostname there if needed.\n'
    'The web interface has an overview and settings for Wi-Fi, hotspot, MQTT, sensors, display and OTA.\n'
    'Unlock settings with the random four-digit PIN on the LCD. The session expires after five minutes of inactivity.\n'
    'Wi-Fi supports up to eight networks in priority order and an AP entry.\n'
    'By default, MQTT reports a 0.2 C change or sends an update after 60 seconds, whichever comes first.\n'
    'The optional MQTT verification PIN is disabled on new installations.\n'
    'Without configured Wi-Fi, use the TERMO-xxxxxx hotspot details on the LCD and open http://192.168.4.1/.\n'
    'Default NONE mode holds GPIO25=0 and GPIO33=0. It sends no pulse and leaves the driver inactive.\n'
    'Disabling the output in software cannot confirm the position of a connected NC contact.\n'
    'GPIO27 is the inlet probe and GPIO26 the outlet probe by default. Never exceed 3.3 V on DATA.\n'
    'Power the probes from the actual board 3V3 pin. Rewire and relabel the old 5 V connector contact.\n'
    'Power the board via USB or a separate 5 V input. GPIO27 is DATA. Never hold it HIGH to power a probe.\n'
    'Before installation, read README.md and docs/ZAPOJENI.md in the source repository.\n'
    'For the first bench installation, verify the port and replace COMx below.\n'
    'WARNING! factory.bin OVERWRITES NVS, erasing settings, network configuration and sensor bindings.\n'
    'python -m esptool --chip esp32 --port COMx write_flash 0x0 factory.bin\n'
    'Always use OTA for later updates. Run the following command from the source repository.\n'
    'python tools/ota.py releases/0.8.8/esp_termostat_solo.bin\n'
    'For older firmware without OTA, follow the one-time USB migration in docs/OTA.md and preserve NVS.\n'
    'An application update preserves a previously enabled relay output!\n'
    'See README.md for initial flashing and VALIDATION.md for test coverage. Physical tests are still required.\n', encoding='utf-8')
print(f'Packaged {release}')
