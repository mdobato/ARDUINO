#line 1 "D:\\ARDUINO\\Macrobox\\src\\classes\\CameraShutter\\CameraShutter.cpp"
#include "CameraShutter.h"


CameraShutter::CameraShutter(uint8_t shutter)
{
    this->m_shutter = shutter;
    pinMode(shutter, OUTPUT); // Disparador cámara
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
