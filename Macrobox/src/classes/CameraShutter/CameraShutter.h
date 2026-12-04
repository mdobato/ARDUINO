#ifndef CAMERASHUTTER_H
#define CAMERASHUTTER_H

#include <stdint.h>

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

        uint8_t m_shutter;
        Photophase m_phase;

    public:


        // Constructor
        CameraShutter(uint8_t shutter);

        void Begin();

        Photosequence GetPhase();

        void Next();

        void Restart();

        void UpMirror();

        void TakePhoto();


};


#endif