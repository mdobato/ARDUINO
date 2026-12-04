#line 1 "D:\\ARDUINO\\Macrobox\\src\\classes\\Photocalc\\Photocalc.h"

#ifndef PHOTOCALC_H
#define PHOTOCALC_H

#include <Arduino.h>

class Photocalc {
    
    private:

        double m_magnification;
        double m_coc;
        double m_f;
        double m_dofSafeReduction;  
        double m_microStepSize;      

    public:

        // Constructor    
        Photocalc(double magnification, double f, double coc);
        Photocalc(double magnification, double f, double coc, double dofSafeReduction = 1.0, int microStepSize = 32);

        // Calcula el nº de micropasos en función del DoF (profundidad de campo) y micras por cada paso
        uint16_t GetMicroStepsByDoF(uint16_t micronInStep);

        // Calcular número de fotos necesarias de acuerdo a la profundidad de campo
        uint16_t GetNumberPhotosByDistance(double distance);

        // Algoritmo de cálculo de la profundidad de campo.
        // Incorpora una reducción segura sobre el cálculo obtenido debido al movimiento mecánico inexacto de los micropasos
        double GetDoF();
};

#endif