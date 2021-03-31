
/*
    Configuración driver microstepper del motor:

            DRV8825	    M0	    M1	    M2
            -------------------------------
            Full step	Low	    Low	    Low
            1/2  step	High	Low	    Low
            1/4  step	Low	    High	Low
            1/8  step	High	High	Low
            1/16 step	Low	    Low	    High
            1/32 step	High	Low	    High
            1/32 step	Low	    High	High
            1/32 step	High	High	High

*/

// include the library code:
#include <LiquidCrystal_I2C.h>
#include <Wire.h>
#include <EEPROM.h>

#define LCD_COLS 16
#define LCD_ROWS 2

// PINES
#define PIN_SHUTTER 5
#define PIN_M0 10
#define PIN_M1 9
#define PIN_M2 8
#define PIN_EN 7
#define PIN_STEP 3
#define PIN_DIR 2
#define PIN_RC_FRONT 12
#define PIN_RC_BACK 11

// initialize the library with the numbers of the interface pins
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

enum Button
{
    NO_PUSH = -1,
    PUSH_LEFT = A2,
    PUSH_DOWN = A1,
    PUSH_RIGHT = A0
};

enum Screen
{
    MIN = 0,
    START = 1,
    CONFIG_NUM_PHOTOS = 2,
    CONFIG_DISTANCE = 3,
    CONFIG_INTERVAL = 4,
    CONFIG_STEP_RESOL = 5,
    CONFIG_MIRROR_LOCK_UP = 6,
    MOVE_CARRIAGE = 7,
    FOCUS = 8,
    FACTORY_RESET = 9,
    MAX = 10,

    RUNNING = 11,
    ABORT = 12,
    END = 13,
    EOC_ERROR = 14
};

enum ScreenMode
{
    VIEW,
    EDIT,
    RUN,
    ERROR
};

enum Direction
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
    unsigned int nPhotos = 10;
    unsigned int nPhotosInc = 1;
    unsigned int nPhotosMin = 1;
    unsigned int nPhotosMax = 10000;
    unsigned int nPhotosCounter = nPhotos;
    int nPhotosDirMem = 1;
    unsigned int distance = 10;
    unsigned int distanceInc = 1;
    unsigned int distanceMin = 1;
    unsigned int distanceMax = 100;
    int distanceDirMem = 3;
    unsigned int interval = 1000;
    unsigned int intervalInc = 100;
    unsigned int intervalMin = 500;
    unsigned int intervalMax = 10000;
    int intervalDirMem = 5;
    unsigned int stepResol = 1;
    unsigned int stepResolInc = 2;
    unsigned int stepResolMin = 1;
    unsigned int stepResolMax = 32;
    int stepResolDirMem = 7;
    unsigned int MLU = 0;
    unsigned int MLUInc = 1;
    unsigned int MLUMin = 0;
    unsigned int MLUMax = 1;
    int MLUMem = 9;
};

const unsigned long DELAY_SHUTTER = 400;        // milisegundos para activar disparador

const unsigned long STEPPER_TIMEOUT = 500;      // milisegundos sin desplazar el carro
const unsigned long PRC_CANCEL_TIMEOUT = 3000;  // milisegundos sin confirmar cancelación
const unsigned long SCR_TIMEOUT = 30000;        // milisegundos inactiva la pantalla
const unsigned long KEYDOWN_TIMEOUT = 400;      // milisegundos de pulsado continuo de la tecla
unsigned long nowMillis = 0;                    // guardar tiempo del evento (intervalo entre disparos)
unsigned long nowMillisAbort = 0;               // guardar tiempo pregunta abortar proceso
unsigned long nowMillisInactive = 0;            // tiempo desde la última vez que se pulsó un botón
unsigned long nowMillisStepperInactive = 0;     // tiempo desde la última vez que estuvo activo el motor
unsigned long nowMillisKeydownInactive = 0;     // tiempo desde la última vez que se pulsó una tecla
unsigned int decDelayKeydown = 1;               // Decremento del delay de la pulsación de tecla

ParamValues pValues;
MenuMode curMode;
uint8_t backLightStatus = HIGH;
int pushButton = NO_PUSH;
bool prePhoto = true;

/**
 *  Arduino setup() method 
 */
void setup()
{
    if (_EEPROMReadInt(0) == 255) // Primer uso de la EPROM, todos los valores están a 255
        _EEPROMClear();           // Todo a 0, primer arranque (0 -> tomar valor por defecto de la propia estructura ParamValues)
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
    pinMode(PIN_STEP, OUTPUT); // Motor paso a paso - Pasos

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

// Inicio de la aplicación
void startApp()
{
    Serial.println("Inicio de la aplicación");
    stepperOff();
    loadParamValues();
    wakeUp();
    curMode.curScr = START;
    curMode.mode = VIEW;
    refreshScreen();
}

// Variar la velocidad de pulsación para algunas teclas según pantalla/modo
void delayBySrc(int pushButton)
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
    case CONFIG_STEP_RESOL:
    case CONFIG_MIRROR_LOCK_UP:
    case EOC_ERROR:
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

void setCommand(int button)
{
    switch (button)
    {
    case PUSH_LEFT:
        if (curMode.mode == VIEW)
        {
            curMode.curScr = (Screen)((int)curMode.curScr - 1);
            if (curMode.curScr == MIN)
                curMode.curScr = (Screen)((int)MAX - 1);
        }
        else if (curMode.mode == EDIT)
        {
            nowMillisKeydownInactive = millis();
            decParamValue();
        }
        break;

    case PUSH_RIGHT:
        if (curMode.mode == VIEW)
        {
            curMode.curScr = (Screen)((int)curMode.curScr + 1);
            if (curMode.curScr == MAX)
                curMode.curScr = (Screen)((int)MIN + 1);
        }
        else if (curMode.mode == EDIT)
        {
            nowMillisKeydownInactive = millis();
            incParamValue();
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
                curMode.mode = RUN;
                curMode.curScr = RUNNING;
            }
            else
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
                Serial.println("Abortar proceso????");
            }
            else if (curMode.curScr == ABORT)
            {
                endProcess();
                Serial.println("Proceso abortado!");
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

bool wakeUp()
{
    nowMillisInactive = millis(); // ocurrencia última pulsación
    if (backLightStatus == LOW)
    {
        backLightStatus = HIGH;
        Serial.println("Retroiluminación del display activada");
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
    Serial.println("curMode.curScr = END");
}

void checkTimeouts()
{
    unsigned long ms = millis();

    // Controlar inactividad para atenuar pantalla
    if ((nowMillisInactive != 0) && (ms - nowMillisInactive > SCR_TIMEOUT))
    {
        Serial.println("Retroiluminación del display desactivada");
        Serial.println(ms);
        Serial.println(nowMillisInactive);
        backLightStatus = LOW;
        lcd.noBacklight();
        nowMillisInactive = 0;
    }

    // Tiempo agotado de espera de respuesta - pregunta cancelar proceso
    if ((nowMillisAbort != 0) && (ms - nowMillisAbort > PRC_CANCEL_TIMEOUT))
    {
        Serial.println("Cancelado abortar el proceso, sigue la ejecución");
        curMode.curScr = RUNNING;
        refreshScreen();
        nowMillisAbort = 0;
    }

    // Desactivar el motor pasado un tiempo en modo manual
    if ((curMode.mode == EDIT) && (nowMillisStepperInactive != 0) && (ms - nowMillisStepperInactive > STEPPER_TIMEOUT))
    {
        Serial.println("Ahorro de energía, desactivando motor...");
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

int readButtons()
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
    case CONFIG_STEP_RESOL:
        _configStepResol();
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
    case CONFIG_STEP_RESOL:
        if (pValues.stepResol < pValues.stepResolMax)
            pValues.stepResol = pValues.stepResol * pValues.stepResolInc; // 1, 2, 4, 8, 16, 32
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
    case CONFIG_STEP_RESOL:
        if (pValues.stepResol > pValues.stepResolMin)
            pValues.stepResol = pValues.stepResol / pValues.stepResolInc;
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
    int timeDelayed = 300;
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
    if (_EEPROMReadInt(pValues.nPhotosDirMem) != 0)
    {
        pValues.nPhotos = _EEPROMReadInt(pValues.nPhotosDirMem);
        pValues.nPhotosCounter = pValues.nPhotos;
        Serial.print("Cargado de EPROM nPhotos: ");
        Serial.println(pValues.nPhotos);
    }
    if (_EEPROMReadInt(pValues.distanceDirMem) != 0)
    {
        pValues.distance = _EEPROMReadInt(pValues.distanceDirMem);
        Serial.print("Cargado de EPROM distance: ");
        Serial.println(pValues.distance);
    }
    if (_EEPROMReadInt(pValues.intervalDirMem) != 0)
    {
        pValues.interval = _EEPROMReadInt(pValues.intervalDirMem);
        Serial.print("Cargado de EPROM interval: ");
        Serial.println(pValues.interval);
    }
    if (_EEPROMReadInt(pValues.stepResolDirMem) != 0)
    {
        pValues.stepResol = _EEPROMReadInt(pValues.stepResolDirMem);
        Serial.print("Cargado de EPROM stepResol: ");
        Serial.println(pValues.stepResol);
    }
    if (_EEPROMReadInt(pValues.MLUMem) != 255)
    {
        pValues.MLU = _EEPROMReadInt(pValues.MLUMem);
        Serial.print("Cargado de EPROM MLU: ");
        Serial.println(pValues.MLU);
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
        break;
    case CONFIG_INTERVAL:
        _EEPROMWriteInt(pValues.intervalDirMem, pValues.interval);
        break;
    case CONFIG_STEP_RESOL:
        _EEPROMWriteInt(pValues.stepResolDirMem, pValues.stepResol);
        break;
    case CONFIG_MIRROR_LOCK_UP:
        _EEPROMWriteInt(pValues.MLUMem, pValues.MLU);
        break;
    case FACTORY_RESET:
        _EEPROMWriteInt(pValues.distanceDirMem, pValues.distance);
        _EEPROMWriteInt(pValues.nPhotosDirMem, pValues.nPhotos);
        _EEPROMWriteInt(pValues.intervalDirMem, pValues.interval);
        _EEPROMWriteInt(pValues.stepResolDirMem, pValues.stepResol);
        break;
    }
}

void upMirror()
{
    delay(DELAY_SHUTTER);
    digitalWrite(PIN_SHUTTER, HIGH);
    delay(DELAY_SHUTTER);
    digitalWrite(PIN_SHUTTER, LOW);
    Serial.println("Levantando espejo!");
}

void preparePhoto()
{
    prePhoto = false;
    if (!moveCarriage(FRONT))
    {
        curMode.curScr = EOC_ERROR;
        curMode.mode = ERROR;
    }
    stepperOff();
    if (pValues.MLU == 1)
    {
        upMirror();
    }
    Serial.println("Foto preparada...");
}

void takePhoto()
{
    prePhoto = true;
    digitalWrite(PIN_SHUTTER, HIGH);
    delay(DELAY_SHUTTER);
    digitalWrite(PIN_SHUTTER, LOW);
    delay(DELAY_SHUTTER);
    Serial.println("Foto tomada!");
}

bool canMoveCarriage(Direction dir)
{
    return (dir == FRONT && digitalRead(PIN_RC_FRONT) == HIGH) || (dir == BACK && digitalRead(PIN_RC_BACK) == HIGH);
}

// Devuelve false en el caso de que esté activado el final de carril hacia el que avanza
bool moveCarriage(Direction dir)
{
    bool canMove = true;

    // Establecer sentido
    digitalWrite(PIN_DIR, (dir == FRONT) ? HIGH : LOW);

    // Establecer velocidad y precisión
    int speed = 1;
    switch (curMode.curScr)
    {
    case MOVE_CARRIAGE:
        speed = 100;
        _setMinPrecision();
        break;
    case FOCUS:
        _setMaxPrecision();
        break;
    case RUNNING:
        _setUserDefinedPrecision();
        break;
    }

    // realizar movimiento
    for (int i = 0; i < speed; i++)
    {
        if (canMoveCarriage(dir))
        {
            stepperOn();
            digitalWrite(PIN_STEP, HIGH);
            delayMicroseconds(900);
            digitalWrite(PIN_STEP, LOW);
            delayMicroseconds(900);
        }
        else
        {
            Serial.println("Imposible mover: final de carrera");
            stepperOff();
            canMove = false;
            break;
        }
    }
    return canMove;
}

void returnCarriagePosition()
{
    while (pValues.nPhotosCounter++ < pValues.nPhotos)
    {
        moveCarriage(BACK);
    }
}

void stepperOff()
{
    if (digitalRead(PIN_EN) == LOW)
    {
        digitalWrite(PIN_EN, HIGH);
        Serial.println("Motor desactivado!");
    }
}
void stepperOn()
{
    if (digitalRead(PIN_EN) == HIGH)
    {
        digitalWrite(PIN_EN, LOW);
        Serial.println("Motor activado!");
    }
}

void _start()
{
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Rail-Macro v1");
    lcd.setCursor(0, 1);
    lcd.print("  - Empezar -");
}

void _running()
{
    if ((pValues.nPhotosCounter == pValues.nPhotos) || (nowMillisAbort != 0))
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print(" En proceso...");
        lcd.setCursor(0, 1);
        lcd.print("Restan:");
    }

    _LCDprintValue(pValues.nPhotosCounter);
}

void _end()
{
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Rail-Macro v1");
    lcd.setCursor(0, 1);
    lcd.print(" Finalizado");
}

void _ending()
{
    if (curMode.mode == RUN)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Finalizando");
        lcd.setCursor(0, 1);
        lcd.print("Espere ...");
    }
}

void _Error001()
{
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Error-001:");
    lcd.setCursor(0, 1);
    lcd.print("Final de carrera");
}

void _abort()
{
    if (curMode.mode == RUN)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print(" - Detener? -");
    }
}

void _configNumPhotos()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Num. fotos(ud)");
        lcd.setCursor(0, 1);
        lcd.print("Valor:");
    }
    _LCDprintValue(pValues.nPhotos);
}

void _configDistance()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Distancia(mm)");
        //lcd.setCursor(10, 0);
        //lcd.write(byte(0));
        lcd.setCursor(0, 1);
        lcd.print("Valor:");
    }
    _LCDprintValue(pValues.distance);
}

void _configInterval()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Intervalo(s)");
        lcd.setCursor(0, 1);
        lcd.print("Valor:          ");
    }
    _LCDprintValue(pValues.interval);
}

void _configStepResol()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Resol. paso");
        lcd.setCursor(0, 1);
        lcd.print("Valor:          ");
    }
    _LCDprintValue(((pValues.stepResol != 1) ? "1/" : "  ") + String(pValues.stepResol));
}

void _configDistCarriage()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Desplazamiento");
        lcd.setCursor(0, 1);
        lcd.print("Modo manual");
    }
}

void _configMLU()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Bloqueo espejo");
        lcd.setCursor(0, 1);
        lcd.print("Valor:          ");
    }
    _LCDprintValue((pValues.MLU == 0) ? "Off" : "On ");
}

void _configFocus()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Enfoque");
        lcd.setCursor(0, 1);
        lcd.print("Modo manual");
    }
}

void _factoryReset()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Restablecer");
        lcd.setCursor(0, 1);
        lcd.print("valores");
    }
    else
    {
        lcd.print("    Confirmar ->");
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

void _setMaxPrecision()
{
    digitalWrite(PIN_M0, HIGH);
    digitalWrite(PIN_M1, HIGH);
    digitalWrite(PIN_M2, HIGH);
}
void _setMinPrecision()
{
    digitalWrite(PIN_M0, LOW);
    digitalWrite(PIN_M1, LOW);
    digitalWrite(PIN_M2, LOW);
}

void _setUserDefinedPrecision()
{
    switch (pValues.stepResol)
    {
    case 1:
        _setMinPrecision();
        break;
    case 2:
        digitalWrite(PIN_M0, HIGH);
        digitalWrite(PIN_M1, LOW);
        digitalWrite(PIN_M2, LOW);
        break;
    case 4:
        digitalWrite(PIN_M0, LOW);
        digitalWrite(PIN_M1, HIGH);
        digitalWrite(PIN_M2, LOW);
        break;
    case 8:
        digitalWrite(PIN_M0, HIGH);
        digitalWrite(PIN_M1, HIGH);
        digitalWrite(PIN_M2, LOW);
        break;
    case 16:
        digitalWrite(PIN_M0, LOW);
        digitalWrite(PIN_M1, LOW);
        digitalWrite(PIN_M2, HIGH);
        break;
    case 32:
        digitalWrite(PIN_M0, HIGH);
        digitalWrite(PIN_M1, LOW);
        digitalWrite(PIN_M2, HIGH);
        break;
    }
}

void _EEPROMClear()
{
    for (int i = 0; i < EEPROM.length(); i++)
    {
        EEPROM.write(i, 0);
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