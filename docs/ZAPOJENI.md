# ESP Thermostat Solo wiring and backup control

## First stage with two probes and no driver or relay

**Connect both probes directly, without adapters, and power them from 3.3 V.**
Disconnect the connector wire that previously ran to the board's 5 V pin, move
it to the actual **3V3** pin and relabel the contact. Never join the 5 V and 3V3
rails. This connector now supplies the probes and can no longer feed 5 V into
the board.

Power the board with regulated 5 V via USB or its separate 5V/GND input. Check
polarity, circuit protection and the ratings of the supply and cables. During USB
servicing, keep independent 5 V supplies from feeding into each other. Never apply
5 V to the relabeled 3V3 contact. Measure the voltage at the probes while sensor
conversion and Wi-Fi transmission run concurrently. The DS18B20 supply must stay
within its data sheet limits, with a minimum of 3.0 V.

| Probe | VDD (red) | GND (black) | DQ (yellow) |
|---|---|---|---|
| 1 — heat exchanger inlet | Board 3V3 | GND | GPIO27 |
| 2 — heat exchanger outlet | Board 3V3 | GND | GPIO26 |

The table shows the default assignment used in the diagram. Since 0.4.0, you can
select the outlet probe in settings. Swapping the roles leaves the wiring and
calibration of the physical probes unchanged.

The colors match the product listed below. Check your actual probes. Each probe
has its own 1-Wire bus and a **separate external 4.7 kΩ pull-up from DQ to 3V3**
inside the enclosure. Since 0.2.0 the internal pull-ups on GPIO27 and GPIO26 have
also been **enabled** (`en_pull_up=true`) at the user's request. The external
4.7 kΩ resistors can stay in parallel. They remain useful for longer cables
because the internal pull-ups are much weaker. Both probes share GND and use
external power. Fit 100 nF between VDD and GND at the probe connections for
decoupling.

**Never hold GPIO27 HIGH to power a probe.** This firmware uses it for probe 1 DQ,
which goes LOW during 1-Wire communication. Even an unused GPIO held HIGH is a
logic output subject to voltage drop and changes during boot or reset. Use the
board regulator's continuous 3V3 rail. Measure the supply voltage and idle DATA
level before connecting the probes and board.

If the original 5 V contact must remain the board's power input, an alternative
is to fit a separate 5 V to 3.3 V regulator at the probes. Power both adapters
and their pull-ups from that regulator. Only the 3.3 V DQ lines go to GPIO27/26.
This alternative needs no firmware changes. The drawing shows the primary layout.

During this first stage, leave GPIO25 and GPIO33 disconnected from any driver and
terminate them separately. The firmware holds them LOW even when a fault requests
ON. This **provides no galvanic isolation** and does not guarantee that the NC
contact of a connected relay will be open.

Ensure good thermal contact with the heat exchanger inlet and outlet pipes,
secure the probes and insulate them from the surrounding air. The DS18B20 has a
125 °C limit, and the cable or seal may have a lower rating. Keep the probes
away from firebox surfaces and flue gases. Route signal wiring separately from
mains and motor cables. Validate the bus length with an oscilloscope and
interference tests. Changing the software timeout alone is insufficient.

## Optional TTP224 keypad

Use 3V3 for VCC, a common GND, momentary mode and active-HIGH outputs. Connect
Q1=GPIO32, Q2=GPIO17, Q3=GPIO36 and Q4=GPIO39. Add a 10 kΩ pull-down from each
input to GND. GPIO36/39 lack internal pull-downs. GPIO33 is now dedicated to
driver IN2. **Do not connect the keypad to GPIO33 using the wiring from the
two-controller project.**

The LCD connections remain MOSI19, CLK18, CS5, DC16, RST23 and BL4. The optional
WDI output on GPIO13 toggles every 100 ms only after the control loop has run.

## Later stage with one H-bridge and one relay

The firmware supports a two-input H-bridge such as the DRV8833 used in the
`41_Vánoční světýlka` project. Connect the coil between AOUT1 and AOUT2. For a
**5 V coil**, use VM=5 V, common GND, AIN1=GPIO25 and AIN2=GPIO33. **Run a
separate VM lead from the same 5 V supply. Never power the coil from the
relabeled 3V3 contact.** Add a 10 kΩ pull-down to each input.

Keep both inputs of the unused second bridge LOW. Decouple VM as specified by
the data sheet and module. Unless the module already handles this, hold `nSLEEP`
HIGH through **47 kΩ to VM = 5 V**. TI permits this resistor connection in
section 7.3.4. No additional GPIO is needed for nSLEEP. VM still needs the
separate 5 V lead after the connector change. Check the actual module with a
meter. Match the current limit and thermal rating to the coil. Never drive the
mains pump directly from the bridge.

| Mode | ON request | OFF request | Behavior |
|---|---|---|---|
| `none` | IN1=0, IN2=0 | IN1=0, IN2=0 | Measurement and simulation, coil unpowered |
| `nc` | 00 | Hold 10 | Monostable 5 V coil, COM–NC contact |
| `no` | Hold 10 | 00 | Monostable 5 V coil, COM–NO contact |
| `latching` | Pulse 10 | Pulse 01 | Single-coil latching relay, then 00 |

In `nc` and `no` modes you can replace the bridge with a 3.3 V-compatible,
active-HIGH MOSFET driver with a coil flyback diode. Leave GPIO33 disconnected
in that case. An active-LOW relay module needs additional changes before it can
follow this table.

For a latching relay, verify the SET=10 and RESET=01 polarities. Select a pulse
length of 20–200 ms according to the data sheet. The default is 50 ms, with at
most one pulse every 2.1 s. A software timer ends the pulse independently of the
control task. A complete CPU freeze requires a hardware pulse limiter. A latching
relay will not switch to ON by itself after a power failure.

The previously mentioned **PE014F12 uses a 12 V coil**. The DRV8833 supply limit
is 10.8 V. Never use this combination at 12 V. The PE014F12 requires a different
driver and supply.

For a monostable relay, COM–NC is preferred because the contact closes when the
driver goes LOW or the 5 V supply fails. This cannot protect against a mechanically
stuck contact. An external watchdog can cut power to the NC coil upon loss of WDI.
This version has no connected watchdog status input, relay feedback or flow
feedback.

## Mechanical thermostat and mains wiring

During the first stage, leave the existing mechanical control fully operational.
Later, the electronic contact can be wired in parallel with a mechanical
**temperature switch that closes on rising temperature** so that either contact
can start the pump. The electronics must never block the mechanical control in
series. A simple emergency cutout that opens on a rise in temperature requires
additional circuitry for this arrangement.

Both branches must use the same protected pump supply. Never combine different
phases or separate backup sources. Each contact must handle the full motor startup
current independently. Arrange N, PE and protective devices for the actual
installation. A qualified electrician must complete and verify the mains wiring.
The diagram illustrates the principle only. The pump and relay models are still
undecided, and the drawing is unsuitable as an approved mains assembly plan.

## References

- The [DS18B20 data sheet, pages 2 and 7](https://www.analog.com/media/en/technical-documentation/data-sheets/ds18b20.pdf) covers VDD, VPU, VIH with external power, CRC and conversion.
- The [ESP32 data sheet](https://www.espressif.com/sites/default/files/documentation/esp32_datasheet_en.pdf) covers voltage domains, GPIOs and inputs 36/39.
- [DS18B20 probe from Drátek](https://dratek.cz/arduino-platforma/3068-teplomer-vodotesny-sonda-ds18b20-adapter-pro-arduino.html).
- The [TI DRV8833 data sheet](https://www.ti.com/lit/ds/symlink/drv8833.pdf) covers the VM range, nSLEEP, the input truth table and decoupling.
- Local references include `38_IRrem/ir-mqtt/platformio.ini`, `38_IRrem/gateway/main/display.c` and `41_Vánoční světýlka/README.md`.
- The font in `firmware/main/font8x8_basic.h` retains the original public-domain header.
