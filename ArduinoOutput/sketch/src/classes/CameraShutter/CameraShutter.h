#line 1 "D:\\ARDUINO\\Macrobox\\src\\classes\\CameraShutter\\CameraShutter.h"
#ifndef CAMERASHUTTER_H
#define CAMERASHUTTER_H

#include <Arduino.h>

#define SHUTTER_DELAY 100       // Duración de la activación

enum Photosequence : uint8_t
{
    PREPARE = 0,
    TAKE = 1,
    WAIT = 2
};
struct Photophase
{
    Photosequence PSec = PREPARE;
    void Next()
    {
        if (PSec == WAIT)
            PSec = PREPARE;
        else
            PSec = (Photosequence)((uint8_t)PSec + 1);
    }
    void Restart()
    {
        PSec = PREPARE;
    }
};

class CameraShutter
{

    private:

        double m_shutter;
        Photophase m_phase;

    public:


        // Constructor
        CameraShutter(uint8_t shutter);

        Photosequence GetPhase();

        void Next();

        void Restart();

        void UpMirror();

        void TakePhoto();


};


#endif