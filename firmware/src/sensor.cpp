#include "sensor.h"

// v_at_0c, v_at_40c em volts — obtidos na calibração (Etapa 4 do guia)
PT100Sensor::PT100Sensor(int pin, float v_at_0c, float v_at_40c)
    : _pin(pin) {
    _slope = 40.0f / (v_at_40c - v_at_0c);
    _offset = 0.0f - _slope * v_at_0c;
}

float PT100Sensor::readTemperature() {
    // ESP32 ADC: 12 bits, referência 3.3V (atenção: não-linearidade acima de ~3.1V)
    int raw = analogRead(_pin);
    float voltage = raw * (3.3f / 4095.0f);
    return _slope * voltage + _offset;
}
