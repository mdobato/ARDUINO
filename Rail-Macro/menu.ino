

// include the library code:
#include <LiquidCrystal_I2C.h>
#include <Wire.h>
#include <Stepper.h>
#include <EEPROM.h>

#define LCD_COLS 16
#define LCD_ROWS 2
#define NOT_EMPTY_EEPROM 1
#define STEPS 2048
#define LED_PHOTO 13
#define PIN_SHUTTER 8

// initialize the library with the numbers of the interface pins
LiquidCrystal_I2C lcd(0x27, 16, 2);
Stepper stepper(STEPS, 9, 11, 10, 12);

byte micra[8] = {
    B00000,
    B00000,
    B10001,
    B10001,
    B10001,
    B11110,
    B10000,
};

enum Button
{
    NO_PUSH = -1,
    PUSH_LEFT = A0,
    PUSH_DOWN = A1,
    PUSH_RIGHT = A2
};

enum Screen
{
    MIN = 0,
    START = 1,
    CONFIG_NUM_PHOTOS = 2,
    CONFIG_DISTANCE = 3,
    CONFIG_INTERVAL = 4,
    CONFIG_SCR_CONTRAST = 5,
    MAX = 6,

    RUNNING = 10,
    ABORT = 11,
    END = 12
};

enum ScreenMode
{
    VIEW,
    EDIT,
    RUN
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
    unsigned int nPhotosMax = 1000;
    unsigned int nPhotosCounter = nPhotos;
    int nPhotosDirMem = 1;
    unsigned int distance = 100;
    unsigned int distanceInc = 10;
    unsigned int distanceMin = 40;
    unsigned int distanceMax = 1000;
    int distanceDirMem = 3;
    unsigned int interval = 1000;
    unsigned int intervalInc = 100;
    unsigned int intervalMin = 500;
    unsigned int intervalMax = 5000;
    int intervalDirMem = 5;
    uint8_t scrContrast = 90;
    uint8_t scrContrastInc = 1;
    uint8_t scrContrastMin = 0;
    uint8_t scrContrastMax = 127;
    int scrContrastDirMem = 7;
};

const unsigned long SCR_CANCEL_TIMEOUT = 3000; // 3s
const unsigned long SCR_TIMEOUT = 30000;       // 60s inactivo
unsigned long nowMillis = 0;                   // guardar tiempo del evento (cancelar e intervalo entre disparos)
unsigned long nowMillisInactive = 0;           // tiempo desde la última vez que se pulsó un botón
ParamValues pValues;
MenuMode curMode;
uint8_t backLightStatus = HIGH;
int stepsByDistance = 0;

/**
 *  Arduino setup() method 
 */
void setup()
{
    Serial.begin(9600);
    lcd.init();
    lcd.backlight();

    // Declaracion de pintes de los Pulsadores
    pinMode(PUSH_LEFT, INPUT);
    pinMode(PUSH_DOWN, INPUT);
    pinMode(PUSH_RIGHT, INPUT);
    pinMode(LED_PHOTO, OUTPUT);
    pinMode(PIN_SHUTTER, INPUT);

    _setScrContrast(); // Establecer contraste
    lcd.createChar(0, micra);

    stepper.setSpeed(10); // RPM del motor
    updateStepDistance();

    curMode.curScr = START;
    curMode.mode = VIEW;
    loadParamValues();
    wakeUp();
    refreshScreen();
    
    
}

/**
 *  Arduino loop() method 
 */
void loop()
{
    int pushButton = readButtons();
    if (pushButton != NO_PUSH)
    {
        // Primera pulsación es pasar a la actividad (nada más)
        if(!wakeUp()){
            setCommand(pushButton);
            refreshScreen();
        }
        delay(300);
    }
    checkScrTimeout();

    // En modo trabajo, y no está detenido
    if (curMode.mode == RUN && curMode.curScr != END)
    {
        if ((nowMillis == 0) || (millis() - nowMillis) > pValues.interval)
        {
            doWork();
            nowMillis = millis();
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
                _decParamValue();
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
                _incParamValue();
            }
            break;

        case PUSH_DOWN:
            switch (curMode.mode)
            {
                case EDIT:
                    curMode.mode = VIEW;
                    lcd.noBlink();
                    saveParamValues();
                    break;

                case VIEW:
                    if (curMode.curScr == START)
                    {
                        curMode.mode = RUN;
                        curMode.curScr = RUNNING;
                        _stepperOn();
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
                        nowMillis = millis();
                        curMode.curScr = ABORT;
                    }
                    else if (curMode.curScr == ABORT)
                    {
                        endProcess();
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
    nowMillisInactive = millis();      // ocurrencia última pulsación
    if (backLightStatus == LOW){
        backLightStatus = HIGH;
        Serial.println("Despertando...");
        lcd.backlight();
        return true;
    }
    return false;
}

void endProcess(){
    _returnCarruaje();
    _stepperOff();
    curMode.curScr = END;
}

void checkScrTimeout()
{
    unsigned long ms = millis();

    // Controlar inactividad para atenuar pantalla
    if ((nowMillisInactive != 0) && (ms - nowMillisInactive > SCR_TIMEOUT))
    {
        Serial.println("Atenuando...");
        Serial.println(ms);
        Serial.println(nowMillisInactive);
        backLightStatus = LOW;
        lcd.noBacklight();
        nowMillisInactive = 0;
    }

    // Tiempo agotado de espera de respuesta - pregunta cancelar proceso
    if ((nowMillis == 0) || (ms - nowMillis < SCR_CANCEL_TIMEOUT))
        return;

    switch (curMode.curScr)
    {
        case ABORT:
            nowMillis = 0;
            curMode.curScr = RUNNING;
            refreshScreen();
            break;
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
        case CONFIG_SCR_CONTRAST:
            _configScrContrast();
            break;
    }
}

void doWork()
{
    Serial.print("Moviendo "); 
    Serial.print(stepsByDistance);
    Serial.println(" pasos...");
    stepper.step(stepsByDistance);
    delay(400);
    _takePhoto();
    Serial.println("Foto tomada!");
}

void loadParamValues()
{
    if (_EEPROMReadInt(pValues.nPhotosDirMem) != 0){
        pValues.nPhotos = _EEPROMReadInt(pValues.nPhotosDirMem);
        pValues.nPhotosCounter = pValues.nPhotos;
        Serial.print("Cargado de EPROM nPhotos: ");
        Serial.println(pValues.nPhotos);
    }
    if (_EEPROMReadInt(pValues.distanceDirMem) != 0){
        pValues.distance = _EEPROMReadInt(pValues.distanceDirMem);
        updateStepDistance();
        Serial.print("Cargado de EPROM distance: ");
        Serial.println(pValues.distance);
    }
    if (_EEPROMReadInt(pValues.intervalDirMem) != 0){
        pValues.interval = _EEPROMReadInt(pValues.intervalDirMem);
        Serial.print("Cargado de EPROM interval: ");
        Serial.println(pValues.interval);
    }
    if (_EEPROMReadInt(pValues.scrContrastDirMem) != 0){
        pValues.scrContrast = _EEPROMReadInt(pValues.scrContrastDirMem);
        Serial.print("Cargado de EPROM scrContrast: ");
        Serial.println(pValues.scrContrast);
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
        case CONFIG_SCR_CONTRAST:
            _EEPROMWriteInt(pValues.scrContrastDirMem, pValues.scrContrast);
            break;
    }
}

float updateStepDistance(){
    stepsByDistance = (int)(((float) pValues.distanceMax / STEPS) * (float)pValues.distance);
    Serial.print("Actualizados pasos por iteracion: ");
    Serial.println(stepsByDistance);
}

void _takePhoto(){
    pinMode(PIN_SHUTTER, OUTPUT);
    digitalWrite(LED_PHOTO, HIGH);
    digitalWrite(PIN_SHUTTER, LOW);
    delay(100);
    pinMode(PIN_SHUTTER, INPUT);
    delay(200);
    digitalWrite(LED_PHOTO, LOW);
}

void _setScrContrast(){
    Serial.println(pValues.scrContrast);
    lcd.setContrast(pValues.scrContrast);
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
    if (pValues.nPhotosCounter == pValues.nPhotos)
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

void _abort()
{
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(" - Detener? -");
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
        lcd.print("Distancia( m)");
        lcd.setCursor(10, 0);
        lcd.write(byte(0));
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

void _configScrContrast()
{
    if (curMode.mode == VIEW)
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Contraste");
        lcd.setCursor(0, 1);
        lcd.print("Valor:          ");
    }
    _LCDprintValue(pValues.scrContrast);
    _setScrContrast();
}

void _LCDprintValue(unsigned int value)
{
    lcd.setCursor(LCD_COLS - String(value).length() - 2, 1);
    lcd.print(" ");
    lcd.setCursor(LCD_COLS - String(value).length() - 1, 1);
    lcd.print(value);
}

void _incParamValue()
{
    switch (curMode.curScr)
    {
        case CONFIG_NUM_PHOTOS:
            if (pValues.nPhotos < pValues.nPhotosMax) {
                pValues.nPhotos = pValues.nPhotos + pValues.nPhotosInc;
                pValues.nPhotosCounter = pValues.nPhotos;
            }
            break;
        case CONFIG_DISTANCE:
            if (pValues.distance < pValues.distanceMax){
                pValues.distance = pValues.distance + pValues.distanceInc;
                updateStepDistance();
            }
            break;
        case CONFIG_INTERVAL:
            if (pValues.interval < pValues.intervalMax)
                pValues.interval = pValues.interval + pValues.intervalInc;
            break;
        case CONFIG_SCR_CONTRAST:
            if (pValues.scrContrast < pValues.scrContrastMax)
                pValues.scrContrast = pValues.scrContrast + pValues.scrContrastInc;
            break;
    }
}

void _decParamValue()
{
    switch (curMode.curScr)
    {
        case CONFIG_NUM_PHOTOS:
            if (pValues.nPhotos > pValues.nPhotosMin){
                pValues.nPhotos = pValues.nPhotos - pValues.nPhotosInc;
                pValues.nPhotosCounter = pValues.nPhotos;
            }
            break;
        case CONFIG_DISTANCE:
            if (pValues.distance > pValues.distanceMin){
                pValues.distance = pValues.distance - pValues.distanceInc;
                updateStepDistance();
            }
            break;
        case CONFIG_INTERVAL:
            if (pValues.interval > pValues.intervalMin)
                pValues.interval = pValues.interval - pValues.intervalInc;
            break;
        case CONFIG_SCR_CONTRAST:
            if (pValues.scrContrast > pValues.scrContrastMin)
                pValues.scrContrast = pValues.scrContrast - pValues.scrContrastInc;
            break;
    }
}

void _returnCarruaje()
{
    while (pValues.nPhotosCounter++ < pValues.nPhotos)
    {
        stepper.step(-stepsByDistance);
    }
}

void _stepperOff()
{
    digitalWrite(12, LOW);
    digitalWrite(9, LOW);
    digitalWrite(10, LOW);
    digitalWrite(11, LOW);
}
void _stepperOn()
{
    digitalWrite(12, HIGH);
    digitalWrite(9, HIGH);
    digitalWrite(10, HIGH);
    digitalWrite(11, HIGH);
}

void _EEPROMClear(){
    for (int i = 0 ; i < EEPROM.length() ; i++) {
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