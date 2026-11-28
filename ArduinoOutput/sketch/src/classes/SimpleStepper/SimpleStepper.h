#line 1 "D:\\ARDUINO\\Macrobox\\src\\classes\\SimpleStepper\\SimpleStepper.h"
#ifndef SIMPLESTEPPER_H
#define SIMPLESTEPPER_H

#include <Arduino.h>

#define MICRON_IN_STEP 40       // micras X paso (200 pasos = 8mm)
#define MICROSTEP_MAX_VALUE 32  // 1/32 de paso, 0,056º
#define SELECT_FULL_STEP 1      // Pasos completos, 1,8º
#define SELECT_MAX_MICROSTEP 31 // 1/32 de paso, 0,056º

class SimpleStepper
{

    private:
        uint8_t m_m0;
        uint8_t m_m1;
        uint8_t m_m2;
        uint8_t m_enable;
        uint8_t m_dir;
        uint8_t m_step;
        uint16_t m_delayMicroSeconds;

    public:
        
        // Constructor
        SimpleStepper(uint8_t m0, uint8_t m1, uint8_t m2, uint8_t enable, uint8_t dir, uint8_t step, uint16_t delayMicroSeconds = 700);

        // Mueve un pulso
        void Move();

        // Establece la precisión del paso (de 1 a 1/32)
        void SetPrecission(uint8_t precission);

        // Sentido horario
        void SetClockwise();

        // Sentido antihorario
        void SetAntiClockwise();

        // Encender
        void On();

        // Apagar
        void Off();
};

#endif

