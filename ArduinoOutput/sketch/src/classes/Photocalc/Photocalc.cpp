#line 1 "D:\\ARDUINO\\Macrobox\\src\\classes\\Photocalc\\Photocalc.cpp"
#include "Photocalc.h"

Photocalc::Photocalc(double magnification, double f, double coc){
    this->m_magnification = magnification;
    this->m_coc = coc;
    this->m_f = f;
}

Photocalc::Photocalc(double magnification, double f, double coc, double dofSafeReduction, int microStepSize)
{
    this->m_dofSafeReduction = dofSafeReduction;
    this->m_magnification = magnification;
    this->m_microStepSize = microStepSize;
    this->m_coc = coc;
    this->m_f = f;
}

double Photocalc::GetDoF()
{
    double dof = 2.0 * this->m_coc * this->m_f * ((this->m_magnification + 1.0) / (this->m_magnification * this->m_magnification));
    double dofSafe = dof * this->m_dofSafeReduction;
    return dofSafe;
}

uint16_t Photocalc::GetNumberPhotosByDistance(double distance){
    Serial.println(this->GetDoF(), 3);
    return uint16_t(ceil(distance / this->GetDoF()));
}

uint16_t Photocalc::GetMicroStepsByDoF(uint16_t micronInStep){
    double mmStep = double(micronInStep) / 1000;
    double microStepsInDoF = this->GetDoF() / (mmStep / double(this->m_microStepSize));
    return uint16_t(floor(microStepsInDoF));
}
