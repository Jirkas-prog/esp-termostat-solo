# ESP Thermostat Solo with Home Assistant over Wi-Fi and MQTT

## MQTT Discovery

Since 0.7.0, **MQTT Discovery** has been enabled by default. Home Assistant (HA)
shows one device named **Termostat ter01** with 24 entities, or 25 entities when
the optional verification PIN is enabled in 0.8.0 or later. Set HA to use the same
broker and enable Discovery with the same prefix. In the web interface, open
**Settings → MQTT and Home Assistant** to configure credentials, topic, name and
Discovery. See the [network setup guide](../README.md#build-and-setup).

Starting with 0.8, you can enable the **Ověřovací PIN** (verification PIN) text
sensor in MQTT settings. Its retained value is published to
`wifi2mqtt/termostat-solo/access` under `verification_pin`. Disabling the sensor
removes the retained message and the Discovery definition. By default, the device
publishes temperatures after a 0.2 °C change or after 60 seconds, whichever
comes first.

Earlier versions published telemetry alone, so even a working connection might
leave the HA device registry empty. For explicit delivery acknowledgements from
HA, install the separate [ack.yaml](ack.yaml) package. Without it, fault bit 64
remains set and `ha_delivery=false`. Discovery does not generate acknowledgements.
Install the ACK automation only once.

## Manual integration with Discovery disabled

The original YAML package uses an expiry of 190 seconds for the default maximum
transmission interval of 60 seconds. If you change the maximum, set both
`expire_after` and `off_delay` to `3 × maximum + 10 s`. Discovery updates these
automatically.

Copy `termostat_solo.yaml` to `packages/` and merge the following with your
existing package configuration. Keep only one `homeassistant` key.

```yaml
homeassistant:
  packages: !include_dir_named packages
```

Check the HA configuration before restarting. For a new board, use the hotspot
and follow the [installation steps](../README.md#build-and-setup). The examples use
default values. Supply the credentials for your own installation.

## MQTT topics

Solo shares the `wifi2mqtt` topic root with the lights and IR remote. It has its
own `wifi2mqtt/termostat-solo` branch. The IR remote uses `wifi2mqtt/state` and
`wifi2mqtt/trigger`. Since 0.3.0, the local web interface has been available at
`http://ter01.local/`. Renaming the host in the web interface keeps the MQTT
branch and client ID unchanged, so HA needs no corresponding name change.

| Topic | Payload |
|---|---|
| `wifi2mqtt/termostat-solo/state` | JSON after a 0.2 °C change, at least every 60 s or on a fault change. QoS 1, no retain. |
| `wifi2mqtt/termostat-solo/event` | Snapshot on fault changes, no retain |
| `wifi2mqtt/termostat-solo/availability` | Retained `online`, last will (LWT) of `offline` |
| `wifi2mqtt/termostat-solo/ack` | Sequence number acknowledged by HA, no retain |

The topics, entity IDs and MQTT client ID `kamna-termostat-solo` are distinct from
those in the redundant thermostat project. Only one connection can use a given
client ID at a time. Since 0.7.0, additional boards receive their own IDs and topic
branches automatically. You can edit these in the web interface.

## Entities and readings

The package provides inlet, outlet, average, minimum, maximum and difference
readings, a diagnostic entity with JSON attributes, and indicators for circulation
requests, output enablement, faults and connectivity. With the default interval,
values expire after 190 seconds without a new message. A faulty sensor becomes
unavailable. The integration never substitutes zero for a missing temperature.
The difference entity omits `device_class: temperature` because it represents a
difference between temperatures.

In `none` mode, `pump_request=true` indicates a **simulated request**. The report
explicitly includes `output_enabled=false`, `active_relay_mode=none` and
`command_sent=null`. Even with an active output, `command_sent=true` cannot
confirm that the pump is running. The saved selection is `settings.relay_mode`.
The actual output type is `active_relay_mode` because changes require a restart.

All temperatures use °C and `difference=outlet−inlet`. Aggregates require two
valid readings and use the individually calibrated values. The `sensor1` and
`sensor2` records hold validity, raw temperature, calibration and age.
`manual_remaining_s` shows how much time remains on a manual request. Diagnostics
include parameters, counters and the fault mask.

Since 0.4.0, `inlet` and `outlet` follow the outlet probe assignment in the web
interface. The physical sensors `sensor1` and `sensor2` still correspond to GPIO27
and GPIO26. Along with calibration, validity and faults, they now include a
calibrated `temperature` and a `role`. Existing HA entity IDs remain unchanged.
Fault names refer to the physical probe numbers.

Since 0.2.0, the JSON also includes `settings.display_*` and `display`. These
describe the selected temperature, night mode, diagnostics, time validity, local
minute of the day, LCD driver status and brightness setting. The existing
diagnostic entity receives the entire JSON object, so no additional entity or
MQTT topic is needed.

## Delivery and logging

The ACK automation confirms delivery to HA. Without it the device reports fault
bit 64 even when the broker accepts the connection. Check the access point,
broker, HA and ACK automation before diagnosing a radio fault. Communication
failures do not affect local switching. Keep retain disabled for state, event
and ACK messages. An old value cannot establish that the device is online.

This version provides settings and manual ON via the LCD/TTP224 or USB. The
package uses Wi-Fi for telemetry and monitoring and provides no remote pump
control. Logbook records fault mask changes and loss of availability. Recorder
can keep temperatures, so check that the entities are included. The offline
counter in RAM resets on restart and cannot serve as a complete permanent log.

See the Home Assistant documentation for [MQTT sensors](https://www.home-assistant.io/integrations/sensor.mqtt/)
and [MQTT binary sensors](https://www.home-assistant.io/integrations/binary_sensor.mqtt/).
