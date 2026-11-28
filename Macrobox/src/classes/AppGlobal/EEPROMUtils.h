#ifndef EEPROMUTILS_H
#define EEPROMUTILS_H

#include <stdint.h>

inline void EncodeUint16(uint8_t *lowByte, uint8_t *highByte,
                         uint16_t value)
{
    if (lowByte == 0 || highByte == 0)
        return;

    *lowByte = static_cast<uint8_t>(value & 0xFF);
    *highByte = static_cast<uint8_t>((value >> 8) & 0xFF);
}

inline uint16_t DecodeUint16(uint8_t lowByte, uint8_t highByte)
{
    return static_cast<uint16_t>(lowByte) |
           (static_cast<uint16_t>(highByte) << 8);
}

#endif
