#pragma once
#include <Arduino.h>

class PT100Sensor {
public:
    // Pontos de calibração: tensão ADC → temperatura
    PT100Sensor(int pin, float v_at_0c, float v_at_40c);

    float readTemperature();

private:
    int _pin;
    float _slope;    // °C/V
    float _offset;   // °C quando V=0
};
