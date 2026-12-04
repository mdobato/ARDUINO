#include <Arduino.h>
#line 1 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
/*
    ©2021 - Macrobox T
    Autor: Miguel Moreno Dobato
    Versión: 1
    Descripción: implementación de software para Macrobox T (Tiny)
    
    <Macrobox_T> Controlador-carril para foto macrografía y micrografía </Macrobox_T>
*/

#include <LiquidCrystal_I2C.h>
#include <EEPROM.h>

#define COMPILATION_VERSION "1.0.0" // Major Version . Minor Version . Build version

#define LCD_COLS 16
#define LCD_ROWS 2
#define MICRON_IN_STEP 40 // micras X paso (200 pasos = 8mm)
#define SHUTTER_DELAY 100
#define STEPPER_DELAY 700
#define KEY_DELAY 300
#define DOF_SAFE_REDUCTION 75 // reducción por seguridad al cálculo del DoF real
#define EMPTY_EPROM 255
#define NOT_EMPTY_EPROM 0
#define MILLISECONDS 1000

// PINES
#define PIN_SHUTTER 6
#define PIN_M0 10
#define PIN_M1 9
#define PIN_M2 8
#define PIN_EN 11
#define PIN_STEP 5
#define PIN_DIR 4
#define PIN_RC_FRONT 3
#define PIN_RC_BACK 12

LiquidCrystal_I2C lcd(0x27, 16, 2);

enum Button : int8_t
{
    NO_PUSH = -1,
    PUSH_LEFT = A2,
    PUSH_DOWN = A1,
    PUSH_RIGHT = A0
};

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

enum Direction : uint8_t
{
    FRONT,
    BACK
};

enum PhotoSequence : uint8_t
{
    PREPARE = 0,
    TAKE = 1,
    WAIT = 2
};

struct PhotoPhase
{
    PhotoSequence PSec = PREPARE;
    void Next()
    {
        if (PSec == WAIT)
            PSec = PREPARE;
        else
            PSec = (PhotoSequence)((uint8_t)PSec + 1);
    }
    void Restart()
    {
        PSec = PREPARE;
    }
};

struct MenuMode
{
    ScreenMode mode;
    ScreenView curScr;
};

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

typedef struct
{
    const char* Name;
    float CoC;
} Sensor_type;

const Sensor_type sensors[4] =
{
        {"FF", 0.03f},
        {"APS-H", 0.022f},
        {"APS-C", 0.02f},
        {"3/4", 0.015f}
};

const char *NF[] = {"1.0", "1.1", "1.2", "1.4", "1.6", "1.8", "2", "2.2", "2.5", "2.8", "3.2", "3.5", "4", "4.5", "5.0", "5.6", "6.3", "7.1", "8", "9", "10", "11", "13", "14", "16", "18", "20", "22"};
const uint16_t SHUTTER_SPEED[] = {1, 2, 4, 5, 6, 8, 10, 13, 15, 20, 25, 30, 40, 50, 60, 80, 100, 125, 160, 200, 250, 320, 400, 500, 640, 800, 1000, 1250};

const uint16_t STEPPER_TIMEOUT = 500;        // milisegundos sin desplazar el carro
const uint16_t PRC_CANCEL_TIMEOUT = 3000;    // milisegundos sin confirmar cancelación
const uint16_t SCR_TIMEOUT = 30000;          // milisegundos inactiva la pantalla
const uint16_t KEYDOWN_TIMEOUT = 400;        // milisegundos de pulsado continuo de la tecla
unsigned long lastMillis = 0;                // guardar tiempo del evento (intervalo entre disparos)
unsigned long lastMillisAbort = 0;           // guardar tiempo pregunta abortar proceso
unsigned long lastMillisInactive = 0;        // tiempo desde la última vez que se pulsó un botón
unsigned long lastMillisStepperInactive = 0; // tiempo desde la última vez que estuvo activo el motor
unsigned long lastMillisKeydownInactive = 0; // tiempo desde la última vez que se pulsó una tecla
uint8_t decDelayKeydown = 1;                 // Decremento del delay de la pulsación de tecla

bool moveCarriage(Direction dir, uint16_t speed = 1u); // func. prototipo - default parameter speed
ParamValues pValues;
MenuMode curMode;
uint8_t backLightStatus = HIGH;
Button pushButton = NO_PUSH;
PhotoPhase phFhase;
uint16_t movSpeed;

/**
 *  Arduino setup() method 
 */
#line 199 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void setup();
#line 232 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void loop();
#line 290 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void delayBySrc(Button pushButton);
#line 323 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void setCommand(Button button);
#line 436 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void startApp();
#line 449 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
bool wakeUp();
#line 462 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void endProcess();
#line 471 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void scrMoveLeft();
#line 478 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void scrMoveRight();
#line 485 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void checkTimeouts();
#line 525 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
Button readButtons();
#line 536 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void refreshScreen();
#line 597 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void incParamValue();
#line 648 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void decParamValue();
#line 695 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void delayByContinuousKeydown();
#line 708 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void loadParamValues();
#line 753 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void saveParamValues();
#line 800 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void preparePhoto();
#line 818 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void upMirror();
#line 825 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void takePhoto();
#line 833 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
bool canMoveCarriage(Direction dir);
#line 838 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
bool hasCarriageError();
#line 843 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
bool moveCarriageOnWorking();
#line 852 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void returnCarriagePosition();
#line 898 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
bool moveCarriage(Direction dir, uint16_t speed);
#line 939 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void stepperOff();
#line 947 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void stepperOn();
#line 957 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void setNumPhotos(double DoF);
#line 969 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void setSpeedByDoF(double DoF);
#line 978 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
double _getDoF();
#line 992 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void _start();
#line 1001 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void _running();
#line 1015 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void _end();
#line 1024 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void _ending();
#line 1036 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void _Error001();
#line 1045 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void _Error002();
#line 1054 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void _abort();
#line 1064 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void _configNumPhotos();
#line 1080 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void _configDistance();
#line 1096 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void _configInterval();
#line 1109 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void _configDistCarriage();
#line 1121 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void _configMLU();
#line 1134 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void _configNF();
#line 1149 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void _configShutterSpeed();
#line 1165 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void _configSensorSize();
#line 1178 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void _configMagnification();
#line 1193 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void _configFocus();
#line 1205 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void _factoryReset();
#line 1221 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void _displayVersion();
#line 1234 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void _LCDprintValue(unsigned int value);
#line 1242 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void _LCDprintValue(String value);
#line 1250 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void _setMaxPrecission();
#line 1254 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void _setMinPrecission();
#line 1261 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void _setPrecission(uint8_t precission);
#line 1304 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void _EEPROMWriteInt(int p_address, unsigned int p_value);
#line 1313 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
unsigned int _EEPROMReadInt(int p_address);
#line 1321 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
unsigned int _EEPROMReadByte(int p_address);
#line 1327 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void _EEPROMWriteByte(int p_address, uint8_t p_value);
#line 199 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void setup()
{
    Serial.begin(115200);

    lcd.init();
    lcd.backlight();

    // Teclado
    pinMode(PUSH_LEFT, INPUT);  // Tecla Izq.
    pinMode(PUSH_DOWN, INPUT);  // Tecla Enter
    pinMode(PUSH_RIGHT, INPUT); // Tecla Dcha.

    // Final de carrera del carril
    pinMode(PIN_RC_FRONT, INPUT); // Final carrera frontal
    pinMode(PIN_RC_BACK, INPUT);  // Final carrera trasero

    // Cámara
    pinMode(PIN_SHUTTER, OUTPUT); // Disparador cámara

    // Driver DRV8825
    pinMode(PIN_M0, OUTPUT);   // Pin de configuración de micropaso
    pinMode(PIN_M1, OUTPUT);   // Pin de configuración de micropaso
    pinMode(PIN_M2, OUTPUT);   // Pin de configuración de micropaso
    pinMode(PIN_EN, OUTPUT);   // Habilitar/deshabilitar motor
    pinMode(PIN_DIR, OUTPUT);  // Motor paso a paso - Direccion
    pinMode(PIN_STEP, OUTPUT); // Motor paso a paso - Pulsos

    startApp();
}

/**
 *  Arduino loop() method 
 */
void loop()
{
    pushButton = readButtons();
    if (pushButton != NO_PUSH)
    {
        // Primera pulsación es pasar a la actividad (nada más)
        if (!wakeUp())
        {
            setCommand(pushButton);
            refreshScreen();
        }
        delayBySrc(pushButton);
    }

    checkTimeouts();

    // En modo trabajo, y no está detenido
    if (curMode.mode == RUN && curMode.curScr != END)
    {
        // Preparar todo antes de disparar la foto
        if (phFhase.PSec == PREPARE)
        {
            preparePhoto();
            lastMillis = millis();
            Serial.print(F("prePhoto millis()"));
            Serial.println(lastMillis);
            phFhase.Next();
        }

        // Esperar el intervalo de tiempo definido por el usuario antes de disparar
        if ((phFhase.PSec == TAKE) && ((millis() - lastMillis) > pValues.interval))
        {
            Serial.print(F("takePhoto millis()"));
            Serial.println(millis());
            takePhoto();
            pValues.nPhotosCounter--;
            Serial.println(pValues.nPhotosCounter);

            if (pValues.nPhotosCounter == 0)
            {
                endProcess();
            }
            refreshScreen();
            phFhase.Next();
        }

        // Aplicar la espera en función de la velocidad de obturación de la captura
        if ((phFhase.PSec == WAIT) && ((millis() - (lastMillis + long(MILLISECONDS / SHUTTER_SPEED[pValues.shutterSpeed]))) > pValues.interval))
        {
            // preparar el sistema para la siguiente captura
            Serial.print(F("waitPhoto millis()"));
            Serial.println(millis());
            phFhase.Next();
        }
    }
}

// Variar la velocidad de pulsación para algunas teclas según pantalla/modo
void delayBySrc(Button pushButton)
{
    switch (curMode.curScr)
    {
    case START:
    case RUNNING:
    case ABORT:
    case END:
    case CONFIG_NUM_PHOTOS:
    case CONFIG_DISTANCE:
    case CONFIG_INTERVAL:
    case CONFIG_NF:
    case CONFIG_SHUTTER_SPEED:
    case CONFIG_SENSOR_SIZE:
    case CONFIG_MAGNIFICATION:
    case CONFIG_MIRROR_LOCK_UP:
    case EOC_ERROR:
    case CARRIAGE_ERROR:
    case FACTORY_RESET:
    case VERSION:
        delayByContinuousKeydown();
        break;

    case MOVE_CARRIAGE:
    case FOCUS:
        if (curMode.mode != EDIT || (curMode.mode == EDIT && pushButton == PUSH_DOWN))
        {
            delay(KEY_DELAY);
        }
        break;
    }
}

void setCommand(Button button)
{
    switch (button)
    {
    case PUSH_LEFT:
        if (curMode.mode == VIEW)
        {
            scrMoveLeft();
        }
        else if (curMode.mode == EDIT)
        {
            lastMillisKeydownInactive = millis();
            decParamValue();
            if (curMode.curScr == FACTORY_RESET)
            {
                curMode.mode = VIEW;
                lcd.noBlink();
            }
        }
        break;

    case PUSH_RIGHT:
        if (curMode.mode == VIEW)
        {
            scrMoveRight();
        }
        else if (curMode.mode == EDIT)
        {
            lastMillisKeydownInactive = millis();
            incParamValue();
            if (curMode.curScr == FACTORY_RESET)
            {
                curMode.mode = VIEW;
                lcd.noBlink();
            }
        }
        break;

    case PUSH_DOWN:
        switch (curMode.mode)
        {
        case ERROR:
            curMode.mode = RUN;
            curMode.curScr = ABORT;
            endProcess();
            break;

        case EDIT:
            curMode.mode = VIEW;
            lcd.noBlink();
            saveParamValues();
            if (curMode.curScr == MOVE_CARRIAGE || curMode.curScr == FOCUS)
            {
                stepperOff();
            }
            break;

        case VIEW:
            if (curMode.curScr == START)
            {
                if (hasCarriageError())
                {
                    curMode.mode = ERROR;
                    curMode.curScr = CARRIAGE_ERROR;
                }
                else
                {
                    curMode.mode = RUN;
                    curMode.curScr = RUNNING;
                    double DoF = _getDoF();
                    _setMaxPrecission();
                    setSpeedByDoF(DoF);
                    // Distancia tiene prioridad frente a nº de fotos configuradas
                    if (pValues.distance != 0)
                    {
                        setNumPhotos(DoF);
                    }
                    phFhase.Restart();
                }
            }
            else if (((curMode.curScr != CONFIG_NUM_PHOTOS) || (curMode.curScr == CONFIG_NUM_PHOTOS && pValues.distance == 0)) // si se ha configurado distancia, no se puede editar número de fotos
                     && curMode.curScr != VERSION)
            {
                curMode.mode = EDIT;
                lcd.blink();
            }
            break;

        case RUN:
            if (curMode.curScr == RUNNING)
            {
                lastMillisAbort = millis();
                curMode.curScr = ABORT;
                Serial.println(F("Abortar proceso?"));
            }
            else if (curMode.curScr == ABORT)
            {
                endProcess();
                Serial.println(F("Proceso abortado!"));
            }
            else if (curMode.curScr == END)
            {
                curMode.curScr = START;
                curMode.mode = VIEW;
                pValues.nPhotosCounter = pValues.nPhotos;
            }
            break;
        }
        break;
    }
}

// Inicio de la aplicación
void startApp()
{
    Serial.println(F("Inicio de la aplicación"));

    curMode.curScr = START;
    curMode.mode = VIEW;
    stepperOff();
    loadParamValues();
    wakeUp();
    refreshScreen();
}

//
bool wakeUp()
{
    lastMillisInactive = millis(); // ocurrencia última pulsación
    if (backLightStatus == LOW)
    {
        backLightStatus = HIGH;
        Serial.println(F("Retroiluminación del display activada"));
        lcd.backlight();
        return true;
    }
    return false;
}

void endProcess()
{
    lastMillisAbort = 0;
    _ending();
    returnCarriagePosition();
    stepperOff();
    curMode.curScr = END;
}

void scrMoveLeft()
{
    curMode.curScr = (ScreenView)((uint8_t)curMode.curScr - 1);
    if (curMode.curScr == MIN)
        curMode.curScr = (ScreenView)((uint8_t)MAX - 1);
}

void scrMoveRight()
{
    curMode.curScr = (ScreenView)((uint8_t)curMode.curScr + 1);
    if (curMode.curScr == MAX)
        curMode.curScr = (ScreenView)((uint8_t)MIN + 1);
}

void checkTimeouts()
{
    unsigned long ms = millis();

    // Controlar inactividad para atenuar pantalla
    if ((lastMillisInactive != 0) && (ms - lastMillisInactive > SCR_TIMEOUT))
    {
        Serial.println(F("Retroiluminación del display desactivada"));
        Serial.println(ms);
        Serial.println(lastMillisInactive);
        backLightStatus = LOW;
        lcd.noBacklight();
        lastMillisInactive = 0;
    }

    // Tiempo agotado de espera de respuesta - pregunta cancelar proceso
    if ((lastMillisAbort != 0) && (ms - lastMillisAbort > PRC_CANCEL_TIMEOUT))
    {
        Serial.println(F("Cancelado abortar el proceso, sigue la ejecución"));
        curMode.curScr = RUNNING;
        refreshScreen();
        lastMillisAbort = 0;
    }

    // Desactivar el motor pasado un tiempo en modo manual
    if ((curMode.mode == EDIT) && (lastMillisStepperInactive != 0) && (ms - lastMillisStepperInactive > STEPPER_TIMEOUT))
    {
        Serial.println(F("Motor desactivado"));
        stepperOff();
        lastMillisStepperInactive = 0;
    }

    // Tiempo agotado de continuidad de tecla pulsada
    if ((lastMillisKeydownInactive != 0) && (curMode.mode == EDIT) && (ms - lastMillisKeydownInactive > KEYDOWN_TIMEOUT))
    {
        lastMillisKeydownInactive = 0;
        decDelayKeydown = 0;
    }
}

Button readButtons()
{
    if (digitalRead(PUSH_LEFT) == HIGH)
        return PUSH_LEFT;
    if (digitalRead(PUSH_DOWN) == HIGH)
        return PUSH_DOWN;
    if (digitalRead(PUSH_RIGHT) == HIGH)
        return PUSH_RIGHT;
    return NO_PUSH;
}

void refreshScreen()
{
    switch (curMode.curScr)
    {
    case START:
        _start();
        break;
    case RUNNING:
        _running();
        break;
    case ABORT:
        _abort();
        break;
    case END:
        _end();
        break;
    case CONFIG_NUM_PHOTOS:
        _configNumPhotos();
        break;
    case CONFIG_DISTANCE:
        _configDistance();
        break;
    case CONFIG_INTERVAL:
        _configInterval();
        break;
    case CONFIG_NF:
        _configNF();
        break;
    case CONFIG_SHUTTER_SPEED:
        _configShutterSpeed();
        break;
    case CONFIG_SENSOR_SIZE:
        _configSensorSize();
        break;
    case CONFIG_MAGNIFICATION:
        _configMagnification();
        break;
    case CONFIG_MIRROR_LOCK_UP:
        _configMLU();
        break;
    case MOVE_CARRIAGE:
        _configDistCarriage();
        break;
    case FOCUS:
        _configFocus();
        break;
    case FACTORY_RESET:
        _factoryReset();
        break;
    case VERSION:
        _displayVersion();
        break;
    case EOC_ERROR:
        _Error001();
        break;
    case CARRIAGE_ERROR:
        _Error002();
        break;
    }
}

void incParamValue()
{
    switch (curMode.curScr)
    {
    case CONFIG_NUM_PHOTOS:
        if (pValues.nPhotos < pValues.nPhotosMax)
        {
            pValues.nPhotos = pValues.nPhotos + pValues.nPhotosInc;
            pValues.nPhotosCounter = pValues.nPhotos;
        }
        break;
    case CONFIG_DISTANCE:
        if (pValues.distance < pValues.distanceMax)
            pValues.distance = pValues.distance + pValues.distanceInc;
        break;
    case CONFIG_INTERVAL:
        if (pValues.interval < pValues.intervalMax)
            pValues.interval = pValues.interval + pValues.intervalInc;
        break;
    case CONFIG_NF:
        if (pValues.nf < pValues.nfMax)
            pValues.nf = pValues.nf + pValues.nfInc;
        break;
    case CONFIG_SHUTTER_SPEED:
        if (pValues.shutterSpeed < pValues.shutterSpeedMax)
            pValues.shutterSpeed = pValues.shutterSpeed + pValues.shutterSpeedInc;
        break;
    case CONFIG_SENSOR_SIZE:
        if (pValues.sensor < pValues.sensorMax)
            pValues.sensor = pValues.sensor + pValues.sensorInc;
        break;
    case CONFIG_MAGNIFICATION:
        if (pValues.magnification < pValues.magnificationMax)
            pValues.magnification = pValues.magnification + pValues.magnificationInc;
        break;
    case CONFIG_MIRROR_LOCK_UP:
        if (pValues.MLU < pValues.MLUMax)
            pValues.MLU = pValues.MLU + pValues.MLUInc;
        break;
    case MOVE_CARRIAGE:
    case FOCUS:
        moveCarriage(FRONT);
        lastMillisStepperInactive = millis(); // Registrar tiempo del último movimiento (ahorro de energía motor)
        break;
    case FACTORY_RESET:
        ParamValues pValues2;
        pValues = pValues2;
        break;
    }
}

void decParamValue()
{
    switch (curMode.curScr)
    {
    case CONFIG_NUM_PHOTOS:
        if (pValues.nPhotos > pValues.nPhotosMin)
        {
            pValues.nPhotos = pValues.nPhotos - pValues.nPhotosInc;
            pValues.nPhotosCounter = pValues.nPhotos;
        }
        break;
    case CONFIG_DISTANCE:
        if (pValues.distance > pValues.distanceMin)
            pValues.distance = pValues.distance - pValues.distanceInc;
        break;
    case CONFIG_INTERVAL:
        if (pValues.interval > pValues.intervalMin)
            pValues.interval = pValues.interval - pValues.intervalInc;
        break;
    case CONFIG_NF:
        if (pValues.nf > pValues.nfMin)
            pValues.nf = pValues.nf - pValues.nfInc;
        break;
    case CONFIG_SHUTTER_SPEED:
        if (pValues.shutterSpeed > pValues.shutterSpeedMin)
            pValues.shutterSpeed = pValues.shutterSpeed - pValues.shutterSpeedInc;
        break;
    case CONFIG_SENSOR_SIZE:
        if (pValues.sensor > pValues.sensorMin)
            pValues.sensor = pValues.sensor - pValues.sensorInc;
        break;
    case CONFIG_MAGNIFICATION:
        if (pValues.magnification > pValues.magnificationMin)
            pValues.magnification = pValues.magnification - pValues.magnificationInc;
        break;
    case CONFIG_MIRROR_LOCK_UP:
        if (pValues.MLU > pValues.MLUMin)
            pValues.MLU = pValues.MLU - pValues.MLUInc;
        break;
    case MOVE_CARRIAGE:
    case FOCUS:
        moveCarriage(BACK);
        lastMillisStepperInactive = millis(); // Registrar tiempo del último movimiento (ahorro de energía motor)
        break;
    }
}

void delayByContinuousKeydown()
{
    uint16_t timeDelayed = KEY_DELAY;
    if (curMode.mode == EDIT)
    {
        decDelayKeydown += (decDelayKeydown >= KEY_DELAY) ? 0 : 10;
        timeDelayed = timeDelayed - decDelayKeydown;
        if (timeDelayed < 0)
            timeDelayed = 0;
    }
    delay(timeDelayed);
}

void loadParamValues()
{
    Serial.print(F("loadParamValues EPROM - posición (0) = "));
    Serial.println(_EEPROMReadByte(0));
    if (_EEPROMReadByte(0) != EMPTY_EPROM) // Si no es primer uso de la EPROM, cargar los valores de la EPROM
    {
        pValues.nPhotos = _EEPROMReadInt(pValues.nPhotosDirMem);
        pValues.nPhotosCounter = pValues.nPhotos;
        Serial.print(F("Cargado de EPROM nPhotos: "));
        Serial.println(pValues.nPhotos);

        pValues.distance = _EEPROMReadInt(pValues.distanceDirMem);
        Serial.print(F("Cargado de EPROM distance: "));
        Serial.println(pValues.distance);

        pValues.interval = _EEPROMReadInt(pValues.intervalDirMem);
        Serial.print(F("Cargado de EPROM interval: "));
        Serial.println(pValues.interval);

        pValues.MLU = _EEPROMReadInt(pValues.MLUDirMem);
        Serial.print(F("Cargado de EPROM MLU: "));
        Serial.println((pValues.MLU == 0) ? "Off" : "On ");

        pValues.nf = _EEPROMReadInt(pValues.nfDirMem);
        Serial.print(F("Cargado de EPROM nf: "));
        Serial.println(NF[pValues.nf]);

        pValues.shutterSpeed = _EEPROMReadInt(pValues.shutterSpeedDirMem);
        Serial.print(F("Cargado de EPROM shutterSpeed: "));
        Serial.println(SHUTTER_SPEED[pValues.shutterSpeed]);

        pValues.sensor = _EEPROMReadInt(pValues.sensorDirMem);
        Serial.print(F("Cargado de EPROM sensor: "));
        Serial.println(sensors[pValues.sensor].Name);

        pValues.magnification = _EEPROMReadInt(pValues.magnificationDirMem);
        Serial.print(F("Cargado de EPROM magnification: "));
        Serial.println(double(pValues.magnification / 10.0));
    }
    else
    {
        saveParamValues(); // Primer uso de la EPROM
    }
}

void saveParamValues()
{
    Serial.print(F("pantalla: "));
    Serial.println(curMode.curScr);
    switch (curMode.curScr)
    {
    case CONFIG_NUM_PHOTOS:
        _EEPROMWriteInt(pValues.nPhotosDirMem, pValues.nPhotos);
        break;
    case CONFIG_DISTANCE:
        _EEPROMWriteInt(pValues.distanceDirMem, pValues.distance);
        break;
    case CONFIG_INTERVAL:
        _EEPROMWriteInt(pValues.intervalDirMem, pValues.interval);
        break;
    case CONFIG_NF:
        _EEPROMWriteInt(pValues.nfDirMem, pValues.nf);
        break;
    case CONFIG_SHUTTER_SPEED:
        _EEPROMWriteInt(pValues.shutterSpeedDirMem, pValues.shutterSpeed);
        break;
    case CONFIG_SENSOR_SIZE:
        _EEPROMWriteInt(pValues.sensorDirMem, pValues.sensor);
        break;
    case CONFIG_MAGNIFICATION:
        _EEPROMWriteInt(pValues.magnificationDirMem, pValues.magnification);
        break;
    case CONFIG_MIRROR_LOCK_UP:
        _EEPROMWriteInt(pValues.MLUDirMem, pValues.MLU);
        break;
    case START:
    case FACTORY_RESET:
        _EEPROMWriteByte(0, NOT_EMPTY_EPROM);
        _EEPROMWriteInt(pValues.distanceDirMem, pValues.distance);
        _EEPROMWriteInt(pValues.nPhotosDirMem, pValues.nPhotos);
        _EEPROMWriteInt(pValues.intervalDirMem, pValues.interval);
        _EEPROMWriteInt(pValues.MLUDirMem, pValues.MLU);
        _EEPROMWriteInt(pValues.nfDirMem, pValues.nf);
        _EEPROMWriteInt(pValues.shutterSpeedDirMem, pValues.shutterSpeed);
        _EEPROMWriteInt(pValues.sensorDirMem, pValues.sensor);
        _EEPROMWriteInt(pValues.magnificationDirMem, pValues.magnification);
        Serial.print(F("Inicializada EPROM - posición (0) = "));
        Serial.println(_EEPROMReadByte(0));
        break;
    }
}

void preparePhoto()
{
    if (!moveCarriageOnWorking())
    {
        curMode.curScr = EOC_ERROR;
        curMode.mode = ERROR;
        refreshScreen();
        return;
    }

    stepperOff();
    if (pValues.MLU == 1)
    {
        upMirror();
    }
    Serial.println(F("Foto preparada..."));
}

void upMirror()
{
    digitalWrite(PIN_SHUTTER, HIGH);
    delay(SHUTTER_DELAY);
    digitalWrite(PIN_SHUTTER, LOW);
    Serial.println(F("Espejo levantado!"));
}
void takePhoto()
{
    digitalWrite(PIN_SHUTTER, HIGH);
    delay(SHUTTER_DELAY);
    digitalWrite(PIN_SHUTTER, LOW);
    Serial.println(F("Foto tomada!"));
}

bool canMoveCarriage(Direction dir)
{
    return (dir == FRONT && digitalRead(PIN_RC_FRONT) == HIGH) || (dir == BACK && digitalRead(PIN_RC_BACK) == HIGH);
}

bool hasCarriageError()
{
    return (digitalRead(PIN_RC_FRONT) == LOW) && (digitalRead(PIN_RC_BACK) == LOW);
}

bool moveCarriageOnWorking()
{
    if (!moveCarriage(FRONT, movSpeed))
        return false;
    return true;
}

// Devuelve el carro a la posición inicial de la sesión
//  - mueve pasos completos y la fracción resto con micropasos
void returnCarriagePosition()
{
    // calcular cuántos pasos completos hay que dar
    uint16_t totalPhotos = pValues.nPhotos - pValues.nPhotosCounter;
    Serial.print(F("totalPhotos = "));
    Serial.println(totalPhotos);

    // milímetros cada paso entero
    double mmStep = double(MICRON_IN_STEP) / 1000;
    Serial.print(F("mmStep = "));
    Serial.println(mmStep, 3);

    // milímetros cada micropaso (1/32 de paso)
    double mmMicroStep = mmStep / 32;
    Serial.print(F("mmMicroStep = "));
    Serial.println(mmMicroStep, 3);

    // milímetros totales = nº fotos x nº de micropasos x milímetros cada micropaso
    double mmTotal = double(totalPhotos) * double(movSpeed) * mmMicroStep;
    Serial.print(F("mmTotal = "));
    Serial.println(mmTotal, 3);

    // pasos completos = milímetros totales / milímetros el paso completo
    double steps = mmTotal / mmStep;
    Serial.print(F("steps = "));
    Serial.println(steps, 3);

    // mover pasos enteros
    uint16_t wholeSteps = floor(steps);
    Serial.print(F("wholeSteps = "));
    Serial.println(wholeSteps);

    _setMinPrecission();
    moveCarriage(BACK, wholeSteps);

    // calcular cuántos micropasos (1/32 de paso) hay que dar
    // micropasos completos = parte decimal restante del total de milímetros / milímetros cada micropaso
    uint16_t wholeMicrosteps = (mmTotal - mmStep * wholeSteps) / mmMicroStep;
    Serial.print(F("wholeMicrosteps = "));
    Serial.println(wholeMicrosteps);

    _setMaxPrecission();
    moveCarriage(BACK, wholeMicrosteps);
}

// Devuelve false en el caso de que esté activado el final de carril hacia el que avanza
bool moveCarriage(Direction dir, uint16_t speed)
{
    bool canMove = true;

    // Establecer sentido
    digitalWrite(PIN_DIR, (dir == FRONT) ? HIGH : LOW);

    switch (curMode.curScr)
    {
    case MOVE_CARRIAGE:
        _setMinPrecission();
        break;
    case FOCUS:
        _setMaxPrecission();
        break;
    }

    Serial.println("Speed: " + String(speed));

    // realizar movimiento
    for (int i = 0; i < speed; i++)
    {
        if (canMoveCarriage(dir))
        {
            stepperOn();
            digitalWrite(PIN_STEP, HIGH);
            delayMicroseconds(STEPPER_DELAY);
            digitalWrite(PIN_STEP, LOW);
            delayMicroseconds(STEPPER_DELAY);
        }
        else
        {
            Serial.println(F("Imposible mover: final de carrera"));
            stepperOff();
            canMove = false;
            break;
        }
    }
    return canMove;
}

void stepperOff()
{
    if (digitalRead(PIN_EN) == LOW)
    {
        digitalWrite(PIN_EN, HIGH);
        Serial.println(F("Motor desactivado!"));
    }
}
void stepperOn()
{
    if (digitalRead(PIN_EN) == HIGH)
    {
        digitalWrite(PIN_EN, LOW);
        Serial.println(F("Motor activado!"));
    }
}

// Calcular número de fotos necesarias de acuerdo a la profundidad de campo
void setNumPhotos(double DoF)
{
    Serial.print(F("fotos= "));
    Serial.println(int(ceil(double(pValues.distance) / DoF)));

    uint16_t nPhotos = uint16_t(ceil(double(pValues.distance) / DoF));
    pValues.nPhotos = nPhotos;
    pValues.nPhotosCounter = nPhotos;
}

// Realizar los cálculos de distancia entre cada foto y programar la secuencia
// de micropasos que debera realizar el motor hasta completar cada desplazamiento.
void setSpeedByDoF(double DoF)
{
    double mmStep = double(MICRON_IN_STEP) / 1000;
    double microStepsInDoF = DoF / (mmStep / 32);
    movSpeed = uint16_t(floor(microStepsInDoF));
}

// Algoritmo de cálculo de la profundidad de campo.
// Incorpora una reducción segura sobre el cálculo obtenido debido al movimiento mecánico inexacto de los micropasos
double _getDoF()
{
    double m = double(pValues.magnification) / 10.0;
    double dof = 2.0 * sensors[pValues.sensor].CoC * String(NF[pValues.nf]).toDouble() * ((m + 1.0) / (m * m));
    Serial.print(F("DoF real: "));
    Serial.println(dof, 3);
    Serial.print(F("Reducción de seguridad (%): "));
    Serial.println(DOF_SAFE_REDUCTION);
    double dofSafe = dof * DOF_SAFE_REDUCTION / 100;
    Serial.print(F("DoF seguro: "));
    Serial.println(dofSafe, 3);
    return dofSafe;
}

void _start()
{
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(F("Macrobox T v1"));
    lcd.setCursor(0, 1);
    lcd.print(F("  - Empezar -"));
}

void _running()
{
    if ((pValues.nPhotosCounter == pValues.nPhotos) || (lastMillisAbort != 0))
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print(F(" En proceso..."));
        lcd.setCursor(0, 1);
        lcd.print(F("Restan:"));
    }

    _LCDprintValue(pValues.nPhotosCounter);
}

void _end()
{
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(F("    Proceso"));
    lcd.setCursor(0, 1);
    lcd.print(F("  Finalizado!"));
}

void _ending()
{
    if (curMode.mode == RUN)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print(F("  Finalizando"));
        lcd.setCursor(0, 1);
        lcd.print(F("    Espere ..."));
    }
}

void _Error001()
{
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(F("    Error-001:"));
    lcd.setCursor(0, 1);
    lcd.print(F("Final de carrera"));
}

void _Error002()
{
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(F("    Error-002:"));
    lcd.setCursor(0, 1);
    lcd.print(F("Fallo del carril"));
}

void _abort()
{
    if (curMode.mode == RUN)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print(F(" - Detener? -"));
    }
}

void _configNumPhotos()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print(F("Num. fotos (ud)"));
        lcd.setCursor(0, 1);
        lcd.print(F("Valor:"));
    }
    if (pValues.distance == 0)
        _LCDprintValue(pValues.nPhotos);
    else
        _LCDprintValue(F("Auto"));
}

void _configDistance()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print(F("Distancia (mm)"));
        lcd.setCursor(0, 1);
        lcd.print(F("Valor:"));
    }
    if (pValues.distance == 0)
        _LCDprintValue(F("Off"));
    else
        _LCDprintValue("  " + String(pValues.distance));
}

void _configInterval()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print(F("Intervalo (ms)"));
        lcd.setCursor(0, 1);
        lcd.print(F("Valor:"));
    }
    _LCDprintValue(pValues.interval);
}

void _configDistCarriage()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print(F("Desplazamiento"));
        lcd.setCursor(0, 1);
        lcd.print(F("Modo manual"));
    }
}

void _configMLU()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print(F("Bloqueo espejo"));
        lcd.setCursor(0, 1);
        lcd.print(F("Valor:"));
    }
    _LCDprintValue((pValues.MLU == 0) ? F("Off") : F("On "));
}

void _configNF()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print(F("Apertura (f)"));
        lcd.setCursor(0, 1);
        lcd.print(F("Valor:"));
    }
    String numF = NF[pValues.nf];
    numF.replace('.', ',');
    _LCDprintValue("  " + numF);
}

void _configShutterSpeed()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print(F("Velocidad (s)"));
        lcd.setCursor(0, 1);
        lcd.print(F("Valor:"));
    }
    uint16_t sSpeed = SHUTTER_SPEED[pValues.shutterSpeed];
    String separator = (pValues.shutterSpeed > 0) ? " 1/" : "   ";
    String strSpeed = separator + String(sSpeed);
    _LCDprintValue(strSpeed);
}

void _configSensorSize()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print(F("Formato sensor"));
        lcd.setCursor(0, 1);
        lcd.print(F("Valor:"));
    }
    _LCDprintValue("  " + String(sensors[pValues.sensor].Name));
}

void _configMagnification()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print(F("Aumento (m)"));
        lcd.setCursor(0, 1);
        lcd.print(F("Valor:"));
    }
    String decimalMagnification = "  " + String(double(pValues.magnification / 10.0), 1) + "x";
    decimalMagnification.replace('.', ',');
    _LCDprintValue(decimalMagnification);
}

void _configFocus()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print(F("Enfoque"));
        lcd.setCursor(0, 1);
        lcd.print(F("Modo manual"));
    }
}

void _factoryReset()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print(F("Restablecer"));
        lcd.setCursor(0, 1);
        lcd.print(F("valores"));
    }
    else
    {
        _LCDprintValue(F("<-Volver | Ok->"));
    }
}

void _displayVersion()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print(F("Version"));
        lcd.setCursor(0, 1);
        lcd.print(F("Valor: "));
        _LCDprintValue(String(COMPILATION_VERSION));
    }
}

void _LCDprintValue(unsigned int value)
{
    lcd.setCursor(LCD_COLS - String(value).length() - 2, 1);
    lcd.print(" ");
    lcd.setCursor(LCD_COLS - String(value).length() - 1, 1);
    lcd.print(value);
}

void _LCDprintValue(String value)
{
    lcd.setCursor(LCD_COLS - value.length() - 2, 1);
    lcd.print(" ");
    lcd.setCursor(LCD_COLS - value.length() - 1, 1);
    lcd.print(value);
}

void _setMaxPrecission()
{
    _setPrecission(31);
}
void _setMinPrecission()
{
    _setPrecission(1);
}

// Ojo: la función POW retorna un double, al usar switch se necesita un entero o enumerado,
//      pero al pasar de double a int se pierde una unidad
void _setPrecission(uint8_t precission)
{
    switch (precission)
    {
    case 1:
        digitalWrite(PIN_M0, LOW);
        digitalWrite(PIN_M1, LOW);
        digitalWrite(PIN_M2, LOW);
        Serial.println(F("Paso 1"));
        break;
    case 2:
        digitalWrite(PIN_M0, HIGH);
        digitalWrite(PIN_M1, LOW);
        digitalWrite(PIN_M2, LOW);
        Serial.println(F("Paso 1/2"));
        break;
    case 3:
        digitalWrite(PIN_M0, LOW);
        digitalWrite(PIN_M1, HIGH);
        digitalWrite(PIN_M2, LOW);
        Serial.println(F("Paso 1/4"));
        break;
    case 7:
        digitalWrite(PIN_M0, HIGH);
        digitalWrite(PIN_M1, HIGH);
        digitalWrite(PIN_M2, LOW);
        Serial.println(F("Paso 1/8"));
        break;
    case 15:
        digitalWrite(PIN_M0, LOW);
        digitalWrite(PIN_M1, LOW);
        digitalWrite(PIN_M2, HIGH);
        Serial.println(F("Paso 1/16"));
        break;
    case 31:
        digitalWrite(PIN_M0, HIGH);
        digitalWrite(PIN_M1, HIGH);
        digitalWrite(PIN_M2, HIGH);
        Serial.println(F("Paso 1/32"));
        break;
    }
}

void _EEPROMWriteInt(int p_address, unsigned int p_value)
{
    byte lowByte = ((p_value >> 0) & 0xFF);
    byte highByte = ((p_value >> 8) & 0xFF);

    EEPROM.write(p_address, lowByte);
    EEPROM.write(p_address + 1, highByte);
}

unsigned int _EEPROMReadInt(int p_address)
{
    byte lowByte = EEPROM.read(p_address);
    byte highByte = EEPROM.read(p_address + 1);

    return ((lowByte << 0) & 0xFF) + ((highByte << 8) & 0xFF00);
}

unsigned int _EEPROMReadByte(int p_address)
{
    byte lowByte = EEPROM.read(p_address);

    return lowByte;
}
void _EEPROMWriteByte(int p_address, uint8_t p_value)
{
    EEPROM.write(p_address, p_value);
}

