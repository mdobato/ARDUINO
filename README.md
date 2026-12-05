# Macrobox

## Overview

Macrobox is Arduino firmware for a motorized rail used in macro photography. It moves the camera or subject through a sequence of focus positions and triggers the camera shutter to capture a series of images.

The captured images are intended to be combined into a focus-stacked photograph using separate focus-stacking software. Macrobox controls the capture process; it does not perform the image stacking.

## Features

- Controls rail movement using a stepper motor.
- Triggers a compatible camera shutter.
- Provides an on-device menu for configuring capture parameters.

## Visual documentation

![Macrobox T](docs/images/macrobox-1.jpeg)

[View the complete graphical documentation](docs/project-documentation.md), including hardware, schematics, operation, and the focus-stacking result.

[Watch the automated motorized camera slider demo](docs/media/demo.mp4).

## Hardware and dependencies

- Arduino Nano with the ATmega328P and the old bootloader, as configured for this project.
- A motorized macro photography rail and a compatible camera shutter connection.
- The Arduino AVR core and the `LiquidCrystal_I2C` library.

## Build and upload

Open the repository in VS Code and use the Arduino extension to compile and upload `Macrobox/Macrobox.ino`. The board and sketch settings are in `.vscode/arduino.json`; set the serial port there to match your Arduino.

Install the Arduino AVR board package and the `LiquidCrystal_I2C` library before compiling.

## Tests

The CMake project under `Macrobox` builds the host-side photocalculation tests. From the repository root:

```sh
cmake -S Macrobox -B Macrobox/build
cmake --build Macrobox/build
ctest --test-dir Macrobox/build --output-on-failure
```

## Board schematic

The board design is included as a Fritzing project: [Placa_rail_macro.fzz](./Placa_rail_macro.fzz).

## Author

Miguel Moreno Dobato
