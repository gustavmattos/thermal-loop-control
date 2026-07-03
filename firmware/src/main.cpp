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
// SP=25°C: a planta topa em ~28°C a 100% de duty (K≈0,042°C/%, caixa vaza calor),
// então 35°C é inatingível. 25°C fica dentro da faixa com folga p/ o controle atuar.
#define SETPOINT_C   25.0f   // alvo de temperatura
#define HYST_C       0.2f    // histerese: liga abaixo de SP-HYST, desliga acima SP+HYST
#define HEAT_DUTY_PCT 50.0f  // duty aplicado quando aquecendo (<= MAX_DUTY_PCT)

// --- PWM ---
#define PWM_CH    0
#define PWM_FREQ  1000
#define PWM_RES   8       // 8 bits → duty 0–255

// Limite de segurança: resistência 4Ω @12V = 3,0A em 100%, perto do teto
// do INA219 (~3,2A no shunt 0,1Ω). ⚠ 100% deixa o sinal de controle chegar ao
// teto (pedido: PI agressivo até 100%). Testar ASSISTINDO — se shunt/resistor
// esquentar ou a leitura saturar, voltar p/ 80.
#define MAX_DUTY_PCT  100

// Calibração PT100 (mantida só p/ logar resposta térmica — não fecha malha)
// V_AT_0C  = tensão no GPIO34 com PT100 a 0°C ; V_AT_40C = a 40°C
#define V_AT_0C   0.10f  // TODO: calibrar
#define V_AT_40C  0.90f  // TODO: calibrar

// Calibração PT100 do CONTROLE (reta V→°C, tensão em V, ancorada no DHT22).
// Ajuste feito no GeoGebra (2026-07-02): 4.3·V - 0.025·T = 11.19626, com V=x, T=y.
// Isolando T:  T = (4.3·V - 11.19626)/0.025 = 172·V - 447.85  (slope ~5,8 mV/°C).
#define PT_A  172.0f       // slope (°C/V)
#define PT_B  (-447.8504f) // intercepto (°C)
static inline float pt100ToC(float v) {
    return PT_A * v + PT_B;
}
// Faixa de tensão válida: fora disso = sensor solto (V baixa) ou ADC clipado
// (V perto do teto ~3,139). Nesses casos o controle NÃO aquece (segurança).
#define PT_V_MIN  2.00f
#define PT_V_MAX  3.135f

PT100Sensor sensor(PIN_ADC, V_AT_0C, V_AT_40C);
Adafruit_INA219 ina219;
DHT dht(PIN_DHT, DHT_TYPE);

bool ina_ok = false;
int duty = 0;          // duty atual (0–255)
String cmd;            // buffer do comando serial

float setpoint  = SETPOINT_C;    // alvo (mutável via serial)
float hyst      = HYST_C;        // histerese (mutável: "h<val>")
float heat_duty = HEAT_DUTY_PCT; // duty de aquecimento (mutável: "d<val>")
bool  ctrl_on   = true;          // ⚠ começa LIGADO (pedido do user) — boot já aquece
bool  fan_on    = false;         // ventoinha (DV); "fan on/off" comuta

// --- Controlador selecionável ---
// mode: 2 = MANUAL (malha aberta, duty fixo por comando) · 0 = bang-bang ·
//       1 = PI. Troca: "mode man" / "mode bb" / "mode pi".
// MANUAL: aplica manual_duty direto, IGNORA o sensor (bom p/ testar aquecedor).
// PI: u = Kp·e + Ki·∫e dt, saturado [0, MAX_DUTY_PCT], anti-windup por clamp.
// Ganhos CHUTE — sintonizar após degrau. Kp %/°C, Ki %/(°C·s). "kp 8" / "ki 0.15".
#define MANUAL_DUTY_PCT 30.0f    // duty inicial no modo manual (⚠ boot já aquece!)
int   ctrl_mode   = 2;           // começa em MANUAL (malha aberta) — pedido do user
float manual_duty = MANUAL_DUTY_PCT; // duty aplicado no modo manual ("duty N")
// Ganhos por Ziegler-Nichols (curva de reação), degrau de malha aberta 2026-07-02:
// FOPDT identificado K=0,0419°C/%, τ=174,5s, θ=62,3s → Kc=0,9·τ/(K·θ)=60,1 %/°C,
// τI=3,33·θ=207,5s → Ki=Kc/τI=0,290. Detalhes em docs/sintonia-pi.md. Ajuste ao vivo: "kp N"/"ki N".
float Kp          = 60.1f;       // ganho proporcional (%/°C)  [ZN]
float Ki          = 0.290f;      // ganho integral (%/(°C·s))  [ZN]
float pi_integ    = 0.0f;        // acumulador do integral (já em % de duty)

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
    Serial.printf("# Boot ATIVO em MANUAL, duty=%.0f%%. SP=%.1fC.\n", manual_duty, setpoint);
    Serial.println("# Comandos: <temp> | control on/off | mode man/bb/pi | duty 30 | kp 8 | ki 0.15 | h0.2");
}

void loop() {
    // --- comando serial: setpoint / liga-desliga controle ---
    while (Serial.available()) {
        char c = Serial.read();
        if (c == '\n' || c == '\r') {
            cmd.trim();
            if (cmd.length()) {
                String lc = cmd; lc.toLowerCase();     // p/ comparar sem case
                if (lc == "control on" || lc == "on") {
                    ctrl_on = true;
                    Serial.println("# controle ON");
                } else if (lc == "control off" || lc == "off") {
                    ctrl_on = false; setDutyPct(0);
                    Serial.println("# controle OFF (duty=0)");
                } else if (lc.startsWith("duty ")) {
                    manual_duty = lc.substring(5).toFloat(); // "duty 30" → 30
                    ctrl_mode = 2;                  // vira MANUAL → aplica já
                    Serial.printf("# modo = MANUAL, duty = %.0f%%\n", manual_duty);
                } else if (lc == "mode man") {
                    ctrl_mode = 2;
                    Serial.printf("# modo = MANUAL (duty %.0f%%)\n", manual_duty);
                } else if (lc == "mode pi") {
                    ctrl_mode = 1; pi_integ = 0;    // zera windup ao trocar
                    Serial.println("# modo = PI");
                } else if (lc == "mode bb") {
                    ctrl_mode = 0;
                    Serial.println("# modo = bang-bang");
                } else if (lc.startsWith("kp ")) {
                    Kp = lc.substring(3).toFloat();
                    Serial.printf("# Kp = %.3f %%/C\n", Kp);
                } else if (lc.startsWith("ki ")) {
                    Ki = lc.substring(3).toFloat();
                    Serial.printf("# Ki = %.3f %%/(C*s)\n", Ki);
                } else if (lc == "fan on")  {
                    setFan(true);
                } else if (lc == "fan off") {
                    setFan(false);
                } else if (lc == "fan") {
                    setFan(!fan_on);                // comuta
                } else if (cmd[0] == 'h' || cmd[0] == 'H') {
                    hyst = cmd.substring(1).toFloat();
                    Serial.printf("# histerese = %.2fC\n", hyst);
                } else if (cmd[0] == 'd' || cmd[0] == 'D') {
                    heat_duty = cmd.substring(1).toFloat();  // atalho "d30"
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

    // --- PT100 (BLANKING + suavização) ---
    // O GND/12V em estrela reduziu MUITO o salto dependente da carga (240mV→poucos
    // mV), mas ainda sobra resíduo. Blanking restaurado p/ zerar: amostra SEMPRE
    // com o aquecedor OFF (mesmo estado da calibração). Suavização em 2 estágios:
    //  (1) MEDIANA de PT_N amostras — mata spikes do ADC (robusta a outlier);
    //  (2) EMA entre ciclos — alisa a linha. Lag ~0,5s, desprezível vs planta (min).
    // OBS: com blanking NÃO usar capacitor grande no ADC — ele não assenta na
    // janela de 3ms → volta a média dos estados ON/OFF. Filtro aqui é digital.
    const int PT_N = 128;
    static int pt_buf[PT_N];
    int duty_saved = duty;
    ledcWrite(PWM_CH, 0);                       // blank: aquecedor OFF
    delayMicroseconds(3000);                    // ~3ms p/ rail/GND assentarem
    for (int i = 0; i < PT_N; i++) pt_buf[i] = analogReadMilliVolts(PIN_ADC);
    ledcWrite(PWM_CH, duty_saved);              // restaura duty do controle
    // insertion sort (N pequeno, roda rápido) → mediana no meio
    for (int i = 1; i < PT_N; i++) {
        int k = pt_buf[i], j = i - 1;
        while (j >= 0 && pt_buf[j] > k) { pt_buf[j + 1] = pt_buf[j]; j--; }
        pt_buf[j + 1] = k;
    }
    float pt_med_V = pt_buf[PT_N / 2] / 1000.0f;    // mediana em V (mV→V)
    static float pt100_V = 0; static bool pt_init = false;
    const float PT_ALPHA = 0.20f;                   // EMA (menor = mais liso/lento)
    if (!pt_init) { pt100_V = pt_med_V; pt_init = true; }
    else          pt100_V += PT_ALPHA * (pt_med_V - pt100_V);
    float t_pt100  = pt100ToC(pt100_V);             // PT100 em °C — VARIÁVEL DE CONTROLE

    // --- controle no PT100 (variável de processo): bang-bang OU PI ---
    // Guarda de segurança: só aquece com leitura confiável. V baixa = sensor
    // solto; V no teto = ADC clipado. Nos dois casos t_pt100 é lixo → duty 0.
    bool pt_ok = pt100_V > PT_V_MIN && pt100_V < PT_V_MAX;
    // dt real (o loop não é exatamente periódico) p/ o termo integral do PI.
    static unsigned long ctrl_last = 0;
    unsigned long now_ms = millis();
    float dt = (ctrl_last == 0) ? 0.1f : (now_ms - ctrl_last) / 1000.0f;
    ctrl_last = now_ms;

    if (!ctrl_on) {
        setDutyPct(0);
        pi_integ = 0;                               // reset anti-windup ao parar
    } else if (ctrl_mode == 2) {
        // --- MANUAL (malha aberta): duty fixo, IGNORA o sensor ---
        setDutyPct(manual_duty);
    } else if (!pt_ok) {
        setDutyPct(0);                              // malha fechada exige sensor ok
        pi_integ = 0;
    } else if (ctrl_mode == 1) {
        // --- PI: u = Kp·e + Ki·∫e dt, saturado ---
        float err = setpoint - t_pt100;             // >0 = frio, aquece
        // anti-windup por INTEGRAÇÃO CONDICIONAL: só integra se a saída não está
        // saturada empurrando na mesma direção do erro. Evita o integral carregar
        // até o teto e segurar o duty passando do SP ("não parava na REF").
        float u_unsat = Kp * err + pi_integ;
        bool sat = (u_unsat >= MAX_DUTY_PCT && err > 0) || (u_unsat <= 0 && err < 0);
        if (!sat) pi_integ += Ki * err * dt;        // congela integral sob saturação
        pi_integ = constrain(pi_integ, 0.0f, (float)MAX_DUTY_PCT);
        float u = constrain(Kp * err + pi_integ, 0.0f, (float)MAX_DUTY_PCT);
        setDutyPct(u);
    } else {
        // --- bang-bang com histerese (default testado) ---
        if (t_pt100 < setpoint - hyst) {
            setDutyPct(heat_duty);                  // frio → aquece
        } else if (t_pt100 > setpoint + hyst) {
            setDutyPct(0);                          // quente → desliga
        }
        // dentro da histerese: mantém estado anterior
    }

    // --- DHT22 (só referência/log, não controla mais) ---
    // Sensor lento (~0,5Hz). Lê só a cada DHT_PERIOD_MS sem travar o loop.
    static float dht_C = NAN;
    static unsigned long dht_last = 0;
    if (millis() - dht_last >= DHT_PERIOD_MS) {
        dht_last = millis();
        float t = dht.readTemperature();
        if (!isnan(t)) dht_C = t;   // ignora leitura falha, segura a anterior
    }

    float duty_pct = duty * 100.0f / 255.0f;

    // Linha legível (monitor serial comum)
    Serial.printf("t=%lums  mode=%s  SP=%.1fC  Tpt=%.2fC  err=%.2f  Tdht=%.1fC  u=%.1f%%  I=%.1fmA  pt100=%.4fV\n",
                  millis(), ctrl_mode==2?"MAN":ctrl_mode==1?"PI":"BB", setpoint, t_pt100, setpoint - t_pt100,
                  dht_C, duty_pct, current_mA, pt100_V);

    // Linhas Teleplot (extensão VSCode plota ao vivo; ignora linhas s/ '>')
    Serial.printf(">SP:%.1f\n",    setpoint);
    Serial.printf(">duty:%.1f\n",  duty_pct);
    Serial.printf(">fan:%d\n",     fan_on?1:0);
    Serial.printf(">bus:%.2f\n",   bus_V);
    Serial.printf(">I:%.1f\n",     current_mA);
    Serial.printf(">P:%.1f\n",     power_mW);
    Serial.printf(">pt100:%.4f\n",  pt100_V);
    Serial.printf(">Tpt100:%.2f\n", t_pt100);   // temperatura de CONTROLE
    if (!isnan(dht_C)) Serial.printf(">Tdht:%.1f\n", dht_C);

    delay(100);   // ~10Hz: plot fluido (suavidade vem do EMA, não do delay)
}
