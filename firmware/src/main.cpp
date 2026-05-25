#include <Arduino.h>
#include "pid.h"
#include "sensor.h"

// Pinos
#define PIN_ADC     34   // GPIO34 — saída do filtro PB (AD620)
#define PIN_PWM     25   // GPIO25 — PWM para optoacoplador
#define PWM_CH      0
#define PWM_FREQ    1000 // Hz
#define PWM_RES     8    // bits (0–255)

// Setpoint
#define SETPOINT    40.0f  // °C

// Calibração — preencher após Etapa 4 do guia de prototipagem
#define V_AT_0C     0.10f  // TODO: medir com PT100 em 0°C
#define V_AT_40C    0.90f  // TODO: medir com PT100 em 40°C

// Ganhos PID — ajustar na Etapa 8
#define KP  5.0f
#define KI  0.1f
#define KD  1.0f

PT100Sensor sensor(PIN_ADC, V_AT_0C, V_AT_40C);
PID pid(KP, KI, KD, 0.0f, 255.0f);

unsigned long t_prev = 0;

void setup() {
    Serial.begin(115200);
    ledcSetup(PWM_CH, PWM_FREQ, PWM_RES);
    ledcAttachPin(PIN_PWM, PWM_CH);
    pid.setSetpoint(SETPOINT);
    t_prev = millis();
    Serial.println("time_ms,temp_C,setpoint_C,pwm");
}

void loop() {
    unsigned long now = millis();
    float dt = (now - t_prev) / 1000.0f;
    t_prev = now;

    float temp = sensor.readTemperature();
    float output = pid.compute(temp, dt);

    ledcWrite(PWM_CH, (uint32_t)output);

    // CSV para log via Serial
    Serial.printf("%lu,%.2f,%.1f,%.0f\n", now, temp, SETPOINT, output);

    delay(100);
}
