#include "Photocalc.h"

#include <cmath>

Photocalc::Photocalc(double magnification, double f, double coc,
                     double dofSafeReduction, int microStepSize)
{
    this->m_magnification = magnification;
    this->m_coc = coc;
    this->m_f = f;
    this->m_dofSafeReduction = dofSafeReduction;
    this->m_microStepSize = microStepSize;
}

double Photocalc::GetDoF()
{
    if (this->m_magnification <= 0.0 ||
        this->m_coc <= 0.0 ||
        this->m_f <= 0.0)
    {
        return 0.0;
    }

    double dof = 2.0 * this->m_coc * this->m_f *
                 ((this->m_magnification + 1.0) /
                  (this->m_magnification * this->m_magnification));

    return dof * this->m_dofSafeReduction;
}

uint16_t Photocalc::GetNumberPhotosByDistance(double distance)
{
    if (distance <= 0.0)
    {
        return 0;
    }

    double dof = this->GetDoF();
    if (dof <= 0.0)
    {
        return 0;
    }

    double numberPhotos = std::ceil(distance / dof);
    if (numberPhotos >= UINT16_MAX)
    {
        return UINT16_MAX;
    }

    return static_cast<uint16_t>(numberPhotos);
}

uint16_t Photocalc::GetMicroStepsByDoF(uint16_t micronInStep)
{
    if (micronInStep == 0 || this->m_microStepSize <= 0)
    {
        return 0;
    }

    double dof = this->GetDoF();
    if (dof <= 0.0)
    {
        return 0;
    }

    double mmStep = static_cast<double>(micronInStep) / 1000.0;
    double microStepsInDoF = dof / (mmStep / this->m_microStepSize);

    if (microStepsInDoF >= UINT16_MAX)
    {
        return UINT16_MAX;
    }

    return static_cast<uint16_t>(std::floor(microStepsInDoF));
}
