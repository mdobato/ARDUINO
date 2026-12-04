#ifndef MACROBOX_CONFIG_H
#define MACROBOX_CONFIG_H

#include <Arduino.h>
#include <stdint.h>

namespace Config
{
    namespace Pins
    {
        constexpr uint8_t shutter = 6;
        constexpr uint8_t m0 = 10;
        constexpr uint8_t m1 = 9;
        constexpr uint8_t m2 = 8;
        constexpr uint8_t enable = 11;
        constexpr uint8_t step = 5;
        constexpr uint8_t dir = 4;
        constexpr uint8_t rcFront = 3;
        constexpr uint8_t rcBack = 12;
        constexpr uint8_t buttonLeft = A2;
        constexpr uint8_t buttonDown = A1;
        constexpr uint8_t buttonRight = A0;
    }

    namespace Timing
    {
        constexpr uint16_t keyDelay = 300;
        constexpr uint16_t stepperTimeout = 500;
        constexpr uint16_t processCancelTimeout = 3000;
        constexpr uint16_t screenTimeout = 30000;
        constexpr uint16_t keydownTimeout = 400;
    }

    namespace Communication
    {
        constexpr uint32_t serialBaudRate = 115200;
    }

    constexpr uint16_t milliseconds = 1000;
    constexpr uint16_t micronInStep = 40;
    constexpr uint8_t emptyEeprom = 255;
    constexpr uint8_t notEmptyEeprom = 0;
}

#endif
