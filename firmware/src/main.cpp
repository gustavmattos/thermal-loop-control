#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_INA219.h>
#include <DHT.h>
#include "sensor.h"

// --- Pinos ---
#define PIN_ADC   34   // saída do AD620 (PT100) — apenas logado, NÃO controla nada
#define PIN_PWM   25   // PWM → opto → driver push-pull → gate IRFZ44N
#define PIN_SDA   21   // I2C INA219
#define PIN_SCL   22   // I2C INA219
#define PIN_DHT   27   // DHT22 (DAT) — temperatura real p/ validar a malha
#define PIN_FAN   26   // relé da ventoinha (DV) — on/off do resfriamento

// Módulos relé comuns acionam em LOW (active-low). Se a ventoinha ligar
// invertida (liga quando devia desligar), troque p/ 0.
#define FAN_ACTIVE_LOW 1

// --- DHT22 ---
#define DHT_TYPE  DHT22
#define DHT_PERIOD_MS 2000   // DHT22 amostra ~0,5Hz; ler só a cada 2s

// --- Controle (malha fechada, bang-bang com histerese) ---
// Validação inicial: liga/desliga em torno do setpoint. Robusto, sem sintonia.
// PID (pid.h) fica p/ depois, após caracterizar a planta (degrau).
#define SETPOINT_C   35.0f   // alvo de temperatura (DHT22)
#define HYST_C       0.2f    // histerese: liga abaixo de SP-HYST, desliga acima SP+HYST
#define HEAT_DUTY_PCT 30.0f  // duty aplicado quando aquecendo (<= MAX_DUTY_PCT)

// --- PWM ---
#define PWM_CH    0
#define PWM_FREQ  1000
#define PWM_RES   8       // 8 bits → duty 0–255

// Limite de segurança: resistência 4Ω @12V = 3,0A em 100%, perto do teto
// do INA219 (~3,2A no shunt 0,1Ω). Limita p/ não saturar leitura nem
// sobreaquecer shunt. Subir só se trocar o shunt ou aceitar perda de leitura.
#define MAX_DUTY_PCT  80

// Calibração PT100 (mantida só p/ logar resposta térmica — não fecha malha)
// V_AT_0C  = tensão no GPIO34 com PT100 a 0°C ; V_AT_40C = a 40°C
#define V_AT_0C   0.10f  // TODO: calibrar
#define V_AT_40C  0.90f  // TODO: calibrar

PT100Sensor sensor(PIN_ADC, V_AT_0C, V_AT_40C);
Adafruit_INA219 ina219;
DHT dht(PIN_DHT, DHT_TYPE);

bool ina_ok = false;
int duty = 0;          // duty atual (0–255)
String cmd;            // buffer do comando serial

float setpoint  = SETPOINT_C;    // alvo (mutável via serial)
float hyst      = HYST_C;        // histerese (mutável: "h<val>")
float heat_duty = HEAT_DUTY_PCT; // duty de aquecimento (mutável: "d<val>")
bool  ctrl_on   = true;          // malha fechada ligada; "off" desliga
bool  fan_on    = false;         // ventoinha (DV); "fan on/off" comuta

// Aplica duty em % (0–MAX_DUTY_PCT), converte p/ 0–255 e escreve no PWM
void setDutyPct(float pct) {
    pct = constrain(pct, 0.0f, (float)MAX_DUTY_PCT);
    int new_duty = (int)roundf(pct * 255.0f / 100.0f);
    if (new_duty != duty) {                        // só age/printa na mudança
        duty = new_duty;
        ledcWrite(PWM_CH, duty);
        Serial.printf("# duty -> %.0f%% (raw %d)\n", pct, duty);
    }
}

// Liga/desliga ventoinha pelo relé (respeita active-low do módulo)
void setFan(bool on) {
    fan_on = on;
    bool level = FAN_ACTIVE_LOW ? !on : on;        // active-low → inverte
    digitalWrite(PIN_FAN, level ? HIGH : LOW);
    Serial.printf("# ventoinha -> %s\n", on ? "ON" : "OFF");
}

void setup() {
    Serial.begin(115200);
    delay(200);

    analogSetAttenuation(ADC_11db);          // range ADC 0–3.3V

    ledcSetup(PWM_CH, PWM_FREQ, PWM_RES);
    ledcAttachPin(PIN_PWM, PWM_CH);
    ledcWrite(PWM_CH, 0);                     // começa desligado (segurança)

    pinMode(PIN_FAN, OUTPUT);
    setFan(false);                            // ventoinha começa desligada

    Wire.begin(PIN_SDA, PIN_SCL);
    ina_ok = ina219.begin();
    if (!ina_ok) Serial.println("# AVISO: INA219 nao encontrado (checar ligacoes I2C)");

    dht.begin();

    // Comandos: <temp> Enter = setpoint; "off"/"on" desliga/liga controle.
    Serial.printf("# Malha fechada (bang-bang, DHT22). SP=%.1fC. Comando: <temp> | off | on\n", setpoint);
}

void loop() {
    // --- comando serial: setpoint / liga-desliga controle ---
    while (Serial.available()) {
        char c = Serial.read();
        if (c == '\n' || c == '\r') {
            cmd.trim();
            if (cmd.length()) {
                if (cmd.equalsIgnoreCase("fan on"))  {
                    setFan(true);
                } else if (cmd.equalsIgnoreCase("fan off")) {
                    setFan(false);
                } else if (cmd.equalsIgnoreCase("fan")) {
                    setFan(!fan_on);                // comuta
                } else if (cmd.equalsIgnoreCase("off")) {
                    ctrl_on = false; setDutyPct(0);
                    Serial.println("# controle OFF (duty=0)");
                } else if (cmd.equalsIgnoreCase("on")) {
                    ctrl_on = true;
                    Serial.println("# controle ON");
                } else if (cmd[0] == 'h' || cmd[0] == 'H') {
                    hyst = cmd.substring(1).toFloat();
                    Serial.printf("# histerese = %.2fC\n", hyst);
                } else if (cmd[0] == 'd' || cmd[0] == 'D') {
                    heat_duty = cmd.substring(1).toFloat();
                    Serial.printf("# heat_duty = %.0f%%\n", heat_duty);
                } else {
                    setpoint = cmd.toFloat();
                    Serial.printf("# setpoint = %.1fC\n", setpoint);
                }
            }
            cmd = "";
        } else {
            cmd += c;
        }
    }

    // --- leitura INA219 (potência entregue à resistência) ---
    // PWM 1kHz liga/desliga a carga; 1 leitura instantânea faz aliasing
    // (pega fase ON ou OFF aleatória). Estratégia p/ suave E fluido:
    //  1) média curta de N amostras dentro do ciclo (tira o grosso do PWM);
    //  2) filtro EMA entre ciclos (suaviza sem precisar loop lento).
    // Loop roda rápido (~10Hz) → plot fluido; EMA → linha lisa.
    static float bus_V = 0, current_mA = 0, power_mW = 0;  // estado do EMA
    if (ina_ok) {
        const int   N     = 64;     // amostras por ciclo (rápido)
        const float ALPHA = 0.25f;  // peso EMA (menor = mais liso/mais lento)
        double sb = 0, si = 0, sp = 0;
        for (int i = 0; i < N; i++) {
            float shunt_mV = ina219.getShuntVoltage_mV();
            sb += ina219.getBusVoltage_V() + (shunt_mV / 1000.0f); // tensão na carga
            si += ina219.getCurrent_mA();
            sp += ina219.getPower_mW();
        }
        bus_V      += ALPHA * ((float)(sb / N) - bus_V);
        current_mA += ALPHA * ((float)(si / N) - current_mA);
        power_mW   += ALPHA * ((float)(sp / N) - power_mW);
    }

    // --- PT100 (só log, não controla) ---
    long sum = 0;
    for (int i = 0; i < 64; i++) sum += analogReadMilliVolts(PIN_ADC);
    float pt100_V = (sum / 64.0f) / 1000.0f;
    float temp    = sensor.readTemperature();

    // --- DHT22 (temperatura real p/ validar a malha) ---
    // Sensor lento (~0,5Hz). Lê só a cada DHT_PERIOD_MS sem travar o loop;
    // mantém último valor válido entre leituras.
    static float dht_C = NAN;
    static unsigned long dht_last = 0;
    if (millis() - dht_last >= DHT_PERIOD_MS) {
        dht_last = millis();
        float t = dht.readTemperature();
        if (!isnan(t)) dht_C = t;   // ignora leitura falha, segura a anterior

        // --- controle bang-bang (roda a cada leitura nova do DHT ~0,5Hz) ---
        if (!ctrl_on) {
            setDutyPct(0);
        } else if (isnan(dht_C)) {
            setDutyPct(0);                          // sem leitura válida → não aquece
        } else if (dht_C < setpoint - hyst) {
            setDutyPct(heat_duty);                  // frio → aquece
        } else if (dht_C > setpoint + hyst) {
            setDutyPct(0);                          // quente → desliga
        }
        // dentro da histerese: mantém estado anterior
    }

    float duty_pct = duty * 100.0f / 255.0f;

    // Linha legível (monitor serial comum)
    Serial.printf("t=%lums  SP=%.1fC  Tdht=%.1fC  duty=%.1f%%  fan=%d  bus=%.2fV  I=%.1fmA  P=%.1fmW  pt100=%.3fV  T=%.2fC\n",
                  millis(), setpoint, dht_C, duty_pct, fan_on?1:0, bus_V, current_mA, power_mW, pt100_V, temp);

    // Linhas Teleplot (extensão VSCode plota ao vivo; ignora linhas s/ '>')
    Serial.printf(">SP:%.1f\n",    setpoint);
    Serial.printf(">duty:%.1f\n",  duty_pct);
    Serial.printf(">fan:%d\n",     fan_on?1:0);
    Serial.printf(">bus:%.2f\n",   bus_V);
    Serial.printf(">I:%.1f\n",     current_mA);
    Serial.printf(">P:%.1f\n",     power_mW);
    Serial.printf(">pt100:%.3f\n", pt100_V);
    Serial.printf(">T:%.2f\n",     temp);
    if (!isnan(dht_C)) Serial.printf(">Tdht:%.1f\n", dht_C);

    delay(100);   // ~10Hz: plot fluido (suavidade vem do EMA, não do delay)
}
