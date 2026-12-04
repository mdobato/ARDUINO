# 1 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
/*

    ©2021 - Macrobox T

    Autor: Miguel Moreno Dobato

    Versión: 1

    Descripción: implementación de software para Macrobox T (Tiny)

    

    <Macrobox_T> Controlador-carril para foto macrografía y micrografía </Macrobox_T>

*/
# 10 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
# 11 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 2
# 12 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 2
# 26 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
// PINES
# 37 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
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

const uint16_t STEPPER_TIMEOUT = 500; // milisegundos sin desplazar el carro
const uint16_t PRC_CANCEL_TIMEOUT = 3000; // milisegundos sin confirmar cancelación
const uint16_t SCR_TIMEOUT = 30000; // milisegundos inactiva la pantalla
const uint16_t KEYDOWN_TIMEOUT = 400; // milisegundos de pulsado continuo de la tecla
unsigned long lastMillis = 0; // guardar tiempo del evento (intervalo entre disparos)
unsigned long lastMillisAbort = 0; // guardar tiempo pregunta abortar proceso
unsigned long lastMillisInactive = 0; // tiempo desde la última vez que se pulsó un botón
unsigned long lastMillisStepperInactive = 0; // tiempo desde la última vez que estuvo activo el motor
unsigned long lastMillisKeydownInactive = 0; // tiempo desde la última vez que se pulsó una tecla
uint8_t decDelayKeydown = 1; // Decremento del delay de la pulsación de tecla

bool moveCarriage(Direction dir, uint16_t speed = 1u); // func. prototipo - default parameter speed
ParamValues pValues;
MenuMode curMode;
uint8_t backLightStatus = 0x1;
Button pushButton = NO_PUSH;
PhotoPhase phFhase;
uint16_t movSpeed;

/**

 *  Arduino setup() method 

 */
# 199 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
void setup()
{
    Serial.begin(115200);

    lcd.init();
    lcd.backlight();

    // Teclado
    pinMode(PUSH_LEFT, 0x0); // Tecla Izq.
    pinMode(PUSH_DOWN, 0x0); // Tecla Enter
    pinMode(PUSH_RIGHT, 0x0); // Tecla Dcha.

    // Final de carrera del carril
    pinMode(3, 0x0); // Final carrera frontal
    pinMode(12, 0x0); // Final carrera trasero

    // Cámara
    pinMode(6, 0x1); // Disparador cámara

    // Driver DRV8825
    pinMode(10, 0x1); // Pin de configuración de micropaso
    pinMode(9, 0x1); // Pin de configuración de micropaso
    pinMode(8, 0x1); // Pin de configuración de micropaso
    pinMode(11, 0x1); // Habilitar/deshabilitar motor
    pinMode(4, 0x1); // Motor paso a paso - Direccion
    pinMode(5, 0x1); // Motor paso a paso - Pulsos

    startApp();
}

/**

 *  Arduino loop() method 

 */
# 232 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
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
            Serial.print((reinterpret_cast<const __FlashStringHelper *>(
# 256 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                        (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 256 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                        "prePhoto millis()"
# 256 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                        ); &__c[0];}))
# 256 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                        )));
            Serial.println(lastMillis);
            phFhase.Next();
        }

        // Esperar el intervalo de tiempo definido por el usuario antes de disparar
        if ((phFhase.PSec == TAKE) && ((millis() - lastMillis) > pValues.interval))
        {
            Serial.print((reinterpret_cast<const __FlashStringHelper *>(
# 264 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                        (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 264 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                        "takePhoto millis()"
# 264 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                        ); &__c[0];}))
# 264 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                        )));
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
        if ((phFhase.PSec == WAIT) && ((millis() - (lastMillis + long(1000 / SHUTTER_SPEED[pValues.shutterSpeed]))) > pValues.interval))
        {
            // preparar el sistema para la siguiente captura
            Serial.print((reinterpret_cast<const __FlashStringHelper *>(
# 282 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                        (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 282 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                        "waitPhoto millis()"
# 282 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                        ); &__c[0];}))
# 282 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                        )));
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
                Serial.println((reinterpret_cast<const __FlashStringHelper *>(
# 416 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                              (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 416 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                              "Abortar proceso?"
# 416 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                              ); &__c[0];}))
# 416 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                              )));
            }
            else if (curMode.curScr == ABORT)
            {
                endProcess();
                Serial.println((reinterpret_cast<const __FlashStringHelper *>(
# 421 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                              (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 421 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                              "Proceso abortado!"
# 421 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                              ); &__c[0];}))
# 421 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                              )));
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
    Serial.println((reinterpret_cast<const __FlashStringHelper *>(
# 438 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                  (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 438 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                  "Inicio de la aplicación"
# 438 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                  ); &__c[0];}))
# 438 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                  )));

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
    if (backLightStatus == 0x0)
    {
        backLightStatus = 0x1;
        Serial.println((reinterpret_cast<const __FlashStringHelper *>(
# 455 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 455 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      "Retroiluminación del display activada"
# 455 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      ); &__c[0];}))
# 455 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      )));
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
        Serial.println((reinterpret_cast<const __FlashStringHelper *>(
# 492 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 492 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      "Retroiluminación del display desactivada"
# 492 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      ); &__c[0];}))
# 492 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      )));
        Serial.println(ms);
        Serial.println(lastMillisInactive);
        backLightStatus = 0x0;
        lcd.noBacklight();
        lastMillisInactive = 0;
    }

    // Tiempo agotado de espera de respuesta - pregunta cancelar proceso
    if ((lastMillisAbort != 0) && (ms - lastMillisAbort > PRC_CANCEL_TIMEOUT))
    {
        Serial.println((reinterpret_cast<const __FlashStringHelper *>(
# 503 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 503 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      "Cancelado abortar el proceso, sigue la ejecución"
# 503 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      ); &__c[0];}))
# 503 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      )));
        curMode.curScr = RUNNING;
        refreshScreen();
        lastMillisAbort = 0;
    }

    // Desactivar el motor pasado un tiempo en modo manual
    if ((curMode.mode == EDIT) && (lastMillisStepperInactive != 0) && (ms - lastMillisStepperInactive > STEPPER_TIMEOUT))
    {
        Serial.println((reinterpret_cast<const __FlashStringHelper *>(
# 512 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 512 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      "Motor desactivado"
# 512 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      ); &__c[0];}))
# 512 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      )));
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
    if (digitalRead(PUSH_LEFT) == 0x1)
        return PUSH_LEFT;
    if (digitalRead(PUSH_DOWN) == 0x1)
        return PUSH_DOWN;
    if (digitalRead(PUSH_RIGHT) == 0x1)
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
    uint16_t timeDelayed = 300;
    if (curMode.mode == EDIT)
    {
        decDelayKeydown += (decDelayKeydown >= 300) ? 0 : 10;
        timeDelayed = timeDelayed - decDelayKeydown;
        if (timeDelayed < 0)
            timeDelayed = 0;
    }
    delay(timeDelayed);
}

void loadParamValues()
{
    Serial.print((reinterpret_cast<const __FlashStringHelper *>(
# 710 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 710 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                "loadParamValues EPROM - posición (0) = "
# 710 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                ); &__c[0];}))
# 710 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                )));
    Serial.println(_EEPROMReadByte(0));
    if (_EEPROMReadByte(0) != 255) // Si no es primer uso de la EPROM, cargar los valores de la EPROM
    {
        pValues.nPhotos = _EEPROMReadInt(pValues.nPhotosDirMem);
        pValues.nPhotosCounter = pValues.nPhotos;
        Serial.print((reinterpret_cast<const __FlashStringHelper *>(
# 716 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                    (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 716 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                    "Cargado de EPROM nPhotos: "
# 716 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                    ); &__c[0];}))
# 716 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                    )));
        Serial.println(pValues.nPhotos);

        pValues.distance = _EEPROMReadInt(pValues.distanceDirMem);
        Serial.print((reinterpret_cast<const __FlashStringHelper *>(
# 720 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                    (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 720 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                    "Cargado de EPROM distance: "
# 720 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                    ); &__c[0];}))
# 720 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                    )));
        Serial.println(pValues.distance);

        pValues.interval = _EEPROMReadInt(pValues.intervalDirMem);
        Serial.print((reinterpret_cast<const __FlashStringHelper *>(
# 724 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                    (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 724 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                    "Cargado de EPROM interval: "
# 724 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                    ); &__c[0];}))
# 724 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                    )));
        Serial.println(pValues.interval);

        pValues.MLU = _EEPROMReadInt(pValues.MLUDirMem);
        Serial.print((reinterpret_cast<const __FlashStringHelper *>(
# 728 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                    (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 728 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                    "Cargado de EPROM MLU: "
# 728 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                    ); &__c[0];}))
# 728 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                    )));
        Serial.println((pValues.MLU == 0) ? "Off" : "On ");

        pValues.nf = _EEPROMReadInt(pValues.nfDirMem);
        Serial.print((reinterpret_cast<const __FlashStringHelper *>(
# 732 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                    (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 732 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                    "Cargado de EPROM nf: "
# 732 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                    ); &__c[0];}))
# 732 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                    )));
        Serial.println(NF[pValues.nf]);

        pValues.shutterSpeed = _EEPROMReadInt(pValues.shutterSpeedDirMem);
        Serial.print((reinterpret_cast<const __FlashStringHelper *>(
# 736 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                    (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 736 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                    "Cargado de EPROM shutterSpeed: "
# 736 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                    ); &__c[0];}))
# 736 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                    )));
        Serial.println(SHUTTER_SPEED[pValues.shutterSpeed]);

        pValues.sensor = _EEPROMReadInt(pValues.sensorDirMem);
        Serial.print((reinterpret_cast<const __FlashStringHelper *>(
# 740 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                    (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 740 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                    "Cargado de EPROM sensor: "
# 740 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                    ); &__c[0];}))
# 740 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                    )));
        Serial.println(sensors[pValues.sensor].Name);

        pValues.magnification = _EEPROMReadInt(pValues.magnificationDirMem);
        Serial.print((reinterpret_cast<const __FlashStringHelper *>(
# 744 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                    (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 744 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                    "Cargado de EPROM magnification: "
# 744 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                    ); &__c[0];}))
# 744 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                    )));
        Serial.println(double(pValues.magnification / 10.0));
    }
    else
    {
        saveParamValues(); // Primer uso de la EPROM
    }
}

void saveParamValues()
{
    Serial.print((reinterpret_cast<const __FlashStringHelper *>(
# 755 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 755 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                "pantalla: "
# 755 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                ); &__c[0];}))
# 755 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                )));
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
        _EEPROMWriteByte(0, 0);
        _EEPROMWriteInt(pValues.distanceDirMem, pValues.distance);
        _EEPROMWriteInt(pValues.nPhotosDirMem, pValues.nPhotos);
        _EEPROMWriteInt(pValues.intervalDirMem, pValues.interval);
        _EEPROMWriteInt(pValues.MLUDirMem, pValues.MLU);
        _EEPROMWriteInt(pValues.nfDirMem, pValues.nf);
        _EEPROMWriteInt(pValues.shutterSpeedDirMem, pValues.shutterSpeed);
        _EEPROMWriteInt(pValues.sensorDirMem, pValues.sensor);
        _EEPROMWriteInt(pValues.magnificationDirMem, pValues.magnification);
        Serial.print((reinterpret_cast<const __FlashStringHelper *>(
# 794 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                    (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 794 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                    "Inicializada EPROM - posición (0) = "
# 794 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                    ); &__c[0];}))
# 794 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                    )));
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
    Serial.println((reinterpret_cast<const __FlashStringHelper *>(
# 815 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                  (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 815 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                  "Foto preparada..."
# 815 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                  ); &__c[0];}))
# 815 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                  )));
}

void upMirror()
{
    digitalWrite(6, 0x1);
    delay(100);
    digitalWrite(6, 0x0);
    Serial.println((reinterpret_cast<const __FlashStringHelper *>(
# 823 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                  (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 823 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                  "Espejo levantado!"
# 823 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                  ); &__c[0];}))
# 823 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                  )));
}
void takePhoto()
{
    digitalWrite(6, 0x1);
    delay(100);
    digitalWrite(6, 0x0);
    Serial.println((reinterpret_cast<const __FlashStringHelper *>(
# 830 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                  (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 830 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                  "Foto tomada!"
# 830 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                  ); &__c[0];}))
# 830 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                  )));
}

bool canMoveCarriage(Direction dir)
{
    return (dir == FRONT && digitalRead(3) == 0x1) || (dir == BACK && digitalRead(12) == 0x1);
}

bool hasCarriageError()
{
    return (digitalRead(3) == 0x0) && (digitalRead(12) == 0x0);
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
    Serial.print((reinterpret_cast<const __FlashStringHelper *>(
# 856 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 856 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                "totalPhotos = "
# 856 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                ); &__c[0];}))
# 856 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                )));
    Serial.println(totalPhotos);

    // milímetros cada paso entero
    double mmStep = double(40 /* micras X paso (200 pasos = 8mm)*/) / 1000;
    Serial.print((reinterpret_cast<const __FlashStringHelper *>(
# 861 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 861 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                "mmStep = "
# 861 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                ); &__c[0];}))
# 861 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                )));
    Serial.println(mmStep, 3);

    // milímetros cada micropaso (1/32 de paso)
    double mmMicroStep = mmStep / 32;
    Serial.print((reinterpret_cast<const __FlashStringHelper *>(
# 866 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 866 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                "mmMicroStep = "
# 866 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                ); &__c[0];}))
# 866 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                )));
    Serial.println(mmMicroStep, 3);

    // milímetros totales = nº fotos x nº de micropasos x milímetros cada micropaso
    double mmTotal = double(totalPhotos) * double(movSpeed) * mmMicroStep;
    Serial.print((reinterpret_cast<const __FlashStringHelper *>(
# 871 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 871 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                "mmTotal = "
# 871 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                ); &__c[0];}))
# 871 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                )));
    Serial.println(mmTotal, 3);

    // pasos completos = milímetros totales / milímetros el paso completo
    double steps = mmTotal / mmStep;
    Serial.print((reinterpret_cast<const __FlashStringHelper *>(
# 876 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 876 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                "steps = "
# 876 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                ); &__c[0];}))
# 876 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                )));
    Serial.println(steps, 3);

    // mover pasos enteros
    uint16_t wholeSteps = floor(steps);
    Serial.print((reinterpret_cast<const __FlashStringHelper *>(
# 881 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 881 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                "wholeSteps = "
# 881 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                ); &__c[0];}))
# 881 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                )));
    Serial.println(wholeSteps);

    _setMinPrecission();
    moveCarriage(BACK, wholeSteps);

    // calcular cuántos micropasos (1/32 de paso) hay que dar
    // micropasos completos = parte decimal restante del total de milímetros / milímetros cada micropaso
    uint16_t wholeMicrosteps = (mmTotal - mmStep * wholeSteps) / mmMicroStep;
    Serial.print((reinterpret_cast<const __FlashStringHelper *>(
# 890 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 890 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                "wholeMicrosteps = "
# 890 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                ); &__c[0];}))
# 890 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                )));
    Serial.println(wholeMicrosteps);

    _setMaxPrecission();
    moveCarriage(BACK, wholeMicrosteps);
}

// Devuelve false en el caso de que esté activado el final de carril hacia el que avanza
bool moveCarriage(Direction dir, uint16_t speed)
{
    bool canMove = true;

    // Establecer sentido
    digitalWrite(4, (dir == FRONT) ? 0x1 : 0x0);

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
            digitalWrite(5, 0x1);
            delayMicroseconds(700);
            digitalWrite(5, 0x0);
            delayMicroseconds(700);
        }
        else
        {
            Serial.println((reinterpret_cast<const __FlashStringHelper *>(
# 930 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                          (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 930 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                          "Imposible mover: final de carrera"
# 930 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                          ); &__c[0];}))
# 930 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                          )));
            stepperOff();
            canMove = false;
            break;
        }
    }
    return canMove;
}

void stepperOff()
{
    if (digitalRead(11) == 0x0)
    {
        digitalWrite(11, 0x1);
        Serial.println((reinterpret_cast<const __FlashStringHelper *>(
# 944 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 944 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      "Motor desactivado!"
# 944 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      ); &__c[0];}))
# 944 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      )));
    }
}
void stepperOn()
{
    if (digitalRead(11) == 0x1)
    {
        digitalWrite(11, 0x0);
        Serial.println((reinterpret_cast<const __FlashStringHelper *>(
# 952 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 952 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      "Motor activado!"
# 952 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      ); &__c[0];}))
# 952 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      )));
    }
}

// Calcular número de fotos necesarias de acuerdo a la profundidad de campo
void setNumPhotos(double DoF)
{
    Serial.print((reinterpret_cast<const __FlashStringHelper *>(
# 959 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 959 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                "fotos= "
# 959 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                ); &__c[0];}))
# 959 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                )));
    Serial.println(int(ceil(double(pValues.distance) / DoF)));

    uint16_t nPhotos = uint16_t(ceil(double(pValues.distance) / DoF));
    pValues.nPhotos = nPhotos;
    pValues.nPhotosCounter = nPhotos;
}

// Realizar los cálculos de distancia entre cada foto y programar la secuencia
// de micropasos que debera realizar el motor hasta completar cada desplazamiento.
void setSpeedByDoF(double DoF)
{
    double mmStep = double(40 /* micras X paso (200 pasos = 8mm)*/) / 1000;
    double microStepsInDoF = DoF / (mmStep / 32);
    movSpeed = uint16_t(floor(microStepsInDoF));
}

// Algoritmo de cálculo de la profundidad de campo.
// Incorpora una reducción segura sobre el cálculo obtenido debido al movimiento mecánico inexacto de los micropasos
double _getDoF()
{
    double m = double(pValues.magnification) / 10.0;
    double dof = 2.0 * sensors[pValues.sensor].CoC * String(NF[pValues.nf]).toDouble() * ((m + 1.0) / (m * m));
    Serial.print((reinterpret_cast<const __FlashStringHelper *>(
# 982 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 982 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                "DoF real: "
# 982 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                ); &__c[0];}))
# 982 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                )));
    Serial.println(dof, 3);
    Serial.print((reinterpret_cast<const __FlashStringHelper *>(
# 984 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 984 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                "Reducción de seguridad (%): "
# 984 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                ); &__c[0];}))
# 984 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                )));
    Serial.println(75 /* reducción por seguridad al cálculo del DoF real*/);
    double dofSafe = dof * 75 /* reducción por seguridad al cálculo del DoF real*/ / 100;
    Serial.print((reinterpret_cast<const __FlashStringHelper *>(
# 987 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 987 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                "DoF seguro: "
# 987 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                ); &__c[0];}))
# 987 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                )));
    Serial.println(dofSafe, 3);
    return dofSafe;
}

void _start()
{
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 996 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
             (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 996 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
             "Macrobox T v1"
# 996 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
             ); &__c[0];}))
# 996 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
             )));
    lcd.setCursor(0, 1);
    lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 998 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
             (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 998 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
             "  - Empezar -"
# 998 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
             ); &__c[0];}))
# 998 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
             )));
}

void _running()
{
    if ((pValues.nPhotosCounter == pValues.nPhotos) || (lastMillisAbort != 0))
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1007 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1007 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 " En proceso..."
# 1007 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1007 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
        lcd.setCursor(0, 1);
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1009 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1009 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 "Restan:"
# 1009 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1009 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
    }

    _LCDprintValue(pValues.nPhotosCounter);
}

void _end()
{
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1019 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
             (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1019 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
             "    Proceso"
# 1019 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
             ); &__c[0];}))
# 1019 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
             )));
    lcd.setCursor(0, 1);
    lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1021 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
             (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1021 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
             "  Finalizado!"
# 1021 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
             ); &__c[0];}))
# 1021 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
             )));
}

void _ending()
{
    if (curMode.mode == RUN)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1030 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1030 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 "  Finalizando"
# 1030 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1030 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
        lcd.setCursor(0, 1);
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1032 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1032 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 "    Espere ..."
# 1032 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1032 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
    }
}

void _Error001()
{
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1040 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
             (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1040 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
             "    Error-001:"
# 1040 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
             ); &__c[0];}))
# 1040 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
             )));
    lcd.setCursor(0, 1);
    lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1042 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
             (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1042 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
             "Final de carrera"
# 1042 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
             ); &__c[0];}))
# 1042 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
             )));
}

void _Error002()
{
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1049 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
             (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1049 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
             "    Error-002:"
# 1049 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
             ); &__c[0];}))
# 1049 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
             )));
    lcd.setCursor(0, 1);
    lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1051 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
             (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1051 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
             "Fallo del carril"
# 1051 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
             ); &__c[0];}))
# 1051 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
             )));
}

void _abort()
{
    if (curMode.mode == RUN)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1060 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1060 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 " - Detener? -"
# 1060 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1060 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
    }
}

void _configNumPhotos()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1070 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1070 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 "Num. fotos (ud)"
# 1070 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1070 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
        lcd.setCursor(0, 1);
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1072 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1072 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 "Valor:"
# 1072 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1072 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
    }
    if (pValues.distance == 0)
        _LCDprintValue(pValues.nPhotos);
    else
        _LCDprintValue((reinterpret_cast<const __FlashStringHelper *>(
# 1077 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1077 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      "Auto"
# 1077 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      ); &__c[0];}))
# 1077 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      )));
}

void _configDistance()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1086 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1086 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 "Distancia (mm)"
# 1086 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1086 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
        lcd.setCursor(0, 1);
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1088 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1088 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 "Valor:"
# 1088 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1088 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
    }
    if (pValues.distance == 0)
        _LCDprintValue((reinterpret_cast<const __FlashStringHelper *>(
# 1091 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1091 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      "Off"
# 1091 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      ); &__c[0];}))
# 1091 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      )));
    else
        _LCDprintValue("  " + String(pValues.distance));
}

void _configInterval()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1102 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1102 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 "Intervalo (ms)"
# 1102 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1102 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
        lcd.setCursor(0, 1);
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1104 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1104 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 "Valor:"
# 1104 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1104 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
    }
    _LCDprintValue(pValues.interval);
}

void _configDistCarriage()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1115 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1115 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 "Desplazamiento"
# 1115 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1115 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
        lcd.setCursor(0, 1);
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1117 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1117 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 "Modo manual"
# 1117 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1117 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
    }
}

void _configMLU()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1127 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1127 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 "Bloqueo espejo"
# 1127 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1127 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
        lcd.setCursor(0, 1);
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1129 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1129 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 "Valor:"
# 1129 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1129 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
    }
    _LCDprintValue((pValues.MLU == 0) ? (reinterpret_cast<const __FlashStringHelper *>(
# 1131 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                                       (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1131 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                                       "Off"
# 1131 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                                       ); &__c[0];}))
# 1131 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                                       )) : (reinterpret_cast<const __FlashStringHelper *>(
# 1131 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                                                  (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1131 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                                                  "On "
# 1131 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                                                  ); &__c[0];}))
# 1131 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                                                  )));
}

void _configNF()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1140 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1140 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 "Apertura (f)"
# 1140 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1140 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
        lcd.setCursor(0, 1);
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1142 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1142 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 "Valor:"
# 1142 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1142 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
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
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1155 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1155 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 "Velocidad (s)"
# 1155 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1155 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
        lcd.setCursor(0, 1);
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1157 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1157 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 "Valor:"
# 1157 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1157 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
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
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1171 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1171 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 "Formato sensor"
# 1171 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1171 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
        lcd.setCursor(0, 1);
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1173 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1173 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 "Valor:"
# 1173 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1173 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
    }
    _LCDprintValue("  " + String(sensors[pValues.sensor].Name));
}

void _configMagnification()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1184 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1184 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 "Aumento (m)"
# 1184 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1184 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
        lcd.setCursor(0, 1);
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1186 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1186 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 "Valor:"
# 1186 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1186 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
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
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1199 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1199 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 "Enfoque"
# 1199 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1199 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
        lcd.setCursor(0, 1);
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1201 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1201 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 "Modo manual"
# 1201 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1201 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
    }
}

void _factoryReset()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1211 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1211 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 "Restablecer"
# 1211 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1211 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
        lcd.setCursor(0, 1);
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1213 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1213 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 "valores"
# 1213 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1213 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
    }
    else
    {
        _LCDprintValue((reinterpret_cast<const __FlashStringHelper *>(
# 1217 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1217 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      "<-Volver | Ok->"
# 1217 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      ); &__c[0];}))
# 1217 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      )));
    }
}

void _displayVersion()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1227 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1227 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 "Version"
# 1227 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1227 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
        lcd.setCursor(0, 1);
        lcd.print((reinterpret_cast<const __FlashStringHelper *>(
# 1229 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1229 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 "Valor: "
# 1229 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                 ); &__c[0];}))
# 1229 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                 )));
        _LCDprintValue(String("1.0.0" /* Major Version . Minor Version . Build version*/));
    }
}

void _LCDprintValue(unsigned int value)
{
    lcd.setCursor(16 - String(value).length() - 2, 1);
    lcd.print(" ");
    lcd.setCursor(16 - String(value).length() - 1, 1);
    lcd.print(value);
}

void _LCDprintValue(String value)
{
    lcd.setCursor(16 - value.length() - 2, 1);
    lcd.print(" ");
    lcd.setCursor(16 - value.length() - 1, 1);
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
        digitalWrite(10, 0x0);
        digitalWrite(9, 0x0);
        digitalWrite(8, 0x0);
        Serial.println((reinterpret_cast<const __FlashStringHelper *>(
# 1269 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1269 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      "Paso 1"
# 1269 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      ); &__c[0];}))
# 1269 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      )));
        break;
    case 2:
        digitalWrite(10, 0x1);
        digitalWrite(9, 0x0);
        digitalWrite(8, 0x0);
        Serial.println((reinterpret_cast<const __FlashStringHelper *>(
# 1275 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1275 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      "Paso 1/2"
# 1275 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      ); &__c[0];}))
# 1275 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      )));
        break;
    case 3:
        digitalWrite(10, 0x0);
        digitalWrite(9, 0x1);
        digitalWrite(8, 0x0);
        Serial.println((reinterpret_cast<const __FlashStringHelper *>(
# 1281 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1281 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      "Paso 1/4"
# 1281 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      ); &__c[0];}))
# 1281 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      )));
        break;
    case 7:
        digitalWrite(10, 0x1);
        digitalWrite(9, 0x1);
        digitalWrite(8, 0x0);
        Serial.println((reinterpret_cast<const __FlashStringHelper *>(
# 1287 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1287 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      "Paso 1/8"
# 1287 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      ); &__c[0];}))
# 1287 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      )));
        break;
    case 15:
        digitalWrite(10, 0x0);
        digitalWrite(9, 0x0);
        digitalWrite(8, 0x1);
        Serial.println((reinterpret_cast<const __FlashStringHelper *>(
# 1293 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1293 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      "Paso 1/16"
# 1293 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      ); &__c[0];}))
# 1293 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      )));
        break;
    case 31:
        digitalWrite(10, 0x1);
        digitalWrite(9, 0x1);
        digitalWrite(8, 0x1);
        Serial.println((reinterpret_cast<const __FlashStringHelper *>(
# 1299 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      (__extension__({static const char __c[] __attribute__((__progmem__)) = (
# 1299 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      "Paso 1/32"
# 1299 "D:\\ARDUINO\\Macrobox\\Macrobox.ino" 3
                      ); &__c[0];}))
# 1299 "D:\\ARDUINO\\Macrobox\\Macrobox.ino"
                      )));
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
