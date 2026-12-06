# Slice_THMX: Thermocouple Multiplexer

A BREAD Slice that reads up to twelve thermocouples, in six pairs, with an
LTC2983. Each pair has its own cold-junction transistor between its two jacks.

## Nano pin map

| Nano pin | Net | Connects to |
| --- | --- | --- |
| D2 | ESTOP | bus pin 6, with R29 (100k) to GND |
| D3 | INT | bus pin 7 |
| D4 | SYNC | bus pin 8 |
| D5 | LED | D1 (WS2812B-4020) DIN |
| D6 | LTC_INT | LTC2983 INTERRUPT (U2.37) |
| D9 | RESET | LTC2983 ~RESET (U2.42) |
| D10 | SS | LTC2983 ~CS (U2.41) |
| D11 | MOSI | LTC2983 SDI (U2.40) |
| D12 | MISO | LTC2983 SDO (U2.39) |
| D13 | SCK | LTC2983 SCK (U2.38) |
| A4 | I2C_DAT | bus pin 4 |
| A5 | I2C_CLK | bus pin 3 |

D0, D1, D7, D8, A0-A3, A6 and A7 are not connected.

## Usage

[Explain how to use the project. Include examples and screenshots if applicable.]

## Documentation

Please refer to the [docs](/docs) for more info.

---

<div align="center">
  <p>
    <img src="https://img.shields.io/badge/Developed_by-UWO--FAST--et--al-orange" alt="Developed by UWO-FAST et al.">
    <img src="https://img.shields.io/badge/Powered_by-Open_Source-blue" alt="Powered by Open Source">
  </p>
</div>