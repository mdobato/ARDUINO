#ifndef APPGLOBAL_H
#define APPGLOBAL_H

#include <stdint.h>

#define COMPILATION_VERSION "1.0.0"
#define APP_NAME "Macrobox T v1"

typedef struct
{
    const char *Name;
    float CoC;
} Sensor_type;

const Sensor_type sensors[4] =
{
    {"FF", 0.03f},
    {"APS-H", 0.022f},
    {"APS-C", 0.02f},
    {"3/4", 0.015f}
};

const char *const NF[] =
{
    "1.0", "1.1", "1.2", "1.4", "1.6", "1.8", "2", "2.2",
    "2.5", "2.8", "3.2", "3.5", "4", "4.5", "5.0", "5.6",
    "6.3", "7.1", "8", "9", "10", "11", "13", "14", "16",
    "18", "20", "22"
};

const uint16_t SHUTTER_SPEED[] =
{
    1, 2, 4, 5, 6, 8, 10, 13, 15, 20, 25, 30, 40, 50, 60, 80,
    100, 125, 160, 200, 250, 320, 400, 500, 640, 800, 1000, 1250
};

constexpr uint8_t SHUTTER_SPEED_COUNT =
    sizeof(SHUTTER_SPEED) / sizeof(SHUTTER_SPEED[0]);
constexpr uint16_t MILLISECONDS_PER_SECOND = 1000;

inline uint32_t GetShutterExposureMilliseconds(uint8_t index)
{
    if (index >= SHUTTER_SPEED_COUNT)
        return 0;

    uint16_t shutterSpeed = SHUTTER_SPEED[index];
    return (MILLISECONDS_PER_SECOND + shutterSpeed - 1) / shutterSpeed;
}

struct ParamValues
{
    uint16_t nPhotos = 100;
    uint16_t nPhotosInc = 1;
    uint16_t nPhotosMin = 1;
    uint16_t nPhotosMax = 10000;
    uint16_t nPhotosCounter = nPhotos;
    uint8_t nPhotosDirMem = 1;

    uint8_t distance = 0;
    uint8_t distanceInc = 1;
    uint8_t distanceMin = 0;
    uint8_t distanceMax = 50;
    uint8_t distanceDirMem = 3;

    uint16_t interval = 1000;
    uint16_t intervalInc = 100;
    uint16_t intervalMin = 500;
    uint16_t intervalMax = 10000;
    uint8_t intervalDirMem = 5;

    uint8_t MLU = 0;
    uint8_t MLUInc = 1;
    uint8_t MLUMin = 0;
    uint8_t MLUMax = 1;
    uint8_t MLUDirMem = 7;

    uint8_t nf = 7;
    uint8_t nfInc = 1;
    uint8_t nfMin = 0;
    uint8_t nfMax = 27;
    uint8_t nfDirMem = 9;

    uint8_t sensor = 0;
    uint8_t sensorInc = 1;
    uint8_t sensorMin = 0;
    uint8_t sensorMax = 3;
    uint8_t sensorDirMem = 11;

    uint8_t magnification = 10;
    uint8_t magnificationInc = 1;
    uint8_t magnificationMin = 10;
    uint8_t magnificationMax = 200;
    uint8_t magnificationDirMem = 13;

    uint8_t shutterSpeed = 1;
    uint8_t shutterSpeedInc = 1;
    uint8_t shutterSpeedMin = 0;
    uint8_t shutterSpeedMax = 27;
    uint8_t shutterSpeedDirMem = 15;
};

#endif