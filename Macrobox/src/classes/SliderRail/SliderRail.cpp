#include <Arduino.h>

#include "SliderRail.h"

SliderRail::SliderRail(uint8_t lsFront, uint8_t lsBack,
                       uint8_t m0, uint8_t m1, uint8_t m2,
                       uint8_t enable, uint8_t dir, uint8_t step)
    : m_stepper(m0, m1, m2, enable, dir, step),
      m_lsFront(lsFront),
      m_lsBack(lsBack)
{
}

void SliderRail::Begin()
{
    pinMode(this->m_lsFront, INPUT);
    pinMode(this->m_lsBack, INPUT);
    this->m_stepper.Begin();
}

bool SliderRail::Move(Direction dir, uint16_t hits)
{
    if (dir == FRONT)
        this->m_stepper.SetClockwise();
    else
        this->m_stepper.SetAntiClockwise();

    for (uint16_t i = 0; i < hits; i++)
    {
        if (!this->CanMove(dir))
        {
            Serial.println(F("Imposible mover: final de carrera"));
            this->m_stepper.Off();
            return false;
        }

        this->m_stepper.Move();

        if (!this->CanMove(dir))
        {
            Serial.println(F("Imposible mover: final de carrera"));
            this->m_stepper.Off();
            return false;
        }
    }

    return true;
}

bool SliderRail::CanMove(Direction dir)
{
    return (dir == FRONT && digitalRead(this->m_lsFront) == HIGH) ||
           (dir == BACK && digitalRead(this->m_lsBack) == HIGH);
}

void SliderRail::SetPrecision(uint8_t precission)
{
    this->m_stepper.SetPrecission(precission);
}

void SliderRail::On()
{
    this->m_stepper.On();
}

void SliderRail::Off()
{
    this->m_stepper.Off();
}

bool SliderRail::HasError()
{
    return digitalRead(this->m_lsFront) == LOW &&
           digitalRead(this->m_lsBack) == LOW;
}
