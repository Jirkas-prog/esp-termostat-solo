# ESP Termostat Solo

Samostatná varianta pro původní TTGO T-Display: dvě DS18B20 sondy, web, MQTT discovery a volitelný výstup.

![Webový přehled se smyšlenými hodnotami](docs/previews/overview-en.png)

_Webové rozhraní se simulovanými měřeními. Připojení obou sond popisuje [schéma](docs/ZAPOJENI.svg)._

[Úplný katalog projektů](https://github.com/Jirkas-prog/Jirkas-prog/blob/main/catalog.cs.md)

## Sestavení a nastavení

ESP-IDF 5.3.1, cíl esp32. Host testy: tools/test.ps1; web: node tests/web.cjs. Výchozí režim none neovládá relé. Firmware je experimentální a nenahrazuje ochranu topného systému. OTA používá tools/ota.py včetně přípravného handshake; zachovejte NVS a kalibrace. Měřené trendy nejsou důkazem chodu čerpadla.

## Obsah repozitáře

Zdrojové kódy, konfigurace sestavení a dostupné testy. Soukromé přístupy, záznamy instalací, zálohy zařízení a dříve sestavené binární soubory sem nepatří. Příklady vyplňte vlastními údaji až místně.

Původní zdrojový snímek byl uložen 1. 11. 2026; aktuální změny uvádí [CHANGELOG.md](CHANGELOG.md). Stav konkrétních kontrol je uveden v `VALIDATION.md`; nahrání zdrojů neznamená nové ověření na fyzickém zařízení.

## Další projekty

[Přehled projektů Jirkas-prog](https://github.com/Jirkas-prog) · [Home Assistant doplňky](https://github.com/Jirkas-prog/home-assistant-addons)

## Jazyk a aktuální verze

[English](README.md) · Verze zdrojů **0.8.8**. Aktuální výsledky sestavení a simulací jsou v [VALIDATION.md](VALIDATION.md).

Jazyk webu přepnete nahoře i bez PINu; ukládá se v tomto prohlížeči. Jazyk LCD nastavíte nezávisle v Nastavení → Displej → Jazyk LCD, případně místně v položce 22/22. Oba jazyky používají interní kódy `cs` a `en`. Volba jazyka nemění meze, kalibrace, síť ani MQTT témata.

Sestavení: `./tools/build.ps1`. Testy: `./tools/test.ps1`, `node tests/web.cjs`, `python tests/ota_migration_tests.py`. Před prvním použitím čtěte [instalaci a obnovu](README.md#build-and-setup). Pro existující desku použijte [OTA](docs/OTA.md), sondy zůstávají připojené.

Při přechodu z 0.8.5 se zachovají původní parametry analýzy a doplní se nové výchozí hodnoty. Nové rozpoznávání přiložení je vypnuté. Použijte aktuální skript OTA: stará webová stránka může po změně formátu analýzy ohlásit rozdíl konfigurace. Skript po novém přihlášení ověří každý původní parametr.

## Instalace a obnova

Použijte původní LILYGO / TTGO T-Display s ESP32 a LCD ST7789 135 × 240; S3 potřebuje jiný port. Sondy jsou na GPIO27/GPIO26, volitelný výstup na GPIO25/GPIO33. Datové vodiče ani jejich pull-up nesmějí být na 5 V; používají 3,3 V. Vnitřní pull-up zůstává zapnutý. Výstup je výchozím nastavením `none` a pouze simuluje požadavek oběhu.

Sestavení vyžaduje PowerShell 7, ESP-IDF 5.3.1 a odpovídající Python/kompilátor; host testy Visual Studio C++ Build Tools, webové testy Node.js, Playwright a Edge. Pythonová kontrola `tools/verify.py` potřebuje PyYAML a Jinja2. Cesty sestavení upravují `-IdfPath`, `-ToolsPath`, `-PythonEnv`, `-StageRoot`. Lokální výstupy jsou v `releases/0.8.8/`; veřejný kanál nabízí zdroje, nikoli binární balíčky.

Pouze první instalace používá odpovídající `factory.bin` na adrese `0x0` a smaže nastavení NVS. Novou desku nastavte přes záložní hotspot, potom otevřete zvolený hostname (výchozí `http://ter01.local`). Další aktualizace provádějte přes [OTA s přípravným handshake](docs/OTA.md), obě sondy mohou zůstat připojené. Před změnou uchovejte starý obraz a export parametrů analýzy.

OTA zapisuje neaktivní oddíl. Chybný obraz se nevybere ke startu a nepotvrzený start se vrací na předchozí obraz. Návrat firmwaru však nevrací NVS: po uložení nového formátu analýzy může starší verze potřebovat původní export. Chybu sítě opravte přes záložní AP; pokud není dostupný, obnovujte na odděleném stole. Tovární smazání vyžaduje nové nastavení i kalibrace. Před odstraněním firmwaru obnovte nezávislé ovládání čerpadla.

## Podmínky použití

Experimentální projekt vyžaduje samostatné mechanické a elektrické ochrany topení. Veřejný zdroj není certifikace ani záruka spolehlivosti. Tento repozitář zatím neurčuje společnou licenci vlastního kódu; zveřejnění samo neuděluje obecné oprávnění k dalšímu šíření. Licence použitých ikon a fontu najdete v [NOTICE.md](NOTICE.md).
