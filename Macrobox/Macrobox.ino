/*
    ©2021 - Macrobox T
    Autor: Miguel Moreno Dobato
    Descripción: controlador modular para Macrobox T
*/

#include <EEPROM.h>
#include "src/classes/AppGlobal/AppGlobal.h"
#include "src/classes/SimpleStepper/SimpleStepper.h"
#include "src/classes/SliderRail/SliderRail.h"
#include "src/classes/CameraShutter/CameraShutter.h"
#include "src/classes/Photocalc/Photocalc.h"
#include "src/classes/ScreenMenu/ScreenMenu.h"

// ---------- Pines físicos ----------
#define PIN_SHUTTER 6
#define PIN_M0 10
#define PIN_M1 9
#define PIN_M2 8
#define PIN_EN 11
#define PIN_STEP 5
#define PIN_DIR 4
#define PIN_RC_FRONT 3
#define PIN_RC_BACK 12

// ---------- Tiempos ----------
#define KEY_DELAY 300
#define STEPPER_TIMEOUT 500
#define PRC_CANCEL_TIMEOUT 3000
#define SCR_TIMEOUT 30000
#define KEYDOWN_TIMEOUT 400
#define MILLISECONDS 1000
#define MICRON_IN_STEP 40

#define EMPTY_EPROM 255
#define NOT_EMPTY_EPROM 0

enum Button : int8_t
{
    NO_PUSH = -1,
    PUSH_LEFT = A2,
    PUSH_DOWN = A1,
    PUSH_RIGHT = A0
};

ParamValues pValues;
ScreenMenu screenMenu(&pValues);
SliderRail sliderRail(PIN_RC_FRONT, PIN_RC_BACK,
                      PIN_M0, PIN_M1, PIN_M2,
                      PIN_EN, PIN_DIR, PIN_STEP);
CameraShutter cameraShutter(PIN_SHUTTER);

unsigned long lastMillis = 0;
unsigned long lastMillisAbort = 0;
unsigned long lastMillisInactive = 0;
unsigned long lastMillisStepperInactive = 0;
unsigned long lastMillisKeydownInactive = 0;
uint16_t movSpeed = 1;
uint8_t decDelayKeydown = 1;
Button pushButton = NO_PUSH;

void EEPROMWriteInt(int address, uint16_t value);
uint16_t EEPROMReadInt(int address);
void loadParamValues();
void saveParamValues();
void endProcess();
void returnCarriagePosition();
bool moveCarriage(Direction dir, uint16_t hits);
void preparePhoto();
void takePhoto();
void setWorkingParameters();
Button readButtons();
void delayByContinuousKeydown();

// Se ejecuta una sola vez al encender o reiniciar el Arduino.
void setup()
{
    Serial.begin(115200);

    pinMode(PUSH_LEFT, INPUT);
    pinMode(PUSH_DOWN, INPUT);
    pinMode(PUSH_RIGHT, INPUT);

    loadParamValues();
    pValues.nPhotosCounter = pValues.nPhotos;
    screenMenu.SetStartViewMode();
    sliderRail.Off();
}

// Se repite continuamente mientras el Arduino está encendido.
void loop()
{
    pushButton = readButtons();

    if (pushButton != NO_PUSH)
    {
        lastMillisInactive = millis();

        if (!screenMenu.WakeUp())
        {
            if (screenMenu.IsViewMode() && pushButton == PUSH_LEFT)
            {
                screenMenu.MoveLeft();
            }
            else if (screenMenu.IsViewMode() && pushButton == PUSH_RIGHT)
            {
                screenMenu.MoveRight();
            }
            else if (screenMenu.IsEditMode() && pushButton == PUSH_LEFT)
            {
                lastMillisKeydownInactive = millis();

                ScreenView view = screenMenu.GetView();
                if (view == CONFIG_NUM_PHOTOS && pValues.nPhotos > pValues.nPhotosMin)
                    pValues.nPhotos--;
                else if (view == CONFIG_DISTANCE && pValues.distance > pValues.distanceMin)
                    pValues.distance--;
                else if (view == CONFIG_INTERVAL && pValues.interval > pValues.intervalMin)
                    pValues.interval -= pValues.intervalInc;
                else if (view == CONFIG_NF && pValues.nf > pValues.nfMin)
                    pValues.nf--;
                else if (view == CONFIG_SHUTTER_SPEED && pValues.shutterSpeed > pValues.shutterSpeedMin)
                    pValues.shutterSpeed--;
                else if (view == CONFIG_SENSOR_SIZE && pValues.sensor > pValues.sensorMin)
                    pValues.sensor--;
                else if (view == CONFIG_MAGNIFICATION && pValues.magnification > pValues.magnificationMin)
                    pValues.magnification--;
                else if (view == CONFIG_MIRROR_LOCK_UP && pValues.MLU > pValues.MLUMin)
                    pValues.MLU--;
                else if (view == MOVE_CARRIAGE)
                    moveCarriage(BACK, 1);
                else if (view == FOCUS)
                    moveCarriage(BACK, 1);
                else if (view == FACTORY_RESET)
                {
                    pValues = ParamValues();
                    screenMenu.SetViewMode();
                }

                pValues.nPhotosCounter = pValues.nPhotos;
                screenMenu.Refresh();
            }
            else if (screenMenu.IsEditMode() && pushButton == PUSH_RIGHT)
            {
                lastMillisKeydownInactive = millis();

                ScreenView view = screenMenu.GetView();
                if (view == CONFIG_NUM_PHOTOS && pValues.nPhotos < pValues.nPhotosMax)
                    pValues.nPhotos++;
                else if (view == CONFIG_DISTANCE && pValues.distance < pValues.distanceMax)
                    pValues.distance++;
                else if (view == CONFIG_INTERVAL && pValues.interval < pValues.intervalMax)
                    pValues.interval += pValues.intervalInc;
                else if (view == CONFIG_NF && pValues.nf < pValues.nfMax)
                    pValues.nf++;
                else if (view == CONFIG_SHUTTER_SPEED && pValues.shutterSpeed < pValues.shutterSpeedMax)
                    pValues.shutterSpeed++;
                else if (view == CONFIG_SENSOR_SIZE && pValues.sensor < pValues.sensorMax)
                    pValues.sensor++;
                else if (view == CONFIG_MAGNIFICATION && pValues.magnification < pValues.magnificationMax)
                    pValues.magnification++;
                else if (view == CONFIG_MIRROR_LOCK_UP && pValues.MLU < pValues.MLUMax)
                    pValues.MLU++;
                else if (view == MOVE_CARRIAGE)
                    moveCarriage(FRONT, 1);
                else if (view == FOCUS)
                    moveCarriage(FRONT, 1);
                else if (view == FACTORY_RESET)
                {
                    pValues = ParamValues();
                    screenMenu.SetViewMode();
                }

                pValues.nPhotosCounter = pValues.nPhotos;
                screenMenu.Refresh();
            }
            else if (pushButton == PUSH_DOWN)
            {
                if (screenMenu.IsErrorMode())
                {
                    endProcess();
                }
                else if (screenMenu.IsEditMode())
                {
                    saveParamValues();
                    screenMenu.SetViewMode();
                    if (screenMenu.IsSlideMode())
                        sliderRail.Off();
                    screenMenu.Refresh();
                }
                else if (screenMenu.IsViewMode())
                {
                    if (screenMenu.IsStartView())
                    {
                        if (sliderRail.HasError())
                        {
                            screenMenu.SetCarriageErrorMode();
                        }
                        else
                        {
                            setWorkingParameters();
                            cameraShutter.Restart();
                            screenMenu.SetRunningRunMode();
                        }
                    }
                    else if (screenMenu.IsEditable())
                    {
                        screenMenu.SetEditMode();
                        screenMenu.Refresh();
                    }
                }
                else if (screenMenu.IsRunMode())
                {
                    if (screenMenu.GetView() == RUNNING)
                    {
                        lastMillisAbort = millis();
                        screenMenu.SetAbortRunMode();
                    }
                    else if (screenMenu.IsAbortedView())
                    {
                        endProcess();
                    }
                    else if (screenMenu.IsEnded())
                    {
                        pValues.nPhotosCounter = pValues.nPhotos;
                        screenMenu.SetStartViewMode();
                    }
                }
            }
        }

        ScreenView view = screenMenu.GetView();
        if (screenMenu.IsEditMode() && (view == MOVE_CARRIAGE || view == FOCUS))
            delay(KEY_DELAY);
        else
            delayByContinuousKeydown();
    }

    unsigned long ms = millis();

    if (lastMillisInactive != 0 && ms - lastMillisInactive > SCR_TIMEOUT)
    {
        screenMenu.SetNoBacklight();
        lastMillisInactive = 0;
    }

    if (lastMillisAbort != 0 && ms - lastMillisAbort > PRC_CANCEL_TIMEOUT)
    {
        screenMenu.SetRunningView();
        lastMillisAbort = 0;
    }

    if (screenMenu.IsEditMode() && lastMillisStepperInactive != 0 &&
        ms - lastMillisStepperInactive > STEPPER_TIMEOUT)
    {
        sliderRail.Off();
        lastMillisStepperInactive = 0;
    }

    if (lastMillisKeydownInactive != 0 && screenMenu.IsEditMode() &&
        ms - lastMillisKeydownInactive > KEYDOWN_TIMEOUT)
    {
        lastMillisKeydownInactive = 0;
        decDelayKeydown = 1;
    }

    if (screenMenu.IsRunning())
    {
        if (cameraShutter.GetPhase() == PREPARE)
        {
            preparePhoto();
            lastMillis = millis();
            cameraShutter.Next();
        }

        if (cameraShutter.GetPhase() == TAKE &&
            millis() - lastMillis > pValues.interval)
        {
            takePhoto();
            pValues.nPhotosCounter--;

            if (pValues.nPhotosCounter == 0)
                endProcess();

            screenMenu.RefreshRunningView();
            cameraShutter.Next();
        }

        if (cameraShutter.GetPhase() == WAIT &&
            millis() - (lastMillis + MILLISECONDS / SHUTTER_SPEED[pValues.shutterSpeed]) > pValues.interval)
        {
            cameraShutter.Next();
        }
    }
}

// Convierte la señal eléctrica de los botones en una acción identificable.
Button readButtons()
{
    if (digitalRead(PUSH_LEFT) == HIGH) return PUSH_LEFT;
    if (digitalRead(PUSH_DOWN) == HIGH) return PUSH_DOWN;
    if (digitalRead(PUSH_RIGHT) == HIGH) return PUSH_RIGHT;
    return NO_PUSH;
}

// Reduce el retraso al mantener pulsada una tecla en modo edición.
void delayByContinuousKeydown()
{
    uint16_t timeDelayed = KEY_DELAY;

    if (screenMenu.IsEditMode())
    {
        decDelayKeydown += (decDelayKeydown >= KEY_DELAY) ? 0 : 10;
        timeDelayed = timeDelayed - decDelayKeydown;
        if (timeDelayed < 0) timeDelayed = 0;
    }

    delay(timeDelayed);
}

// Calcula profundidad de campo, fotos necesarias y desplazamiento del carril.
void setWorkingParameters()
{
    double magnification = double(pValues.magnification) / 10.0;
    double f = atof(NF[pValues.nf]);

    Photocalc photocalc(magnification, f,
                        sensors[pValues.sensor].CoC,
                        0.75, 32);

    double dof = photocalc.GetDoF();

    if (pValues.distance != 0)
    {
        pValues.nPhotos = photocalc.GetNumberPhotosByDistance(pValues.distance);
        pValues.nPhotosCounter = pValues.nPhotos;
    }

    movSpeed = photocalc.GetMicroStepsByDoF(MICRON_IN_STEP);
    if (movSpeed == 0) movSpeed = 1;

    sliderRail.SetPrecision(31);
}

// Mueve el carril y levanta el espejo si está configurado.
void preparePhoto()
{
    if (!moveCarriage(FRONT, movSpeed))
    {
        screenMenu.SetEOCErrorMode();
        return;
    }

    sliderRail.Off();

    if (pValues.MLU == 1)
        cameraShutter.UpMirror();
}

// Ordena a la cámara realizar una captura.
void takePhoto()
{
    cameraShutter.TakePhoto();
}

// Selecciona la precisión y mueve el carril comprobando los finales de carrera.
bool moveCarriage(Direction dir, uint16_t hits)
{
    bool moved;

    if (screenMenu.IsMovingCarriage())
        sliderRail.SetPrecision(1);
    else if (screenMenu.IsFocussing())
        sliderRail.SetPrecision(31);

    moved = sliderRail.Move(dir, hits);
    lastMillisStepperInactive = millis();
    return moved;
}

// Finaliza el proceso y devuelve el carril a su posición inicial.
void endProcess()
{
    lastMillisAbort = 0;
    screenMenu.SetEndingView();
    returnCarriagePosition();
    sliderRail.Off();
    screenMenu.SetEndedView();
}

// Convierte el recorrido realizado en pasos completos y micro-pasos hacia atrás.
void returnCarriagePosition()
{
    uint16_t totalPhotos = pValues.nPhotos - pValues.nPhotosCounter;
    double mmStep = double(MICRON_IN_STEP) / 1000;
    double mmMicroStep = mmStep / 32;
    double mmTotal = double(totalPhotos) * double(movSpeed) * mmMicroStep;
    double steps = mmTotal / mmStep;

    uint16_t wholeSteps = floor(steps);
    sliderRail.SetPrecision(1);
    moveCarriage(BACK, wholeSteps);

    uint16_t wholeMicrosteps =
        (mmTotal - mmStep * wholeSteps) / mmMicroStep;

    sliderRail.SetPrecision(31);
    moveCarriage(BACK, wholeMicrosteps);
}

// Guarda un valor entero usando los dos bytes disponibles en EEPROM.
void EEPROMWriteInt(int address, uint16_t value)
{
    EEPROM.write(address, value & 0xFF);
    EEPROM.write(address + 1, (value >> 8) & 0xFF);
}

// Reconstruye un valor entero leyendo dos bytes consecutivos de EEPROM.
uint16_t EEPROMReadInt(int address)
{
    uint8_t lowByte = EEPROM.read(address);
    uint8_t highByte = EEPROM.read(address + 1);
    return lowByte | (uint16_t(highByte) << 8);
}

// Carga los ajustes guardados; si está vacío, guarda los valores predeterminados.
void loadParamValues()
{
    if (EEPROM.read(0) != EMPTY_EPROM)
    {
        pValues.nPhotos = EEPROMReadInt(pValues.nPhotosDirMem);
        pValues.distance = EEPROMReadInt(pValues.distanceDirMem);
        pValues.interval = EEPROMReadInt(pValues.intervalDirMem);
        pValues.MLU = EEPROMReadInt(pValues.MLUDirMem);
        pValues.nf = EEPROMReadInt(pValues.nfDirMem);
        pValues.shutterSpeed = EEPROMReadInt(pValues.shutterSpeedDirMem);
        pValues.sensor = EEPROMReadInt(pValues.sensorDirMem);
        pValues.magnification = EEPROMReadInt(pValues.magnificationDirMem);
    }
    else
    {
        saveParamValues();
    }
}

// Guarda todos los ajustes actuales en EEPROM para conservarlos al reiniciar.
void saveParamValues()
{
    EEPROMWriteInt(pValues.nPhotosDirMem, pValues.nPhotos);
    EEPROMWriteInt(pValues.distanceDirMem, pValues.distance);
    EEPROMWriteInt(pValues.intervalDirMem, pValues.interval);
    EEPROMWriteInt(pValues.MLUDirMem, pValues.MLU);
    EEPROMWriteInt(pValues.nfDirMem, pValues.nf);
    EEPROMWriteInt(pValues.shutterSpeedDirMem, pValues.shutterSpeed);
    EEPROMWriteInt(pValues.sensorDirMem, pValues.sensor);
    EEPROMWriteInt(pValues.magnificationDirMem, pValues.magnification);
    EEPROM.write(0, NOT_EMPTY_EPROM);
}
