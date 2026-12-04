#ifndef PHOTOCALC_H
#define PHOTOCALC_H

#include <stdint.h>

class Photocalc
{
private:
    double m_magnification;
    double m_coc;
    double m_f;
    double m_dofSafeReduction;
    double m_microStepSize;

public:
    Photocalc(double magnification, double f, double coc,
              double dofSafeReduction = 0.75, int microStepSize = 32);

    uint16_t GetMicroStepsByDoF(uint16_t micronInStep);
    uint16_t GetNumberPhotosByDistance(double distance);
    double GetDoF();
};

#endif