#include "Photocalc.h"
#include "../src/classes/AppGlobal/AppGlobal.h"
#include "../src/classes/AppGlobal/EEPROMUtils.h"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <limits>

namespace
{
int failures = 0;

void ExpectNear(double actual, double expected, double tolerance,
                const char *testName)
{
    if (std::fabs(actual - expected) > tolerance)
    {
        std::cerr << "FAIL: " << testName
                  << " - expected " << expected
                  << ", got " << actual << '\n';
        ++failures;
    }
}

void ExpectEqual(uint16_t actual, uint16_t expected,
                 const char *testName)
{
    if (actual != expected)
    {
        std::cerr << "FAIL: " << testName
                  << " - expected " << expected
                  << ", got " << actual << '\n';
        ++failures;
    }
}

void ExpectTrue(bool condition, const char *testName)
{
    if (!condition)
    {
        std::cerr << "FAIL: " << testName << '\n';
        ++failures;
    }
}

void TestPhotocalcDefaultCase()
{
    Photocalc photocalc(1.0, 2.2, 0.03, 0.75, 32);
    ExpectNear(photocalc.GetDoF(), 0.198, 0.001,
               "GetDoF standard calculation");
}

void TestInvalidPhotocalcInputs()
{
    Photocalc zeroMagnification(0.0, 2.2, 0.03, 0.75, 32);
    Photocalc zeroF(1.0, 0.0, 0.03, 0.75, 32);
    Photocalc zeroCoC(1.0, 2.2, 0.0, 0.75, 32);

    ExpectNear(zeroMagnification.GetDoF(), 0.0, 0.000001,
               "Zero magnification");
    ExpectNear(zeroF.GetDoF(), 0.0, 0.000001,
               "Zero aperture");
    ExpectNear(zeroCoC.GetDoF(), 0.0, 0.000001,
               "Zero circle of confusion");
}

void TestSafeReduction()
{
    Photocalc noReduction(1.0, 2.2, 0.03, 1.0, 32);
    Photocalc withReduction(1.0, 2.2, 0.03, 0.75, 32);

    ExpectNear(noReduction.GetDoF() * 0.75,
               withReduction.GetDoF(), 0.000001,
               "Safe reduction equals 75 percent");
}

void TestPhotoCount()
{
    Photocalc standard(1.0, 2.2, 0.03, 0.75, 32);

    ExpectEqual(standard.GetNumberPhotosByDistance(1.0), 6,
                "Distance 1 mm");
    ExpectEqual(standard.GetNumberPhotosByDistance(0.0), 0,
                "Zero distance");
    ExpectEqual(standard.GetNumberPhotosByDistance(-1.0), 0,
                "Negative distance");

    Photocalc invalid(0.0, 2.2, 0.03, 0.75, 32);
    ExpectEqual(invalid.GetNumberPhotosByDistance(10.0), 0,
                "No photos without valid DoF");
}

void TestMicroSteps()
{
    Photocalc standard(1.0, 2.2, 0.03, 0.75, 32);

    ExpectEqual(standard.GetMicroStepsByDoF(40), 158,
                "Standard 40 micron step");
    ExpectEqual(standard.GetMicroStepsByDoF(0), 0,
                "Zero micron step");

    Photocalc large(1.0, 22.0, 0.03, 1.0, 32);
    ExpectEqual(large.GetMicroStepsByDoF(1), UINT16_MAX,
                "Micro-step result is capped");

    Photocalc invalidMicroSteps(1.0, 2.2, 0.03, 0.75, 0);
    ExpectEqual(invalidMicroSteps.GetMicroStepsByDoF(40), 0,
                "Invalid micro-step divisor");
}

void TestParameterCombinations()
{
    Photocalc narrowAperture(1.0, 22.0, 0.03, 0.75, 32);
    Photocalc wideAperture(1.0, 1.0, 0.03, 0.75, 32);
    Photocalc smallSensor(1.0, 2.2, 0.015, 0.75, 32);
    Photocalc highMagnification(20.0, 2.2, 0.03, 0.75, 32);

    ExpectTrue(narrowAperture.GetDoF() > wideAperture.GetDoF(),
                "A larger F-number increases DoF");
    ExpectTrue(smallSensor.GetDoF() < Photocalc(1.0, 2.2, 0.03, 0.75, 32).GetDoF(),
                "A smaller sensor circle of confusion reduces DoF");
    ExpectTrue(highMagnification.GetDoF() <
                Photocalc(1.0, 2.2, 0.03, 0.75, 32).GetDoF(),
                "Greater magnification reduces DoF");

    Photocalc standard(1.0, 2.2, 0.03, 0.75, 32);
    ExpectTrue(standard.GetNumberPhotosByDistance(0.198) >= 1,
                "One DoF segment covers a short distance");
    ExpectEqual(standard.GetNumberPhotosByDistance(1.0), 6,
                 "Distance is converted from mm to photo count");
}

void TestInvalidCalculatedInputs()
{
    Photocalc nanInput(std::numeric_limits<double>::quiet_NaN(),
                        2.2, 0.03, 0.75, 32);
    Photocalc negativeReduction(1.0, 2.2, 0.03, -0.75, 32);

    ExpectNear(nanInput.GetDoF(), 0.0, 0.000001,
                "NaN inputs produce no DoF");
    ExpectNear(negativeReduction.GetDoF(), 0.0, 0.000001,
                "Negative safe reduction produces no DoF");
}

void TestSensorTable()
{
    ExpectTrue(std::strcmp(sensors[0].Name, "FF") == 0,
               "First sensor is full frame");
    ExpectNear(sensors[0].CoC, 0.03f, 0.000001,
               "Full frame circle of confusion");
    ExpectNear(sensors[3].CoC, 0.015f, 0.000001,
               "Four-thirds circle of confusion");
    ExpectTrue(std::strcmp(NF[0], "1.0") == 0,
               "First aperture is 1.0");
    ExpectTrue(std::strcmp(NF[27], "22") == 0,
               "Last aperture is 22");
}

void TestParamValuesDefaults()
{
    ParamValues values;

    ExpectEqual(values.nPhotos, 100, "Default photo count");
    ExpectEqual(values.nPhotosCounter, 100,
                "Default photo counter");
    ExpectEqual(values.distance, 0, "Distance starts disabled");
    ExpectEqual(values.interval, 1000, "Default interval");
    ExpectEqual(values.nf, 7, "Default aperture index");
    ExpectEqual(values.sensor, 0, "Default sensor index");
    ExpectEqual(values.magnification, 10,
                "Default magnification in tenths");
    ExpectEqual(values.shutterSpeed, 1,
                "Default shutter speed index");
}

void TestEEPROMEncoding()
{
    uint8_t low = 0;
    uint8_t high = 0;

    EncodeUint16(&low, &high, 0);
    ExpectEqual(DecodeUint16(low, high), 0, "EEPROM encodes zero");

    EncodeUint16(&low, &high, 0x1234);
    ExpectEqual(low, 0x34, "EEPROM low byte");
    ExpectEqual(high, 0x12, "EEPROM high byte");
    ExpectEqual(DecodeUint16(low, high), 0x1234,
                "EEPROM reconstructs 16-bit value");

    EncodeUint16(&low, &high, UINT16_MAX);
    ExpectEqual(DecodeUint16(low, high), UINT16_MAX,
                "EEPROM encodes maximum uint16_t");
}

void TestEEPROMMinAndMaxValues()
{
    uint8_t low = 0;
    uint8_t high = 0;

    EncodeUint16(&low, &high, 500);
    ExpectEqual(DecodeUint16(low, high), 500,
                "EEPROM interval minimum");

    EncodeUint16(&low, &high, 10000);
    ExpectEqual(DecodeUint16(low, high), 10000,
                "EEPROM interval maximum");
}

void TestShutterSpeedTable()
{
    ExpectEqual(SHUTTER_SPEED[0], 1,
                "First shutter value");
    ExpectEqual(SHUTTER_SPEED[SHUTTER_SPEED_COUNT - 1], 1250,
                "Last shutter value");
}

void TestShutterExposureMilliseconds()
{
    ExpectEqual(GetShutterExposureMilliseconds(0), 1000,
                "One-second exposure");
    ExpectEqual(GetShutterExposureMilliseconds(1), 500,
                "One-half-second exposure");
    ExpectEqual(GetShutterExposureMilliseconds(SHUTTER_SPEED_COUNT - 1), 1,
                "One-over-1250 exposure rounded to milliseconds");
    ExpectEqual(GetShutterExposureMilliseconds(SHUTTER_SPEED_COUNT), 0,
                "Invalid exposure index");
}
}

int main()
{
    TestPhotocalcDefaultCase();
    TestInvalidPhotocalcInputs();
    TestSafeReduction();
    TestPhotoCount();
    TestMicroSteps();
    TestParameterCombinations();
    TestInvalidCalculatedInputs();
    TestSensorTable();
    TestParamValuesDefaults();
    TestEEPROMEncoding();
    TestEEPROMMinAndMaxValues();
    TestShutterSpeedTable();
    TestShutterExposureMilliseconds();

    if (failures != 0)
    {
        std::cerr << failures << " test(s) failed.\n";
        return EXIT_FAILURE;
    }

    std::cout << "Macrobox tests passed.\n";
    return EXIT_SUCCESS;
}
