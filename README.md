# Thermocouple Multiplexer (THMX)

A BREAD Slice that reads up to twelve thermocouples with one LTC2983
multi-sensor temperature converter. The twelve screw terminals come in six
pairs; each pair has its own cold-junction transistor on an isothermal ground
pour between its two terminals, and a DIP switch that sets the pair to two
single-ended channels or one differential channel. The LTC2983 runs from its
own analog rail (+5VA, 4.84 V from a TPS7A4901 LDO on +12 V) and talks to the
Nano over SPI through four 74AHCT1G125 buffers.

**Board:** L, 100 × 145 mm, 4 layers · **MCU:** Arduino Nano ·
**Generation:** G3 · details in [`slice.yaml`](slice.yaml)

**Site:** [schematic, board renders, fab outputs and case](https://feastorg.github.io/hardware/Slice_THMX/)

## Connections

Twelve 2-way 3.5 mm screw terminals along the front edge, numbered 1 to 12 on
the silkscreen from the bottom (USB) edge up, each marked + and −. Pin 1, the
lower pin, is +. Wire is 16-30 AWG. Any thermocouple type the LTC2983
supports can go on any terminal, and the types can be mixed.

| Terminal | Ref | Pair (switch) | LTC2983 channel, single-ended | Cold junction |
| --- | --- | --- | --- | --- |
| 1 | J3 | SW1, TCA | CH2 | CH3 (Q1) |
| 2 | J9 | SW1, TCB | CH1 | CH3 |
| 3 | J4 | SW2, TCA | CH5 | CH6 (Q2) |
| 4 | J10 | SW2, TCB | CH4 | CH6 |
| 5 | J5 | SW3, TCA | CH8 | CH9 (Q3) |
| 6 | J11 | SW3, TCB | CH7 | CH9 |
| 7 | J6 | SW4, TCA | CH11 | CH12 (Q4) |
| 8 | J12 | SW4, TCB | CH10 | CH12 |
| 9 | J7 | SW5, TCA | CH14 | CH15 (Q5) |
| 10 | J13 | SW5, TCB | CH13 | CH15 |
| 11 | J8 | SW6, TCA | CH17 | CH18 (Q6) |
| 12 | J14 | SW6, TCB | CH16 | CH18 |

As a differential channel a pair uses its odd-numbered terminal (TCA), read
on the same channel as in the table: the LTC2983 takes + on that channel and
− on the one below it.

r1 was drawn for Omega PCC-SMP-V-K miniature jacks. r2 has no socket for a
miniature plug: cut the plug off and wire the probe to the terminal, or use a
short lead of the same thermocouple type from an in-line socket. With no
plugs, nothing passes the front panel but the wires, below its face.

J2, a 3-pin header inside the board, brings out two spare LTC2983 inputs:
pin 1 GNDA (marked GND), pin 2 to CH19 through R1 (1k), pin 3 to CH20
through R2 (1k).

## Nano pin map

| Pin | Net | Purpose |
| --- | --- | --- |
| D2 | ESTOP | E-stop input, LOW = stop, through the buffer U8 |
| D3 | INT | bus pin 7 |
| D4 | SYNC | bus pin 8 |
| D5 | LED | WS2812B-4020 status LED (D1) data |
| D6 | LTC_INT | LTC2983 INTERRUPT (U2.37) |
| D9 | RESET | LTC2983 ~RESET (U2.42) through U7; R34 holds it low until firmware drives it |
| D10 | SS | LTC2983 ~CS (U2.41) through U6; R33 holds it high |
| D11 | MOSI | LTC2983 SDI (U2.40) through U5 |
| D12 | MISO | LTC2983 SDO (U2.39) |
| D13 | SCK | LTC2983 SCK (U2.38) through U4, 2 MHz at most |
| A4 | I2C_DAT | bus pin 4 |
| A5 | I2C_CLK | bus pin 3 |

D0, D1, D7, D8, A0-A3, A6 and A7 are not connected.

The buffers' inputs take 5 V whatever their supply, so a Nano powered over
USB with no +12 V does not drive the LTC2983 with +5VA off or low.
They also give the LTC2983 its input-high level, which is 0.5 V below its own
supply.

## Status

- Built: not yet built. The silkscreen title reads "BREAD Slice /
  Thermocouple Multiplexer / SLC_THMX / G3 r2 12-2026".
- Assembly: snap the JLC panel's rails off and sand the edge before soldering the
  hand parts; a break-off tab sits partly in front of D1. JLC places 102 parts, all on
  the top. The other 33 are soldered by hand: A1, D1, J1-J14, SW1-SW6 and U2 on
  the top, and the core's C1-C4, C7, L1, R35, R36 and U1, and C36, on the back. JLC has no
  stock of U2 (LTC2983CLX#PBF, 2026-12-23): buy it elsewhere and solder it by hand, an LQFP-48
  with 0.5 mm pitch. JLC places Q1-Q6, between the terminals; if you solder them
  yourself, do it before J3-J14.
  Before ordering SW1-SW6 (CTS 204-3ST), check the land and the pins against CTS's 204
  sheet or a real switch: neither has been done. The land is KiCad's own, with 8.61 mm
  between the rows.
- Tested: no bench records.

## Use

The 5 V buck starts at about 7.6 V on the bus (8.1 V at most) and stops at about 6.7 V (7.4 V at
most), so it stays off while only USB feeds the Slice. USB still puts about 4 V on the bus of an
unpowered Loaf: do not plug USB into a Slice there. Unplug it before you switch the Loaf off: other
Slices may lack this protection.

**Thermocouples only.** The inputs are not isolated: they share one ground, and
through it the Loaf's. Never fix a probe to anything live, and never connect 12
or 24 V: each wire meets a 6.8 V diode to ground before its 1 kΩ, and the diode
burns.

**In a tank, a grounded junction or a bare bead joins the water to the Loaf's ground,**
as the probes of AQPH, AQOR, AQEC and AQDO do. Current through the water then upsets
their readings. Use insulated junctions there, also where a switch
setting below allows a grounded tip.

**Do not use this board alone to protect a heater.** Shorted probe leads read the
terminal's temperature, with no fault. A reversed probe reads the wrong way.

Set each pair's DIP switch before fitting the board. The silkscreen marks the
three switches A, B and C and gives the two main settings; 1 is closed:

| A | B | C | Pair mode |
| --- | --- | --- | --- |
| 1 | 0 | 1 | two single-ended channels |
| 1 | 1 | 0 | one differential channel (TCA), its − side tied to GNDA through 1 kΩ |
| 0 | 1 | 0 | one differential channel (TCA), no tie: only for a probe grounded at its tip |
| 1 | 0 | 0 | one single-ended channel, TCA |
| 0 | 0 | 1 | one single-ended channel, TCB |
| 0 | 0 | 0 | pair disconnected |

0 1 1 and 1 1 1 are invalid: they join the two thermocouples.

The single-ended settings (1 0 1, 1 0 0 and 0 0 1) need insulated probes. They
read the + wire against GNDA, so any offset between a grounded probe's own
ground and GNDA adds to the reading: about 24 °C per mV for type K. For a
probe grounded at its tip use 0 1 0.

Use 1 1 0 for an insulated probe: with no tie its voltage is undefined, and
the LTC2983 measures only from 50 mV below GNDA to 0.3 V below +5VA. In the
0 1 0 setting the probe's own ground must stay inside that range.

Firmware: only a bench test sketch, a PlatformIO project in `firmware/`. It reads the six
cold junctions and the twelve terminals in turn, as single-ended type K, and prints each
temperature with its fault byte, for the steps of [docs/testing.md](docs/testing.md). It
has no calibration. It has not run on hardware.

**D2 is the stack's e-stop.** Never make it an output and never switch its pull-up on: U8 keeps
such a sketch from holding the other Slices at run, but this Slice would no longer see a stop.
Do not run example sketches that use pins 2 to 5: D3, D4 and D5 are INT, SYNC and the status LED.
([Slice firmware](https://github.com/feastorg/bread-infra/blob/main/spec/slice/firmware.md#e-stop-input))

For the LTC2983 (data sheet Rev. D):

- set each cold-junction channel as a single-ended diode with three readings,
  which cancels the resistance of the trace and the transistor. At 10/80 µA,
  two readings are off by about 0.4 °C per ohm;
- write an ideality factor of 1.003, the LTC2983's default, to start with, and
  each transistor's own after a one-point check (below);
- use 10 µA for the open-circuit check.

The data sheet and reference code links are in [`documentation/`](documentation/).

## Accuracy

Calculated, not measured. Type K at 500 °C with the LTC2983CLX (C grade, 0 to
70 °C), worst case added up. The data sheet's Table 1 is for the I grade. I use
it for the C grade too, whose reference may drift more per degree (20 against
15 ppm/°C) but over a shorter range: 900 ppm from 25 °C to its limit on both.

| Source | Uncalibrated | After a one-point check | Basis |
| --- | --- | --- | --- |
| LTC2983, type K: 0.12 % + 0.05 °C | ±0.65 °C | ±0.65 °C | data sheet |
| LTC2983, diode | ±0.25 °C | ±0.25 °C | data sheet |
| transistor's ideality factor | ±0.9 °C | 0 | 0.30 °C per 0.001 at 25 °C, for an assumed spread of ±0.003; no maker specifies it |
| sensor to the mean of a channel's two pins, type K wire | ±0.1 °C | ±0.1 °C | thermal model, below |
| input leakage, 1 nA through 2 kΩ | ±0.05 °C | ±0.05 °C | data sheet, 41 µV/°C |
| noise: ±0.08 °C type K, ±0.2 °C diode with three readings | ±0.28 °C | ±0.28 °C | data sheet; the diode with averaging on |
| **Total** | **±2.2 °C** | **±1.3 °C** | the probe's own tolerance comes on top |

- **One-point check:** with the board at a known, even temperature, set the
  ideality factor so that the diode channel reads it.
- **Terminals:** both wires end on the same copper alloy, so the terminal
  adds no error while its two pins and the sensor are at one temperature. The
  sensor sits 4.1 to 7.6 mm from the four pins, on a four-layer ground pour
  that joins the ground plane only through a 3 mm neck.
- **Gradient:** [`hardware/sim/cold_junction.py`](hardware/sim/cold_junction.py)
  solves a 2-D heat balance of the board as drawn. With 0.8 W on the board in
  still air, the mean of a channel's pins is within 0.05 °C of the sensor; with
  every second probe's wires in air 10 °C hotter, within 0.1 °C. That is for
  24 AWG type K wire. A copper leg (type T) carries about four times the heat,
  so expect about four times the error. The model stops at the pin: the step
  from the pin to the clamp, and a draught on the terminals, are not in it. It
  has not been checked on a board.

+5VA is 4.84 V nominal, 4.65 to 5.04 V over the regulator's ±2.5 % and 1 %
resistors, inside the LTC2983's 2.85 to 5.25 V and the buffers' 4.5 to 5.5 V.
