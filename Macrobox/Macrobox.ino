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
#include "src/config/Config.h"

enum Button : int8_t
{
    NO_PUSH = -1,
    PUSH_LEFT = Config::Pins::buttonLeft,
    PUSH_DOWN = Config::Pins::buttonDown,
    PUSH_RIGHT = Config::Pins::buttonRight
};

ParamValues pValues;
ScreenMenu screenMenu(&pValues);
SliderRail sliderRail(Config::Pins::rcFront, Config::Pins::rcBack,
                      Config::Pins::m0, Config::Pins::m1, Config::Pins::m2,
                      Config::Pins::enable, Config::Pins::dir, Config::Pins::step);
CameraShutter cameraShutter(Config::Pins::shutter);

unsigned long lastMillis = 0;
unsigned long lastMillisAbort = 0;
unsigned long lastMillisInactive = 0;
unsigned long lastMillisStepperInactive = 0;
unsigned long lastMillisKeydownInactive = 0;
uint16_t movSpeed = 1;
uint16_t decDelayKeydown = 1;
Button pushButton = NO_PUSH;

void EEPROMWriteInt(int address, uint16_t value);
uint16_t EEPROMReadInt(int address);
void loadParamValues();
void saveParamValues();
void endProcess();
void returnCarriagePosition();
bool moveCarriage(Direction dir, uint16_t hits);
bool preparePhoto();
void takePhoto();
void setWorkingParameters();
Button readButtons();
void delayByContinuousKeydown();

// Se ejecuta una sola vez al encender o reiniciar el Arduino.
void setup()
{
    Serial.begin(Config::Communication::serialBaudRate);

    pinMode(PUSH_LEFT, INPUT);
    pinMode(PUSH_DOWN, INPUT);
    pinMode(PUSH_RIGHT, INPUT);

    sliderRail.Begin();
    cameraShutter.Begin();
    screenMenu.Begin();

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
        {
            if (pushButton == PUSH_DOWN)
                delay(Config::Timing::keyDelay);
        }
        else
            delayByContinuousKeydown();
    }

    unsigned long ms = millis();

    if (lastMillisInactive != 0 && ms - lastMillisInactive > Config::Timing::screenTimeout)
    {
        screenMenu.SetNoBacklight();
        lastMillisInactive = 0;
    }

    if (lastMillisAbort != 0 && ms - lastMillisAbort > Config::Timing::processCancelTimeout)
    {
        screenMenu.SetRunningView();
        lastMillisAbort = 0;
    }

    if (screenMenu.IsEditMode() && lastMillisStepperInactive != 0 &&
        ms - lastMillisStepperInactive > Config::Timing::stepperTimeout)
    {
        sliderRail.Off();
        lastMillisStepperInactive = 0;
    }

    if (lastMillisKeydownInactive != 0 && screenMenu.IsEditMode() &&
        ms - lastMillisKeydownInactive > Config::Timing::keydownTimeout)
    {
        lastMillisKeydownInactive = 0;
        decDelayKeydown = 1;
    }

    if (screenMenu.IsRunning())
    {
        // Check the forward limit throughout the photo sequence.
        if (!sliderRail.CanMove(FRONT))
        {
            sliderRail.Off();
            screenMenu.SetEOCErrorMode();
        }
        else
        {
            if (cameraShutter.GetPhase() == PREPARE)
            {
                if (preparePhoto())
                {
                    lastMillis = millis();
                    Serial.print(F("Espera previa iniciada: intervalo="));
                    Serial.print((unsigned long)pValues.interval);
                    Serial.println(F(" ms"));
                    cameraShutter.Next();
                }
            }

            if (cameraShutter.GetPhase() == TAKE &&
                (millis() - lastMillis) >= pValues.interval)
            {
                Serial.print(F("Espera previa completada: transcurrido="));
                Serial.print((unsigned long)(millis() - lastMillis));
                Serial.println(F(" ms; inicia disparo"));

                lastMillis = millis();
                takePhoto();
                pValues.nPhotosCounter--;
                screenMenu.RefreshRunningView();
                cameraShutter.Next();

                if (pValues.nPhotosCounter == 0)
                {
                    Serial.println(F("Ultima foto: esperando antes de devolver el carril"));
                }
                Serial.println(F("Espera de exposicion iniciada desde el disparo"));

                if (cameraShutter.GetPhase() == WAIT)
                {
                    uint32_t exposureMs =
                        GetShutterExposureMilliseconds(pValues.shutterSpeed);

                    Serial.print(F("Espera posterior solo de exposicion: objetivo="));
                    Serial.print((unsigned long)exposureMs);
                    Serial.println(F(" ms"));
                }
            }

            if (cameraShutter.GetPhase() == WAIT)
            {
                uint32_t exposureWaitMs =
                    GetShutterExposureMilliseconds(pValues.shutterSpeed);
                uint32_t elapsedWaitMs = millis() - lastMillis;

                if (elapsedWaitMs >= exposureWaitMs)
                {
                    Serial.print(F("Espera de exposicion completada: transcurrido="));
                    Serial.print((unsigned long)elapsedWaitMs);
                    Serial.print(F(" ms (objetivo="));
                    Serial.print((unsigned long)exposureWaitMs);
                    Serial.println(F(" ms)"));
                    cameraShutter.Next();

                    if (pValues.nPhotosCounter == 0)
                        endProcess();
                }
            }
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
    uint16_t timeDelayed = Config::Timing::keyDelay;

    if (screenMenu.IsEditMode())
    {
        if (decDelayKeydown < Config::Timing::keyDelay)
        {
            decDelayKeydown += 10;
            if (decDelayKeydown > Config::Timing::keyDelay)
                decDelayKeydown = Config::Timing::keyDelay;
        }

        timeDelayed = Config::Timing::keyDelay - decDelayKeydown;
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

    movSpeed = photocalc.GetMicroStepsByDoF(Config::micronInStep);
    if (movSpeed == 0) movSpeed = 1;

    sliderRail.SetPrecision(31);
}

// Mueve el carril y levanta el espejo si está configurado.
bool preparePhoto()
{
    if (!moveCarriage(FRONT, movSpeed))
    {
        screenMenu.SetEOCErrorMode();
        return false;
    }

    sliderRail.Off();

    if (pValues.MLU == 1)
        cameraShutter.UpMirror();

    return true;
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
    double mmStep = double(Config::micronInStep) / 1000;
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
    if (EEPROM.read(0) != Config::emptyEeprom)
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
    EEPROM.write(0, Config::notEmptyEeprom);
}
