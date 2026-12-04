#include <Arduino.h>

#include "SimpleStepper.h"



SimpleStepper::SimpleStepper(uint8_t m0, uint8_t m1, uint8_t m2, uint8_t enable, uint8_t dir, uint8_t step, uint16_t delayMicroSeconds)
{
    this->m_m0 = m0;
    this->m_m1 = m1;
    this->m_m2 = m2;
    this->m_enable = enable;
    this->m_dir = dir;
    this->m_step = step;
    this->m_delayMicroSeconds = delayMicroSeconds;
}

void SimpleStepper::Begin()
{
    digitalWrite(this->m_enable, HIGH);
    digitalWrite(this->m_m0, LOW);
    digitalWrite(this->m_m1, LOW);
    digitalWrite(this->m_m2, LOW);
    digitalWrite(this->m_dir, LOW);
    digitalWrite(this->m_step, LOW);

    // Driver DRV8825
    pinMode(this->m_m0, OUTPUT);
    pinMode(this->m_m1, OUTPUT);
    pinMode(this->m_m2, OUTPUT);
    pinMode(this->m_enable, OUTPUT);
    pinMode(this->m_dir, OUTPUT);
    pinMode(this->m_step, OUTPUT);
}

void SimpleStepper::Move()
{
    this->On();
    digitalWrite(this->m_step, HIGH);
    delayMicroseconds(this->m_delayMicroSeconds);
    digitalWrite(this->m_step, LOW);
    delayMicroseconds(this->m_delayMicroSeconds);
}

void SimpleStepper::SetClockwise()
{
    digitalWrite(this->m_dir, HIGH);
}

void SimpleStepper::SetAntiClockwise()
{
    digitalWrite(this->m_dir, LOW);
}

void SimpleStepper::On()
{
    if (digitalRead(this->m_enable) == HIGH)
    {
        digitalWrite(this->m_enable, LOW);
        Serial.println(F("Motor activado!"));
    }
}

void SimpleStepper::Off()
{
    if (digitalRead(this->m_enable) == LOW)
    {
        digitalWrite(this->m_enable, HIGH);
        Serial.println(F("Motor desactivado!"));
    }
}

void SimpleStepper::SetPrecission(uint8_t precission)
{
    if (precission != 1 && precission != 2 && precission != 3 &&
        precission != 7 && precission != 15 && precission != 31)
    {
        return;
    }

    switch (precission)
    {
    case 1:
        digitalWrite(this->m_m0, LOW);
        digitalWrite(this->m_m1, LOW);
        digitalWrite(this->m_m2, LOW);
        Serial.println(F("Paso 1"));
        break;
    case 2:
        digitalWrite(this->m_m0, HIGH);
        digitalWrite(this->m_m1, LOW);
        digitalWrite(this->m_m2, LOW);
        Serial.println(F("Paso 1/2"));
        break;
    case 3:
        digitalWrite(this->m_m0, LOW);
        digitalWrite(this->m_m1, HIGH);
        digitalWrite(this->m_m2, LOW);
        Serial.println(F("Paso 1/4"));
        break;
    case 7:
        digitalWrite(this->m_m0, HIGH);
        digitalWrite(this->m_m1, HIGH);
        digitalWrite(this->m_m2, LOW);
        Serial.println(F("Paso 1/8"));
        break;
    case 15:
        digitalWrite(this->m_m0, LOW);
        digitalWrite(this->m_m1, LOW);
        digitalWrite(this->m_m2, HIGH);
        Serial.println(F("Paso 1/16"));
        break;
    case 31:
        digitalWrite(this->m_m0, HIGH);
        digitalWrite(this->m_m1, HIGH);
        digitalWrite(this->m_m2, HIGH);
        Serial.println(F("Paso 1/32"));
        break;
    }
}
