// Teste isolado de chaveamento do relé (DV — ventoinha + Peltier).
// Build: pio run -e relaytest -t upload   (NÃO afeta o main.cpp)
// Comandos serial (115200): ON liga, OFF desliga, T comuta.

#include <Arduino.h>

#define PIN_FAN        26   // IN1 do módulo relé
#define FAN_ACTIVE_LOW 1    // módulos comuns acionam em LOW; troque p/ 0 se inverter

bool fan_on = false;
String cmd;

void setRelay(bool on) {
    fan_on = on;
    bool level = FAN_ACTIVE_LOW ? !on : on;       // active-low → inverte
    digitalWrite(PIN_FAN, level ? HIGH : LOW);
    Serial.printf("# rele -> %s\n", on ? "ON" : "OFF");
}

void setup() {
    Serial.begin(115200);
    delay(200);

    pinMode(PIN_FAN, OUTPUT);
    setRelay(false);                              // começa desligado (segurança)

    Serial.println("# Teste rele DV (GPIO26). Comandos: ON | OFF | T (comuta)");
}

void loop() {
    while (Serial.available()) {
        char c = Serial.read();
        if (c == '\n' || c == '\r') {
            cmd.trim();
            if (cmd.length()) {
                if      (cmd.equalsIgnoreCase("on"))  setRelay(true);
                else if (cmd.equalsIgnoreCase("off")) setRelay(false);
                else if (cmd.equalsIgnoreCase("t"))   setRelay(!fan_on);
                else Serial.printf("# comando '%s' invalido (use ON/OFF/T)\n", cmd.c_str());
            }
            cmd = "";
        } else {
            cmd += c;
        }
    }
}
