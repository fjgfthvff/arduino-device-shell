# Device Shell

A serial command-line interface for an Arduino Uno, built for Wokwi.
Type commands to control an LED and a servo and to read a potentiometer.

## Concepts shown
- Ring buffer (struct and pointers)
- Command table with function pointers
- Union with bit-fields for status flags
- Input validation, no dynamic memory

## Commands
`help`, `led on`, `led off`, `servo 90`, `read`, `status`

## Run
1. Create a new Arduino Uno project on wokwi.com.
2. Copy in `sketch.ino`, `diagram.json` and `libraries.txt`.
3. Start the simulation and type commands in the Serial Monitor.

Live demo: https://wokwi.com/projects/484258091798569985
