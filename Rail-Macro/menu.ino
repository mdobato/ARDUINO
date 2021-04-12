
/*
    ©2021 - Macrobox T
    Autor: Miguel Moreno Dobato
    Versión: 1.000.0
    Descripción: implementación de software para Macrobox T
    
    <Macrobox_T> Controlador-carril para foto macrografía y micrografía </Macrobox_T>
*/

#include <LiquidCrystal_I2C.h>
#include <Wire.h>
#include <EEPROM.h>

#define LCD_COLS 16
#define LCD_ROWS 2
#define MICRON_IN_STEP 40       // micras X paso (200 pasos = 8mm)
#define DELAY_SHUTTER 400
#define DELAY_STEPPER 900
#define DOF_SAFE_REDUCTION 70   // reducción por seguridad al cálculo del DoF real
#define EMPTY_EPROM 255

// PINES
#define PIN_SHUTTER 6
#define PIN_M0 10
#define PIN_M1 9
#define PIN_M2 8
#define PIN_EN 11
#define PIN_STEP 5
#define PIN_DIR 4
#define PIN_RC_FRONT 12
#define PIN_RC_BACK 3

LiquidCrystal_I2C lcd(0x27, 16, 2);

// Carácter de pantalla "Micra"
/*byte micra[8] = {
    B00000,
    B00000,
    B10001,
    B10001,
    B10001,
    B11110,
    B10000,
};*/

enum Button : int8_t
{
    NO_PUSH = -1,
    PUSH_LEFT = A2,
    PUSH_DOWN = A1,
    PUSH_RIGHT = A0
};

enum Screen : uint8_t
{
    MIN = 0,
    START = 1,
    CONFIG_NUM_PHOTOS = 2,
    CONFIG_DISTANCE = 3,
    CONFIG_INTERVAL = 4,
    CONFIG_NF = 5,
    CONFIG_SENSOR_SIZE = 6,
    CONFIG_MAGNIFICATION = 7,
    CONFIG_MIRROR_LOCK_UP = 8,
    MOVE_CARRIAGE = 9,
    FOCUS = 10,
    FACTORY_RESET = 11,
    MAX = 12,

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

struct MenuMode
{
    ScreenMode mode;
    Screen curScr;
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
    uint8_t MLUMem = 7;
    uint8_t nf = 7;
    uint8_t nfInc = 1;
    uint8_t nfMin = 0;
    uint8_t nfMax = 9;
    uint8_t nfMem = 9;
    uint8_t sensor = 0;
    uint8_t sensorInc = 1;
    uint8_t sensorMin = 0;
    uint8_t sensorMax = 3;
    uint8_t sensorMem = 11;
    uint8_t magnification = 10;
    uint8_t magnificationInc = 1;
    uint8_t magnificationMin = 10;
    uint8_t magnificationMax = 200;
    uint8_t magnificationMem = 13;
};

typedef struct
{
    char *Name;
    float CoC;
} Sensor_type;

const Sensor_type sensors[4] = {
    {"FF", 0.03f},
    {"APS-H", 0.022f},
    {"APS-C", 0.02f},
    {"3/4", 0.015f}};
const char *NF[] = {"1.0", "1.4", "2", "2.8", "4", "5.6", "8", "11", "16", "22"};

const uint16_t STEPPER_TIMEOUT = 500;           // milisegundos sin desplazar el carro
const uint16_t PRC_CANCEL_TIMEOUT = 3000;       // milisegundos sin confirmar cancelación
const uint16_t SCR_TIMEOUT = 30000;             // milisegundos inactiva la pantalla
const uint16_t KEYDOWN_TIMEOUT = 400;           // milisegundos de pulsado continuo de la tecla
unsigned long nowMillis = 0;                    // guardar tiempo del evento (intervalo entre disparos)
unsigned long nowMillisAbort = 0;               // guardar tiempo pregunta abortar proceso
unsigned long nowMillisInactive = 0;            // tiempo desde la última vez que se pulsó un botón
unsigned long nowMillisStepperInactive = 0;     // tiempo desde la última vez que estuvo activo el motor
unsigned long nowMillisKeydownInactive = 0;     // tiempo desde la última vez que se pulsó una tecla
uint8_t decDelayKeydown = 1;                    // Decremento del delay de la pulsación de tecla

ParamValues pValues;
MenuMode curMode;
uint8_t backLightStatus = HIGH;
Button pushButton = NO_PUSH;
bool prePhoto = true;

uint16_t stepSpeed;  // Pasos enteros
bool microStepInSession[] = {false, false, false, false, false}; // Pasos decimales (microstepping) 1/2, 1/4, 1/8, 1/16, 1/32

bool moveCarriage(Direction dir, uint16_t speed = 1u); // func. prototipo - default parameter speed

/**
 *  Arduino setup() method 
 */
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

    //lcd.createChar(0, micra);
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
        if (prePhoto)
        {
            preparePhoto();
            nowMillis = millis();
        }

        // Esperar el intervalo de tiempo definido por el usuario antes de disparar
        if ((millis() - nowMillis) > pValues.interval)
        {
            takePhoto();
            pValues.nPhotosCounter--;
            Serial.println(pValues.nPhotosCounter);

            if (pValues.nPhotosCounter == 0)
            {
                endProcess();
            }
            refreshScreen();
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
        case CONFIG_SENSOR_SIZE:
        case CONFIG_MAGNIFICATION:
        case CONFIG_MIRROR_LOCK_UP:
        case EOC_ERROR:
        case CARRIAGE_ERROR:
        case FACTORY_RESET:
            delayByContinuousKeydown();
            break;

        case MOVE_CARRIAGE:
        case FOCUS:
            if (curMode.mode != EDIT || (curMode.mode == EDIT && pushButton == PUSH_DOWN))
            {
                delay(300);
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
            nowMillisKeydownInactive = millis();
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
            nowMillisKeydownInactive = millis();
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
                curMode.curScr == ABORT;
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
                        setStepsByDoF(DoF);
                        // Distancia tiene prioridad frente a nº de fotos configuradas
                        if (pValues.distance != 0)
                        {
                            setNumPhotos(DoF);
                        }
                    }
                }
                else if ((curMode.curScr != CONFIG_NUM_PHOTOS) || (curMode.curScr == CONFIG_NUM_PHOTOS && pValues.distance == 0)) // si se ha configurado distancia, no se puede editar número de fotos
                {
                    curMode.mode = EDIT;
                    lcd.blink();
                }
                break;

            case RUN:
                if (curMode.curScr == RUNNING)
                {
                    nowMillisAbort = millis();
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
    //Serial.println("Inicio de la aplicación");
    stepperOff();
    loadParamValues();
    wakeUp();
    curMode.curScr = START;
    curMode.mode = VIEW;
    refreshScreen();
}

// 
bool wakeUp()
{
    nowMillisInactive = millis(); // ocurrencia última pulsación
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
    nowMillisAbort = 0;
    _ending();
    prePhoto = true; // prefijar fase de preparación
    returnCarriagePosition();
    stepperOff();
    curMode.curScr = END;
}

void scrMoveLeft()
{
    curMode.curScr = (Screen)((uint8_t)curMode.curScr - 1);
    if (curMode.curScr == MIN)
        curMode.curScr = (Screen)((uint8_t)MAX - 1);
}

void scrMoveRight()
{
    curMode.curScr = (Screen)((uint8_t)curMode.curScr + 1);
    if (curMode.curScr == MAX)
        curMode.curScr = (Screen)((uint8_t)MIN + 1);
}

void checkTimeouts()
{
    unsigned long ms = millis();

    // Controlar inactividad para atenuar pantalla
    if ((nowMillisInactive != 0) && (ms - nowMillisInactive > SCR_TIMEOUT))
    {
        Serial.println(F("Retroiluminación del display desactivada"));
        Serial.println(ms);
        Serial.println(nowMillisInactive);
        backLightStatus = LOW;
        lcd.noBacklight();
        nowMillisInactive = 0;
    }

    // Tiempo agotado de espera de respuesta - pregunta cancelar proceso
    if ((nowMillisAbort != 0) && (ms - nowMillisAbort > PRC_CANCEL_TIMEOUT))
    {
        Serial.println(F("Cancelado abortar el proceso, sigue la ejecución"));
        curMode.curScr = RUNNING;
        refreshScreen();
        nowMillisAbort = 0;
    }

    // Desactivar el motor pasado un tiempo en modo manual
    if ((curMode.mode == EDIT) && (nowMillisStepperInactive != 0) && (ms - nowMillisStepperInactive > STEPPER_TIMEOUT))
    {
        Serial.println(F("Motor desactivado"));
        stepperOff();
        nowMillisStepperInactive = 0;
    }

    // Tiempo agotado de continuidad de tecla pulsada
    if ((nowMillisKeydownInactive != 0) && (curMode.mode == EDIT) && (ms - nowMillisKeydownInactive > KEYDOWN_TIMEOUT))
    {
        nowMillisKeydownInactive = 0;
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
        {
            pValues.distance = pValues.distance + pValues.distanceInc;
        }
        break;
    case CONFIG_INTERVAL:
        if (pValues.interval < pValues.intervalMax)
            pValues.interval = pValues.interval + pValues.intervalInc;
        break;
    case CONFIG_NF:
        if (pValues.nf < pValues.nfMax)
            pValues.nf = pValues.nf + pValues.nfInc;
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
        nowMillisStepperInactive = millis(); // Registrar tiempo del último movimiento (ahorro de energía motor)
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
        {
            pValues.distance = pValues.distance - pValues.distanceInc;
        }
        break;
    case CONFIG_INTERVAL:
        if (pValues.interval > pValues.intervalMin)
            pValues.interval = pValues.interval - pValues.intervalInc;
        break;
    case CONFIG_NF:
        if (pValues.nf > pValues.nfMin)
            pValues.nf = pValues.nf - pValues.nfInc;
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
        nowMillisStepperInactive = millis(); // Registrar tiempo del último movimiento (ahorro de energía motor)
        break;
    }
}

void delayByContinuousKeydown()
{
    uint16_t timeDelayed = 300;
    if (curMode.mode == EDIT)
    {
        decDelayKeydown += (decDelayKeydown > 250) ? 0 : 10;
        timeDelayed = timeDelayed - decDelayKeydown;
        if (timeDelayed < 0)
            timeDelayed = 0;
    }
    delay(timeDelayed);
}

void loadParamValues()
{
    if (_EEPROMReadInt(0) != EMPTY_EPROM) // Si no es primer uso de la EPROM, cargar los valores de la EPROM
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

        pValues.MLU = _EEPROMReadInt(pValues.MLUMem);
        Serial.print(F("Cargado de EPROM MLU: "));
        Serial.println((pValues.MLU == 0) ? "Off" : "On ");

        pValues.nf = _EEPROMReadInt(pValues.nfMem);
        Serial.print(F("Cargado de EPROM nf: "));
        Serial.println(NF[pValues.nf]);

        pValues.sensor = _EEPROMReadInt(pValues.sensorMem);
        Serial.print(F("Cargado de EPROM sensor: "));
        Serial.println(sensors[pValues.sensor].Name);

        pValues.magnification = _EEPROMReadInt(pValues.magnificationMem);
        Serial.print(F("Cargado de EPROM magnification: "));
        Serial.println(double(pValues.magnification / 10.0));
    }
    else
    {
        saveParamValues();  // Primer uso de la EPROM
    }
    
}

void saveParamValues()
{
    switch (curMode.curScr)
    {
        case CONFIG_NUM_PHOTOS:
            _EEPROMWriteInt(pValues.nPhotosDirMem, pValues.nPhotos);
            break;
        case CONFIG_DISTANCE:
            _EEPROMWriteInt(pValues.distanceDirMem, pValues.distance);
        case CONFIG_INTERVAL:
            _EEPROMWriteInt(pValues.intervalDirMem, pValues.interval);
            break;
        case CONFIG_NF:
            _EEPROMWriteInt(pValues.nfMem, pValues.nf);
            break;
        case CONFIG_SENSOR_SIZE:
            _EEPROMWriteInt(pValues.sensorMem, pValues.sensor);
            break;
        case CONFIG_MAGNIFICATION:
            _EEPROMWriteInt(pValues.magnificationMem, pValues.magnification);
            break;
        case CONFIG_MIRROR_LOCK_UP:
            _EEPROMWriteInt(pValues.MLUMem, pValues.MLU);
            break;
        case START:
        case FACTORY_RESET:
            _EEPROMWriteInt(pValues.distanceDirMem, pValues.distance);
            _EEPROMWriteInt(pValues.nPhotosDirMem, pValues.nPhotos);
            _EEPROMWriteInt(pValues.intervalDirMem, pValues.interval);
            _EEPROMWriteInt(pValues.MLUMem, pValues.MLU);
            _EEPROMWriteInt(pValues.nfMem, pValues.nf);
            _EEPROMWriteInt(pValues.sensorMem, pValues.sensor);
            _EEPROMWriteInt(pValues.magnificationMem, pValues.magnification);
            break;
    }
}


void upMirror()
{
    delay(DELAY_SHUTTER);
    digitalWrite(PIN_SHUTTER, HIGH);
    delay(DELAY_SHUTTER);
    digitalWrite(PIN_SHUTTER, LOW);
    Serial.println(F("Levantando espejo!"));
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
    prePhoto = false;

    stepperOff();
    if (pValues.MLU == 1)
    {
        upMirror();
    }
    Serial.println(F("Foto preparada..."));
}

void takePhoto()
{
    prePhoto = true;
    digitalWrite(PIN_SHUTTER, HIGH);
    delay(DELAY_SHUTTER);
    digitalWrite(PIN_SHUTTER, LOW);
    delay(DELAY_SHUTTER);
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
    // mover pasos enteros
    if (stepSpeed > 0)
    {
        _setPrecission(1);
        if (!moveCarriage(FRONT, stepSpeed))
            return false;
        Serial.print(F("Moviendo paso..., velocidad: ")); Serial.println(stepSpeed);
    }

    // mover micropasos
    for (uint8_t i = 0; i < sizeof(microStepInSession); i++)
    {
        if (microStepInSession[i])
        {
            _setPrecission(pow(2, i + 1));
            if(!moveCarriage(FRONT, 1u )) return false;
            Serial.print(F("Moviendo micropaso..."));
        }
    }

    return true;
}

void returnCarriagePosition()
{
    uint16_t total = pValues.nPhotos - pValues.nPhotosCounter;
    // mover pasos enteros
    if (stepSpeed > 0)
    {
        // mover pasos enteros
        _setPrecission(1);
        moveCarriage(BACK, total * stepSpeed);
    }

    // mover micropasos
    for (uint8_t i = 0; i < sizeof(microStepInSession); i++)
    {
        if (microStepInSession[i])
        {
            _setPrecission(pow(2, i + 1));
            moveCarriage(BACK, total);
        }
    }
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
            speed = 100;
            _setMinPrecission();
            break;
        case FOCUS:
            _setMaxPrecission();
            break;
    }

    // realizar movimiento
    for (int i = 0; i < speed; i++)
    {
        if (canMoveCarriage(dir))
        {
            stepperOn();
            digitalWrite(PIN_STEP, HIGH);
            delayMicroseconds(DELAY_STEPPER);
            digitalWrite(PIN_STEP, LOW);
            delayMicroseconds(DELAY_STEPPER);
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
// los pasos y micropasos que debera realizar el motor hasta completar cada desplazamiento.
// En este punto informamos las variables:
//      - stepSpeed
//      - microStepInSession
void setStepsByDoF(double DoF)
{
    double mmStep = double(MICRON_IN_STEP) / 1000.0;
    double stepsInDoF = DoF / mmStep;

    Serial.print(F("stepsInDoF= ")); Serial.println(stepsInDoF);

    // configurar velocidad (pasos completos)
    stepSpeed = uint16_t(floor(stepsInDoF));

    // configurar microstepping, obtener fracciones de paso
    double remain = double(MICRON_IN_STEP) / 100.0 * (stepsInDoF - stepSpeed);
    Serial.print(F("remain inicial: ")); Serial.println(remain);
    double div;
    for (uint8_t i = 0; i < sizeof(microStepInSession); i++)
    {
        div = (double(MICRON_IN_STEP)/100.0) / pow(2, i + 1);
        uint8_t quotient = remain / div;
        microStepInSession[i] = (quotient >= 1);
        if (microStepInSession[i])
        {
            Serial.print(F("quotient: ")); Serial.println(quotient);
            Serial.print(F("div: ")); Serial.println(div);
            remain = remain - div * quotient;
            Serial.print(F("remain: ")); Serial.println(remain);
        }
        if (remain == 0)
            break;
    }
    double total = 0;
    for (uint8_t i = 0; i < sizeof(microStepInSession); i++)
    {
        Serial.println(microStepInSession[i]);
        if (microStepInSession[i])
            total = total + ((double(MICRON_IN_STEP) / 100.0) / pow(2, i + 1));
    }
    Serial.print(F("total: ")); Serial.println(total);
    Serial.print(F("Speed: ")); Serial.println(stepSpeed);
}

// Algoritmo de cálculo de la profundidad de campo.
// Incorpora una reducción segura sobre el cálculo obtenido debido al movimiento mecánico inexacto de los micropasos
double _getDoF()
{
    double m = double(pValues.magnification) / 10.0;
    double dof = 2.0 * sensors[pValues.sensor].CoC * String(NF[pValues.nf]).toDouble() * ((m + 1.0) / (m * m));
    Serial.print(F("DoF real: ")); Serial.println(dof);
    Serial.print(F("Reducción de seguridad (%): ")); Serial.println(DOF_SAFE_REDUCTION);
    double dofSafe = dof * DOF_SAFE_REDUCTION / 100;
    Serial.print(F("DoF seguro: ")); Serial.println(dofSafe);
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
    if ((pValues.nPhotosCounter == pValues.nPhotos) || (nowMillisAbort != 0))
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
        lcd.print(F("Num. fotos(ud)"));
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
        lcd.print(F("Distancia(mm)"));
        //lcd.setCursor(10, 0);
        //lcd.write(byte(0));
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
        lcd.print(F("Intervalo(ms)"));
        lcd.setCursor(0, 1);
        lcd.print(F("Valor:"));
    }
    _LCDprintValue(pValues.interval);
}
/*
void _configStepResol()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Resol. paso");
        lcd.setCursor(0, 1);
        lcd.print("Valor:");
    }
    _LCDprintValue(((pValues.stepResol != 1) ? "1/" : "  ") + String(pValues.stepResol));
}
*/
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