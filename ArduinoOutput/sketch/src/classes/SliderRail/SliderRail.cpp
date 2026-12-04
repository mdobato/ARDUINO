#line 1 "D:\\ARDUINO\\Macrobox\\src\\classes\\SliderRail\\SliderRail.cpp"
#include "SliderRail.h"

SliderRail::SliderRail(uint8_t lsFront, uint8_t lsBack, uint8_t m0, uint8_t m1, uint8_t m2, uint8_t enable, uint8_t dir, uint8_t step)
{
    this->m_stepper = &SimpleStepper(m0, m1, m2, enable, dir, step);
    this->m_lsFront = lsFront;
    this->m_lsBack = lsBack;

    pinMode(lsFront, INPUT);      // Final carrera frontal
    pinMode(lsBack, INPUT);       // Final carrera trasero
}

bool SliderRail::Move(Direction dir, uint16_t hits)
{  
    bool canMove = true;

    // Establecer sentido    
    if (dir == FRONT) this->m_stepper->SetClockwise();
    else this->m_stepper->SetAntiClockwise();

    // realizar movimiento
    for (int i = 0; i < hits; i++)
    {
        if (this->CanMove(dir))
        {
            this->m_stepper->Move();
        }
        else
        {
            Serial.println(F("Imposible mover: final de carrera"));
            this->m_stepper->Off();
            canMove = false;
            break;
        }
    }
    return canMove;
}

bool SliderRail::CanMove(Direction dir)
{
    return (dir == FRONT && digitalRead(this->m_lsFront) == HIGH) || (dir == BACK && digitalRead(this->m_lsBack) == HIGH);
}

void SliderRail::SetPrecision(uint8_t precission)
{
    this->m_stepper->SetPrecission(precission);
}

void SliderRail::On()
{
    this->m_stepper->On();
}

void SliderRail::Off()
{
    this->m_stepper->Off();
}

bool SliderRail::HasError()
{
    return (digitalRead(this->m_lsFront) == LOW) && (digitalRead(this->m_lsBack) == LOW);
}
