#line 1 "D:\\ARDUINO\\Macrobox\\src\\classes\\ScreenMenu\\ScreenMenu.h"
#ifndef SCREENMENU_H
#define SCREENMENU_H

#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include "..\AppGlobal\AppGlobal.h"

#define SCR_ADDR 0x27
#define SCR_ROWS 2
#define SCR_COLS 16

#define FULL_REFRESH true

enum ScreenView : uint8_t
{
    MIN = 0,
    START = 1,
    CONFIG_NUM_PHOTOS = 2,
    CONFIG_DISTANCE = 3,
    CONFIG_INTERVAL = 4,
    CONFIG_NF = 5,
    CONFIG_SHUTTER_SPEED = 6,
    CONFIG_SENSOR_SIZE = 7,
    CONFIG_MAGNIFICATION = 8,
    CONFIG_MIRROR_LOCK_UP = 9,
    MOVE_CARRIAGE = 10,
    FOCUS = 11,
    FACTORY_RESET = 12,
    VERSION = 13,
    MAX = 14,

    RUNNING = 101,
    ABORT = 102,
    END = 103,
    EOC_ERROR = 104,
    CARRIAGE_ERROR = 105
};

enum ScreenMode : uint8_t
{
    VIEW,
    EDIT,
    RUN,
    ERROR
};

class ScreenMenu
{

private:

    LiquidCrystal_I2C *lcd;
    ScreenMode mode;
    ScreenView view;
    uint8_t backLightStatus;

    ParamValues *pValues;

    void LCDprintValue(unsigned int value);
    void LCDprintValue(String value);

    void start();
    void running(bool fullRefresh = false);
    void abort();
    void ending();
    void end();
    void configNumPhotos();
    void configDistance();
    void configInterval();
    void configNF();
    void configShutterSpeed();
    void configSensorSize();
    void configMagnification();
    void configMLU();
    void configDistCarriage();
    void configFocus();
    void factoryReset();
    void displayVersion();
    void error001();
    void error002();

public:
    // Constructor
    ScreenMenu(ParamValues *pValues);

    ScreenMode GetMode();
    ScreenView GetView();

    void SetStartViewMode();
    void SetAbortRunMode();
    void SetCarriageErrorMode();
    void SetEOCErrorMode();
    void SetViewMode();
    void SetEditMode();
    void SetAbortView();
    void SetRunningRunMode();
    void SetEndingView();
    void SetEndedView();
    void SetRunningView();

    void Refresh();

    void RefreshRunningView();

    void Blink();

    void NoBlink();

    void MoveLeft();

    void MoveRight();

    bool WakeUp();

    void SetBacklight();

    void SetNoBacklight();

    bool IsBackLightOn();
    bool IsEditable();
    bool IsStartView();
    bool IsSlideMode();
    bool IsMovingCarriage();
    bool IsFocussing();
    bool IsViewMode();
    bool IsEditMode();
    bool IsRunMode();
    bool IsErrorMode();
    bool IsConfigNunPhotos();
    bool IsVersion();

    // En modo trabajo, y no está detenido
    bool IsRunning();
    bool IsAbortedView();
    bool IsFactoryReset();
    bool IsEnded();

};

#endif