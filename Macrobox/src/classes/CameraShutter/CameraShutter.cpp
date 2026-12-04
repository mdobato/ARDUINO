#include <Arduino.h>

#include "CameraShutter.h"


CameraShutter::CameraShutter(uint8_t shutter)
{
    this->m_shutter = shutter;
}

void CameraShutter::Begin()
{
    digitalWrite(this->m_shutter, LOW);
    pinMode(this->m_shutter, OUTPUT);
}

Photosequence CameraShutter::GetPhase()
{
    return this->m_phase.PSec;
}

void CameraShutter::Next()
{
    this->m_phase.Next();
}

void CameraShutter::Restart()
{
    this->m_phase.Restart();
}

void CameraShutter::UpMirror()
{
    digitalWrite(this->m_shutter, HIGH);
    delay(SHUTTER_DELAY);
    digitalWrite(this->m_shutter, LOW);
    Serial.println(F("Espejo levantado!"));
}

void CameraShutter::TakePhoto()
{
    digitalWrite(this->m_shutter, HIGH);
    delay(SHUTTER_DELAY);
    digitalWrite(this->m_shutter, LOW);
    Serial.println(F("Foto tomada!"));
}
