---
title: "Testing Instructions"
description: "First power-up and first checks for the thermocouple multiplexer."
---

# Testing

The board is not built, so nothing has been measured. Values marked "calculated" are mine. Steps 3 and 6 to
11 use the **test sketch** in `firmware/`. It reads the LTC2983 (U2) and prints one line for each cold
junction and each terminal. How to load it, and its lines, are in [Test sketch](#test-sketch).

- **You need:** a bench supply with a current limit, a multimeter, an oscilloscope, a short copper wire, ice
  water, and a Loaf with an
  [e-stop chain](https://github.com/feastorg/Loaf_x004/blob/main/docs/controller-wiring/index.md#e-stop).
  The chain's 5 V comes from a Pi, a USB charger or the second bench supply, minus to the Loaf's GND. For
  steps 10 and 11: a type K probe with an insulated junction. A cheap one will do.
- **Nothing on the board gets hot or moves:** it has no outputs. What you can destroy is the board, with a
  reversed supply, or with 12 V on a terminal: each wire meets a 6.8 V diode, and the diode burns.
- **"Switch on"** means: the Loaf's 12 V, then USB. **"Switch off"** means: USB out, the 12 V off, then wait
  until C37, its upper end, reads below 1 V.
- **If something smokes or gets hot: the 12 V first, at the supply's output switch, then USB.**

## Before power

1. The Nano is not on the board: fit it in a socket, or solder it in after step 4. Look at the board:
   - U1's pin 1, at the `*` on the back, is wetted to its pad: with that joint open, +5V can rise far above
     5 V. U1 and the parts around it are soldered by hand: compare each with the drawing.
   - U2, soldered by hand: its pin 1 dot is at the corner nearest C10 and the white triangle. No bridges
     between its 48 pins, under a magnifier.
   - The wire openings of J3 to J14 face the board edge. SW1 to SW6 are set to 1 0 1 (A closed, B open, C
     closed): two single-ended channels in each pair.
2. Measure resistance, the red lead on the first point. +5V is the Nano's 5V hole (right row, fourth from
   the top), and GND the second hole of that row. +5VA is the upper end of C17, and GNDA its lower end.
   - J1 pin 2 (12V) to pin 1 (GND), +5V to GND, +5VA to GNDA: all climb while the capacitors charge, and end
     well above 100 Ω. Near 0 is a short: find it before any power.
   - U1 pin 1 to +5V: below 1 Ω. If not: solder it again. A probe can hide an open joint.
   - The − of each terminal, 1 to 12, to GNDA: 0.95 to 1.05 kΩ. The + of each: not near 0. If the − of an
     odd terminal is open: switch A of its pair. If one is near 0: look for a bridge or a shorted diode
     there.
3. Plug the Nano, still off the board, into USB, load the test sketch and open the monitor. It prints a line
   about once a second, such as `status 00`. What stands in it means nothing yet, as U2 is not connected. If
   it prints nothing: do not fit this Nano. Either way close the monitor and unplug USB.

## First power

4. Lay the board on something that does not conduct. Nothing on J2 to J14, and not in the Loaf. Bench supply
   at 12 V, limit 0.1 A, output off: plus to J1 pin 2 or 9 (12V), minus to pin 1, 5 or 10 (GND). Pin 1 is
   the top one, by the gear logo. Pin 3, beside pin 2, is the bus clock: 12 V must not touch it. **Check the
   polarity twice: nothing protects this board from a reversed supply.**
   - Output on. It shows less than 30 mA (calculated), +5V reads 4.9 to 5.1 V, and +5VA reads 4.65 to
     5.04 V.
   - +5V from 5.1 to 5.3 V: write it down and go on. U1's sheet gives no limit for so small a load. Anything
     else: output off, back to step 1. A wrong +5VA: check U3, R7 and R8.
   - Either way output off, and take the leads off J1.

## USB and 12 V together

5. Fit the Nano, USB at the edge with D1: turned round, it puts +5V on a wrong pin. Loaf off, no other Slice
   in it, the slot guide on: seat the board. Connect the e-stop chain, and switch its 5 V on.
   - Oscilloscope tip on +5V, the upper end of C37, its ground on GND, the lower end. That ground is
     earthed: never put it on +5V or 12 V.
   - Loaf supply 12 V, 0.5 A limit, plug centre positive (measure). **This once** USB in first, then 12 V.
   - The peak on +5V stays under 5.5 V. If not: 12 V off, USB out, and do not go on. Either way switch off
     and take the oscilloscope off.

## Functions

6. The stop released, nothing on J3 to J14. Switch on and open the monitor. D1 is blue for a second, then
   green. The sketch prints `status 40`: U2 has started and answers. Then the readings come, `Q1` to
   `terminal 12`, about 5 s for a round, with `D6:1` in every line.
   - Another status, again and again, such as `00`, `FF` or `80`, or lines with `timeout`: check +5VA, U4 to
     U7 and U2's joints. `D6:0`: check U2's pin 37.
   - No `status` line, but readings: the monitor opened too late. Press the Nano's reset button.
7. The six cold junctions, `Q1` to `Q6`, all have `fault:01`, within 15 °C of the room and within 3 °C of
   each other. One with another fault byte: check its transistor, Q1 to Q6 for terminals 1 and 2 up to
   11 and 12. All twelve terminals show an open thermocouple: the first digit of the fault byte is 8 or
   more, and the reading is −999.
8. Join + and − of terminal 1 with the copper wire. Terminal 1 alone shows a temperature within 1 °C of its
   cold junction, with `fault:01`, in the next round. The others stay open. Then the same on terminals 2 to
   12, one at a time. If another terminal answers: check first that switch B of its pair is open. If it is,
   do not use the board, and open an issue. If none does: check switch C for an even terminal, and the 1 kΩ
   and U2's pin for that channel. Take the wire off again.

## E-stop

9. The right end of R37 (D2) to GND reads above 4 V with the stop released, and below 0.5 V with it pressed.
   The lines go on. The board has no outputs, so a stop only shows: D1 is red while the stop is pressed and
   green when it is released. If D2 does not follow: check U8 and R30.

## At its limits

10. Switch off. The probe on terminal 1, its plus on + (the lower screw), its minus on −. Switch on, and
    warm the tip in your hand: the reading rises. If it falls, swap the two wires. Then the tip in stirred
    ice water: −5 to 5 °C, and in boiling water at sea level: 95 to 105 °C (calculated, for a probe of
    ±2.5 °C). −999 means a broken wire or a loose screw. A reading that stays at the room's temperature
    means a short in the probe or its cable. Else try another probe, then another terminal. Boiling water
    scalds. Keep it below and away from the board, and let the probe's cable hang lower than the terminal.
11. Switch off, and put the Slice in the closed case. After 30 minutes switched on, read the probe in ice
    water on each terminal in turn (take only the front panel off to move the probe), and write the twelve
    values down: −5 to 5 °C each. Outside it: around 50 °C means swapped wires, the temperature of the room
    a short in the cable. If both terminals of a pair are off by the same amount, it is their transistor:
    the one-point check in the [README](../README.md#accuracy) corrects it. Else check that terminal. Then
    switch off and take the probe off.

**A board that passes this page is still not ready for a real measurement: the test sketch is all the
firmware there is.** Do not use it alone to protect a heater either: a shorted probe reads the terminal's
temperature, with no fault. Also not tested: the differential settings of the switches, probes grounded at
the tip, CH19 and CH20 on J2, INT, SYNC and the bus, and D6 stuck at 1: the sketch waits for the status, not
for D6.

## Test sketch

It is in `firmware/`. Load it with the Nano on the desk, from the repo's root: `pio run -d firmware -t upload`,
then `pio device monitor -d firmware`, 115200 baud. It takes no commands. On the board it prints the status
once, then a line about four times a second:

```text
status 40
Q1 CH3 D6:1 fault:01 22.50 C
terminal 1 CH2 D6:1 fault:81 -999.00 C
terminal 2 CH1 D6:1 fault:01 22.61 C
```

- On the desk the inputs are open, so any values are right there: only the lines have to come. Opening the
  monitor usually resets the Nano, and U2 with it.
- D1 is blue for a second after a reset, then red while the stop is pressed or its lead is off, else green.
- `status` is U2's address 000h, read 0.3 s after its reset ends. Until it is `40` the sketch reads nothing
  else and prints it once a second.
- `Q1` to `Q6` are the cold junctions, each followed by its two terminals. `CH` is U2's channel, as in the
  [README](../README.md#connections). `D6` is U2's INTERRUPT, 1 when a reading is finished.
- `fault` is the first byte of the result: `01` is good, and a first digit of 8 or more is an open sensor.
  The sheet does not say whether the second digit is then 0 or 1, so either is right.
  The temperature is one reading. `no result` means that U2 gave neither a fault nor a valid reading.
- `timeout` means that a reading did not end within 1 s. It takes 0.25 s. The sketch then resets U2, sets it
  up again and goes on with the next line, so it also recovers when +5VA was away. `status 40` then comes
  again.
- Every terminal is set as type K, single-ended, with the open-circuit check at 10 µA. The cold junctions are
  set as diodes with three readings, averaging, 10 µA and an ideality of 1.003.
- It switches nothing but U2's reset and chip select, and keeps D2, D3 and D4 as inputs with no pull-up. It
  has not run on a board.

## Results

Write the values here, then make a
[bench record](https://github.com/feastorg/bread-infra/blob/main/spec/slice/bench-records.md) with the
board's stamp, the instruments and the sketch's commit.

| What (step first) | Expected | Read | Date |
| --- | --- | --- | --- |
| 2: 12V, +5V and +5VA to GND or GNDA | well above 100 Ω | | |
| 2: the − of terminals 1 to 12 to GNDA | 0.95 to 1.05 kΩ | | |
| 4: supply current | below 30 mA | | |
| 4: +5V / +5VA | 4.9 to 5.1 V (5.3 V at most) / 4.65 to 5.04 V | | |
| 5: peak on +5V | under 5.5 V | | |
| 7: the six cold junctions, and the room | within 3 °C of each other, 15 °C of the room | | |
| 8: terminals 1 to 12, each less its cold junction | within 1 °C | | |
| 9: D2, released / pressed | above 4 V / below 0.5 V | | |
| 10: ice water / boiling water | −5 to 5 °C / 95 to 105 °C | | |
| 11: ice water, terminals 1 to 12 | −5 to 5 °C | | |
| 3 and 6: as written | yes | | |
