#line 1 "D:\\ARDUINO\\Macrobox\\src\\classes\\SliderRail\\SliderRail.h"
#ifndef SLIDERRAIL_H
#define SLIDERRAIL_H

#include <Arduino.h>
#include "..\SimpleStepper\SimpleStepper.h"


enum Direction : uint8_t
{
    FRONT,
    BACK
};

class SliderRail
{

    private:

        SimpleStepper *m_stepper;

        // limit switchs
        uint8_t m_lsFront;
        uint8_t m_lsBack;

    public:
        // Constructor
        SliderRail(uint8_t lsFront, uint8_t lsBack, uint8_t m0, uint8_t m1, uint8_t m2, uint8_t enable, uint8_t dir, uint8_t step);

        // Desliza un número de veces (hits) en sentido dir
        bool Move(Direction dir, uint16_t hits = 1u);

        // Comprueba si es posible mover en la dirección
        bool CanMove(Direction dir);

        // Establecer la precisión de cada hit(movimiento)
        void SetPrecision(uint8_t precission);

        // Encender
        void On();

        // Apagar
        void Off();

        // Error en ambos limit switches 
        bool HasError();


};

#endif
