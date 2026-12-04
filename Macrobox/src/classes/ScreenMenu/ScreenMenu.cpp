#include "ScreenMenu.h"

ScreenMenu::ScreenMenu(ParamValues *paramValues)
{
    this->lcd = new LiquidCrystal_I2C(SCR_ADDR, SCR_COLS, SCR_ROWS);
    this->pValues = paramValues;
    this->mode = VIEW;
    this->view = START;
    this->backLightStatus = HIGH;
}

void ScreenMenu::Begin()
{
    this->lcd->init();
    this->lcd->backlight();
}

void ScreenMenu::SetStartViewMode()
{
    this->view = START;
    this->mode = VIEW;
    this->start();
}

void ScreenMenu::SetAbortRunMode()
{
    this->mode = RUN;
    this->view = ABORT;
    this->abort();
}

void ScreenMenu::SetCarriageErrorMode()
{
    this->mode = ERROR;
    this->view = CARRIAGE_ERROR;
    this->error002();
}

void ScreenMenu::SetEOCErrorMode()
{
    this->mode = ERROR;
    this->view = EOC_ERROR;
    this->error001();
}

void ScreenMenu::SetViewMode()
{
    this->mode = VIEW;
    this->NoBlink();
}

void ScreenMenu::SetEditMode()
{
    this->mode = EDIT;
    this->Blink();
}

void ScreenMenu::SetAbortView()
{
    this->view = ABORT;
    this->abort();
}


void ScreenMenu::SetRunningRunMode()
{
    this->mode = RUN;
    this->view = RUNNING;
    this->running(FULL_REFRESH);
}

void ScreenMenu::RefreshRunningView()
{
    this->running();    
}

void ScreenMenu::SetEndingView()
{
    this->ending();
}

void ScreenMenu::SetEndedView()
{
    this->view = END;
    this->end();
}

void ScreenMenu::SetRunningView()
{
    this->view = RUNNING;
    this->running();
}

void ScreenMenu::SetBacklight()
{
    this->backLightStatus = HIGH;
    this->lcd->backlight();
}

void ScreenMenu::SetNoBacklight()
{
    this->backLightStatus = LOW;
    this->lcd->noBacklight();
}

void ScreenMenu::Refresh()
{
    switch (this->view)
    {
    case START:
        start();
        break;
    case RUNNING:
        running();
        break;
    case ABORT:
        abort();
        break;
    case END:
        end();
        break;
    case CONFIG_NUM_PHOTOS:
        configNumPhotos();
        break;
    case CONFIG_DISTANCE:
        configDistance();
        break;
    case CONFIG_INTERVAL:
        configInterval();
        break;
    case CONFIG_NF:
        configNF();
        break;
    case CONFIG_SHUTTER_SPEED:
        configShutterSpeed();
        break;
    case CONFIG_SENSOR_SIZE:
        configSensorSize();
        break;
    case CONFIG_MAGNIFICATION:
        configMagnification();
        break;
    case CONFIG_MIRROR_LOCK_UP:
        configMLU();
        break;
    case MOVE_CARRIAGE:
        configDistCarriage();
        break;
    case FOCUS:
        configFocus();
        break;
    case FACTORY_RESET:
        factoryReset();
        break;
    case VERSION:
        displayVersion();
        break;
    case EOC_ERROR:
        error001();
        break;
    case CARRIAGE_ERROR:
        error002();
        break;
    }
}

ScreenMode ScreenMenu::GetMode()
{
    return this->mode;
}

ScreenView ScreenMenu::GetView()
{
    return this->view;
}


void ScreenMenu::MoveLeft()
{
    this->view = (ScreenView)((uint8_t)this->view - 1);
    if (this->view == MIN)
        this->view = (ScreenView)((uint8_t)MAX - 1);
    this->Refresh();
}

void ScreenMenu::MoveRight()
{
    this->view = (ScreenView)((uint8_t)this->view + 1);
    if (this->view == MAX)
        this->view = (ScreenView)((uint8_t)MIN + 1);
    this->Refresh();
}

bool ScreenMenu::WakeUp()
{
    if (this->backLightStatus == LOW)
    {
        backLightStatus = HIGH;
        Serial.println(F("Retroiluminación del display activada"));
        this->lcd->backlight();
        return true;
    }
    return false;
}

void ScreenMenu::Blink()
{
    this->lcd->blink();
}

void ScreenMenu::NoBlink()
{
    this->lcd->noBlink();
}

bool ScreenMenu::IsBackLightOn()
{
    return (this->backLightStatus == HIGH);
}
bool ScreenMenu::IsEditable()
{
    return (((this->view != CONFIG_NUM_PHOTOS) || (this->view == CONFIG_NUM_PHOTOS && pValues->distance == 0)) // si se ha configurado distancia, no se puede editar número de fotos
            && this->view != VERSION);
}
bool ScreenMenu::IsStartView()
{
    return (this->view == START);
}
bool ScreenMenu::IsSlideMode()
{
    return (this->view == MOVE_CARRIAGE || this->view == FOCUS);
}
bool ScreenMenu::IsMovingCarriage()
{
    return (this->view == MOVE_CARRIAGE);
}
bool ScreenMenu::IsFocussing()
{
    return (this->view == FOCUS);
}
bool ScreenMenu::IsViewMode()
{
    return (this->mode == VIEW);
}
bool ScreenMenu::IsEditMode()
{
    return (this->mode == EDIT);
}
bool ScreenMenu::IsRunMode()
{
    return (this->mode == RUN);
}
bool ScreenMenu::IsErrorMode()
{
    return (this->mode == ERROR);
}
bool ScreenMenu::IsRunning()
{
    return (this->mode == RUN && this->view != END);
}
bool ScreenMenu::IsAbortedView()
{
    return (this->view == ABORT);
}
bool ScreenMenu::IsFactoryReset()
{
    return (this->view == FACTORY_RESET);
}
bool ScreenMenu::IsEnded()
{
    return (this->view == END);
}
bool ScreenMenu::IsConfigNunPhotos()
{
    return (this->view == CONFIG_NUM_PHOTOS);
}
bool ScreenMenu::IsVersion()
{
    return (this->view == VERSION);
}

void ScreenMenu::start()
{
    lcd->clear();
    lcd->setCursor(0, 0);
    lcd->print(F(APP_NAME));
    lcd->setCursor(0, 1);
    lcd->print(F("  - Empezar -"));
}

void ScreenMenu::running(bool fullRefresh)
{
    Serial.print(F("this->pValues->nPhotosCounter: ")); Serial.println(this->pValues->nPhotosCounter);
    if (fullRefresh) //((this->pValues->nPhotosCounter == this->pValues->nPhotos) || this->view == ABORT)
    {
        lcd->clear();
        lcd->setCursor(0, 0);
        lcd->print(F(" En proceso..."));
        lcd->setCursor(0, 1);
        lcd->print(F("Restan:"));
    }

    LCDprintValue(this->pValues->nPhotosCounter);
}

void ScreenMenu::end()
{
    lcd->clear();
    lcd->setCursor(0, 0);
    lcd->print(F("    Proceso"));
    lcd->setCursor(0, 1);
    lcd->print(F("  Finalizado!"));
}

void ScreenMenu::ending()
{
    if (this->mode == RUN)
    {
        lcd->clear();
        lcd->setCursor(0, 0);
        lcd->print(F("  Finalizando"));
        lcd->setCursor(0, 1);
        lcd->print(F("    Espere ..."));
    }
}

void ScreenMenu::error001()
{
    lcd->clear();
    lcd->setCursor(0, 0);
    lcd->print(F("    Error-001:"));
    lcd->setCursor(0, 1);
    lcd->print(F("Final de carrera"));
}

void ScreenMenu::error002()
{
    lcd->clear();
    lcd->setCursor(0, 0);
    lcd->print(F("    Error-002:"));
    lcd->setCursor(0, 1);
    lcd->print(F("Fallo del carril"));
}

void ScreenMenu::abort()
{
    if (this->mode == RUN)
    {
        lcd->clear();
        lcd->setCursor(0, 0);
        lcd->print(F(" - Detener? -"));
    }
}

void ScreenMenu::configNumPhotos()
{
    if (this->mode == VIEW)
    {
        lcd->clear();
        lcd->setCursor(0, 0);
        lcd->print(F("Num. fotos (ud)"));
        lcd->setCursor(0, 1);
        lcd->print(F("Valor:"));
    }
    if (this->pValues->distance == 0)
        LCDprintValue(this->pValues->nPhotos);
    else
        LCDprintValue(F("Auto"));
}

void ScreenMenu::configDistance()
{
    if (this->mode == VIEW)
    {
        lcd->clear();
        lcd->setCursor(0, 0);
        lcd->print(F("Distancia (mm)"));
        lcd->setCursor(0, 1);
        lcd->print(F("Valor:"));
    }
    if (this->pValues->distance == 0)
        LCDprintValue(F("Off"));
    else
        LCDprintValue("  " + String(this->pValues->distance));
}

void ScreenMenu::configInterval()
{
    if (this->mode == VIEW)
    {
        lcd->clear();
        lcd->setCursor(0, 0);
        lcd->print(F("Intervalo (ms)"));
        lcd->setCursor(0, 1);
        lcd->print(F("Valor:"));
    }
    LCDprintValue(this->pValues->interval);
}

void ScreenMenu::configDistCarriage()
{
    if (this->mode == VIEW)
    {
        lcd->clear();
        lcd->setCursor(0, 0);
        lcd->print(F("Desplazamiento"));
        lcd->setCursor(0, 1);
        lcd->print(F("Modo manual"));
    }
}

void ScreenMenu::configMLU()
{
    if (this->mode == VIEW)
    {
        lcd->clear();
        lcd->setCursor(0, 0);
        lcd->print(F("Bloqueo espejo"));
        lcd->setCursor(0, 1);
        lcd->print(F("Valor:"));
    }
    LCDprintValue((this->pValues->MLU == 0) ? F("Off") : F("On "));
}

void ScreenMenu::configNF()
{
    if (this->mode == VIEW)
    {
        lcd->clear();
        lcd->setCursor(0, 0);
        lcd->print(F("Apertura (f)"));
        lcd->setCursor(0, 1);
        lcd->print(F("Valor:"));
    }
    String numF = NF[this->pValues->nf];
    numF.replace('.', ',');
    LCDprintValue("  " + numF);
}

void ScreenMenu::configShutterSpeed()
{
    if (this->mode == VIEW)
    {
        lcd->clear();
        lcd->setCursor(0, 0);
        lcd->print(F("Velocidad (s)"));
        lcd->setCursor(0, 1);
        lcd->print(F("Valor:"));
    }
    uint16_t sSpeed = SHUTTER_SPEED[this->pValues->shutterSpeed];
    String separator = (this->pValues->shutterSpeed > 0) ? " 1/" : "   ";
    String strSpeed = separator + String(sSpeed);
    LCDprintValue(strSpeed);
}

void ScreenMenu::configSensorSize()
{
    if (this->mode == VIEW)
    {
        lcd->clear();
        lcd->setCursor(0, 0);
        lcd->print(F("Formato sensor"));
        lcd->setCursor(0, 1);
        lcd->print(F("Valor:"));
    }
    LCDprintValue("  " + String(sensors[this->pValues->sensor].Name));
}

void ScreenMenu::configMagnification()
{
    if (this->mode == VIEW)
    {
        lcd->clear();
        lcd->setCursor(0, 0);
        lcd->print(F("Aumento (m)"));
        lcd->setCursor(0, 1);
        lcd->print(F("Valor:"));
    }
    String decimalMagnification = "  " + String(double(this->pValues->magnification / 10.0), 1) + "x";
    decimalMagnification.replace('.', ',');
    LCDprintValue(decimalMagnification);
}

void ScreenMenu::configFocus()
{
    if (this->mode == VIEW)
    {
        lcd->clear();
        lcd->setCursor(0, 0);
        lcd->print(F("Enfoque"));
        lcd->setCursor(0, 1);
        lcd->print(F("Modo manual"));
    }
}

void ScreenMenu::factoryReset()
{
    if (this->mode == VIEW)
    {
        lcd->clear();
        lcd->setCursor(0, 0);
        lcd->print(F("Restablecer"));
        lcd->setCursor(0, 1);
        lcd->print(F("valores"));
    }
    else
    {
        LCDprintValue(F("<-Volver | Ok->"));
    }
}

void ScreenMenu::displayVersion()
{
    if (this->mode == VIEW)
    {
        lcd->clear();
        lcd->setCursor(0, 0);
        lcd->print(F("Version"));
        lcd->setCursor(0, 1);
        lcd->print(F("Valor: "));
        LCDprintValue(String(COMPILATION_VERSION));
    }
}

void ScreenMenu::LCDprintValue(unsigned int value)
{
    lcd->setCursor(SCR_COLS - String(value).length() - 2, 1);
    lcd->print(" ");
    lcd->setCursor(SCR_COLS - String(value).length() - 1, 1);
    lcd->print(value);
}

void ScreenMenu::LCDprintValue(String value)
{
    lcd->setCursor(SCR_COLS - value.length() - 2, 1);
    lcd->print(" ");
    lcd->setCursor(SCR_COLS - value.length() - 1, 1);
    lcd->print(value);
}
