# Thermocouple Multiplexer (THMX)

A BREAD Slice that reads up to twelve thermocouples with one LTC2983
multi-sensor temperature converter. The jacks come in six pairs; each pair
has its own cold-junction transistor on an isothermal ground pour between
its two jacks, and a DIP switch that sets the pair to two single-ended
channels or one differential channel. The LTC2983 runs from its own
analog 5 V rail (+5VA, a TPS7A4901 LDO from +12 V) and talks to the Nano
over SPI.

**Board:** L, 100 × 145 mm, 4 layers · **MCU:** Arduino Nano ·
**Generation:** G3 · details in [`slice.yaml`](slice.yaml)

**Site:** [schematic, board renders, fab outputs and case](https://feastorg.github.io/hardware/Slice_THMX/)

## Connections

Twelve Omega PCC-SMP-V-K miniature thermocouple jacks, numbered on the
silkscreen as "Thermocouple 1" to "Thermocouple 12". Each pair shares a
cold-junction transistor and a three-way DIP switch.

| Ref | Label on the board | Pair (DIP switch) | Edge |
| --- | --- | --- | --- |
| J3 | Thermocouple 1 | SW1 | front |
| J9 | Thermocouple 2 | SW1 | front |
| J4 | Thermocouple 3 | SW2 | front |
| J10 | Thermocouple 4 | SW2 | front |
| J5 | Thermocouple 5 | SW3 | front |
| J11 | Thermocouple 6 | SW3 | front |
| J6 | Thermocouple 7 | SW4 | front |
| J12 | Thermocouple 8 | SW4 | front |
| J7 | Thermocouple 9 | SW5 | +A (case wall) |
| J13 | Thermocouple 10 | SW5 | +A (case wall) |
| J8 | Thermocouple 11 | SW6 | +A (case wall) |
| J14 | Thermocouple 12 | SW6 | +A (case wall) |

J7, J8, J13 and J14 face the +A edge, where the case has a wall: they are
bench-only, usable with the case open, until G3 r2 moves them
([#6](https://github.com/feastorg/Slice_THMX/issues/6)).

J2, a 3-pin header inside the board with no silkscreen label, brings out
two spare LTC2983 inputs: pin 1 GNDA, pin 2 to CH19 through R1 (1k), pin 3
to CH20 through R2 (1k).

## Nano pin map

| Pin | Net | Purpose |
| --- | --- | --- |
| D2 | ESTOP | E-stop input, LOW = stop; bus pin 6 through R30 (1k), R29 (100k) to GND on the Nano side |
| D3 | INT | bus pin 7 |
| D4 | SYNC | bus pin 8 |
| D5 | LED | WS2812B-4020 status LED (D1) data |
| D6 | LTC_INT | LTC2983 INTERRUPT (U2.37) |
| D9 | RESET | LTC2983 ~RESET (U2.42) |
| D10 | SS | LTC2983 ~CS (U2.41) |
| D11 | MOSI | LTC2983 SDI (U2.40) |
| D12 | MISO | LTC2983 SDO (U2.39) |
| D13 | SCK | LTC2983 SCK (U2.38) |
| A4 | I2C_DAT | bus pin 4 |
| A5 | I2C_CLK | bus pin 3 |

D0, D1, D7, D8, A0-A3, A6 and A7 are not connected.

## Status

- Built: not yet built. The silkscreen title reads "BREAD Slice /
  Thermocouple Multiplexer / SLC_THMX / G3 r1 12-2026".
- Tested: no bench records.
- Known issues:
  [#2](https://github.com/feastorg/Slice_THMX/issues/2) (outline and holes
  drift from the L format; declared as exceptions in `slice.yaml`),
  [#6](https://github.com/feastorg/Slice_THMX/issues/6) (move all twelve
  jacks to the front edge).

## Use

Set each pair's DIP switch before fitting the board. The silkscreen beside
each switch gives the two main settings (1 0 1 = 2SE, 0 1 0 = 1DE); the
schematic's table, with switches A, B, C in order, gives them all:

| A | B | C | Pair mode |
| --- | --- | --- | --- |
| 1 | 0 | 1 | two single-ended channels |
| 0 | 1 | 0 | one differential channel |
| 1 | 0 | 0 | one single-ended channel, the odd-numbered jack (TCA) |
| 0 | 0 | 1 | one single-ended channel, the even-numbered jack (TCB) |
| 0 | 0 | 0 | pair disconnected |

The schematic marks every other setting (0 1 1, 1 1 0, 1 1 1) invalid.

Firmware: none yet (`firmware/` is a placeholder). It must read the e-stop
(D2) with no internal pull-up, as
[Slice firmware](https://github.com/feastorg/bread-infra/blob/main/spec/slice/firmware.md#e-stop-input)
requires of a G3 board. The LTC2983 datasheet and reference code links are
in [`documentation/`](documentation/).
