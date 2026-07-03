# AGENT.md — Contexto do Projeto

> **Documento de contexto para agentes de IA (Claude Code, Cursor, etc.)**
> Leia este arquivo antes de fazer qualquer alteração no projeto.
> Última atualização: Julho/2026 (ver §12 — v2.4)

---

## 1. Visão Geral do Projeto

### 1.1 Identificação

- **Nome do Projeto:** Controle de Malha Térmica baseada em Bancada de Testes de Compressores
- **Disciplina:** Instrumentação — UFSC
- **Autores:**
  - Gustavo Mafra Terra Mattos (22150244)
  - Marina Lobo Grisotti (22150247)
- **Tipo:** Projeto acadêmico de prototipagem com entrega de hardware + firmware

### 1.2 Objetivo

Desenvolver uma **planta didática em escala reduzida** — uma câmara isolada com controle de temperatura — para validar:

1. Circuito analógico de **condicionamento de sinais** (foco principal da disciplina)
2. **Lógica de controle digital** de um subsistema térmico

A motivação é uma demanda real do **Laboratório TEG-UFSC**, que necessita de controle de temperatura para uma bancada de testes de compressores.

### 1.3 Conceito do Sistema

Uma câmara isolada termicamente onde:
- Uma **resistência** aquece o ar interno (atuador principal)
- Um **módulo Peltier + ventoinha** resfria/distúrbio
- Um **PT100** mede a temperatura interna
- Um **ESP32** executa o controle PID em malha fechada

---

## 2. Arquitetura Técnica

### 2.1 Variáveis de Controle

| Tipo | Variável | Implementação |
|------|----------|---------------|
| **PV** (Process Variable) | Temperatura interna do ar | PT100 + Ponte de Wheatstone + InAmp (AD620) + ADC |
| **MV** (Manipulated Variable) | Potência da resistência de aquecimento | PWM ESP32 → Optoacoplador → Driver push-pull (BC546/BC556) → MOSFET → Resistência |
| **DV** (Disturbance Variable) | Resfriamento convectivo | Módulo Peltier + Ventoinha |

> **Sensor de corrente adicionado:** INA219 (I²C) monitora corrente/potência entregue à resistência. Útil para caracterização da planta.

### 2.2 Faixa de Operação

- **Temperatura:** 20°C a 60°C (faixa de projeto)
- **Tensão estágio analógico:** 5V DC (referência da ponte de Wheatstone)
- **Tensão estágio potência:** 12V DC (resistência, Peltier, ventoinha)
- **Tensão lógica:** 3,3V (ESP32)

### 2.3 Diagrama de Blocos

```
┌─────────┐    ┌──────────────┐    ┌────────┐    ┌──────┐
│  PT100  │───▶│ Ponte de     │───▶│ AD620  │───▶│ ADC  │
│  3 fios │    │ Wheatstone   │    │ InAmp  │    │ESP32 │
└─────────┘    └──────────────┘    └────────┘    └──┬───┘
     ▲                                               │
     │                                               ▼
     │                                        ┌──────────┐
     │                                        │ PID      │
     │                                        │ Digital  │
     │                                        └─────┬────┘
     │                                              │
     │                                              ▼ (PWM)
     │                                       ┌──────────────┐
     │                                       │Optoacoplador │
     │                                       │   PC817      │
     │                                       └──────┬───────┘
     │                                              ▼
     │                                       ┌──────────────┐
     │                                       │ Driver gate  │
     │                                       │ BC546/BC556  │
     │                                       └──────┬───────┘
     │                                              ▼
┌────┴─────────────────────────────────────────┐  ┌──────────────┐
│            CÂMARA TÉRMICA                    │  │   MOSFET     │
│   ┌─────────────┐         ┌──────────────┐   │  │   IRFZ44N    │
│   │ Resistência │◀────────│  Ventoinha   │   │  └──────┬───────┘
│   │ 4Ω (2×2Ω)   │         │  + Peltier   │   │         │
│   └─────────────┘         └──────────────┘   │◀────────┘
│         ▲                                    │   (via INA219)
│         │                                    │
└─────────┼────────────────────────────────────┘
       12V DC
```

> **Nota:** o filtro PB ativo Sallen-Key projetado anteriormente **não consta no esquemático atual** (foto de 18/jun). Decidir se será adicionado ou se a filtragem fica por média de amostras no firmware (ver `main.cpp`, média de 64 leituras).

---

## 3. Componentes (Lista Final)

### 3.1 Sensoriamento e Condicionamento

| # | Componente | Especificação | Qtd | Status |
|---|-----------|---------------|-----|--------|
| 1 | Termoresistor PT100 | Classe A/B, ligação 3 fios | 1 | A confirmar (LMM) |
| 2 | Resistor de precisão | 100Ω, 1% — ponte | 3 | A adquirir |
| 3 | Trimpot multi-volta | 100Ω — balanceamento ponte | 1 | A adquirir |
| 4 | Amplificador de Instrumentação | **AD620AN** (DIP-8) — *montado* | 1 | **Confirmado (na bancada)** |
| 5 | Resistor de ganho RG | **fixo 1%** (sem trimpot) — valor a definir p/ G≈11–26 | 1 | A definir |
| 6 | Capacitor cerâmico | 100nF — desacoplamento (obrigatório no pino 7→GND) | 4 | LMM |
| 7 | Resistores fixos da ponte | 2× 4,7kΩ (braços superiores) + 1× 100Ω (braço inferior) | 3 | Montado |

> **HISTÓRICO:** o AD623 original **queimou** (jun/2026). Substituído por **AD620AN**. Pinout idêntico (drop-in), mas a **fórmula de ganho muda** (ver §4.3) e o AD620 é peça de fonte simétrica operando aqui em single-supply 5V (swing de saída limitado, não rail-to-rail).

> **NOTA — ponte e ganho:** ponte com **resistores fixos** (2× 4,7kΩ nos braços superiores, 100Ω no inferior) + **PT100** no braço variável. **Não há trimpot de balanceamento** na ponte — o offset DC fixo é absorvido na calibração de 2 pontos do firmware (`sensor.cpp`). Em teste, RG=750Ω deu ganho alto demais → saída saturava em ~1V e o CI esquentava. Ganho fixado por **resistor fixo 1% no RG** (sem trimpot — decidido 01/jul), valor a definir p/ G≈11–26 (ver §4.3). Verificar desacoplamento 100nF (oscilação aquece o CI).

> **NOTA IMPORTANTE — AD620 vs InAmp discreto:**
> O professor desta disciplina não gosta de módulos prontos. CIs individuais como o AD620 **provavelmente** são aceitos (são componentes, não módulos), mas existe a possibilidade de ele exigir a montagem do InAmp com 3 AmpOps discretos (2x TL072 + 5 resistores casados 10kΩ 0,1%). **CONFIRMAR ANTES DE COMPRAR.**

### 3.2 Estágio de Potência

| # | Componente | Especificação | Qtd | Status |
|---|-----------|---------------|-----|--------|
| 10 | Resistor cerâmico | 2Ω / 25W (2× em série = 4Ω) | 2 | Montado |
| 11 | MOSFET canal-N | **IRFZ44N** (acionado por driver 12V — ver §4.1) | 1 | Montado |
| 12 | Optoacoplador | **PC817** | 1 | Montado |
| 13 | Transistor NPN | **BC546** — driver push-pull (lado high) | 1 | Montado |
| 14 | Transistor PNP | **BC556** — driver push-pull (lado low) | 1 | Montado |
| 15 | Resistor | 2× 840Ω paralelo = 420Ω — limitador LED do opto | 2 | Montado |
| 16 | Resistor | 10Ω — série gate do MOSFET | 1 | Montado |
| 17 | Resistor | 1kΩ — base/pull do driver | 1 | Montado |
| 18 | Sensor de corrente | **INA219** (I²C) — mede corrente da resistência | 1 | Montado |
| 19 | Regulador linear | LM7805 — 12V → 5V analógico | 1 | Montado |
| 20 | Diodo | 1N4007 — roda livre (se necessário) | 1 | LMM |
| 21 | Dissipador | TO-220 pequeno | 1 | A adquirir |

### 3.3 Distúrbio Controlado

| # | Componente | Especificação | Qtd | Status |
|---|-----------|---------------|-----|--------|
| 18 | Módulo Peltier | TEC1-12706 (12V / ~6A) | 1 | A adquirir |
| 19 | Dissipador + cooler | Para lado quente do Peltier | 1 | A adquirir |
| 20 | Ventoinha DC | Cooler 12V (PC) — circulação interna | 1 | **Possuímos** |

### 3.4 Controle e Alimentação

| # | Componente | Especificação | Qtd | Status |
|---|-----------|---------------|-----|--------|
| 21 | Microcontrolador | **ESP32 DevKit** | 1 | **Possuímos** |
| 22 | Fonte chaveada | 12V / 5A | 1 | A adquirir |
| 23 | Regulador linear | LM7805 — gera 5V analógico | 1 | LMM |
| 24 | Capacitor eletrolítico | 470µF / 25V | 1 | LMM |
| 25 | Capacitor eletrolítico | 100µF / 16V | 1 | LMM |

### 3.5 Estrutura Física

| # | Item | Especificação | Qtd |
|---|------|---------------|-----|
| 26 | Estrutura | MDF 6mm ou acrílico 5mm (~30×20×20cm) | 1 |
| 27 | Isolamento | Isopor ou espuma PU (paredes internas) | — |
| 28 | Defletor | Acrílico ou MDF para fluxo de ar | 1 |
| 29 | Protoboard | 830 pontos | 2 |

---

## 4. Decisões Técnicas e Justificativas

### 4.1 Acionamento do MOSFET: IRFZ44N + driver push-pull (BC546/BC556)

**Mudança de abordagem (jun/2026):** o projeto **não** aciona o gate direto do opto. Em vez disso, o opto PC817 controla um **estágio driver push-pull (totem-pole)** com par complementar **BC546 (NPN) + BC556 (PNP)**, alimentado em **12V**. Esse driver é que aciona o gate do MOSFET.

**Topologia do driver:**
```
              +12V
               │
            C ─┤ BC546 (NPN)   ← fornece corrente: carrega o gate (liga)
               │
opto ──┬── bases │── emissores ──[10Ω]── GATE IRFZ44N
       │       │
       │    C ─┤ BC556 (PNP)   ← drena corrente: descarrega o gate (desliga)
       │       │
      1k      GND
```

**Por que o driver muda a escolha do MOSFET:**
Com o gate sendo excitado em **~12V** pelo driver, o **IRFZ44N (standard, VGS(th) 2–4V) satura tranquilamente** — não há mais necessidade de MOSFET logic-level.

| Cenário | MOSFET adequado |
|--------|------------------|
| Gate direto do opto (5V) | IRLZ44N (logic-level) — *abordagem antiga* |
| Gate via driver push-pull (12V) | **IRFZ44N** (standard) — *abordagem atual* |

**Vantagens do push-pull:**
- Carrega/descarrega a capacitância do gate rapidamente → chaveamento rápido, menos tempo na região linear → MOSFET dissipa menos.
- Level-shift 5V (opto) → 12V (gate), garantindo saturação plena.

**Justificativa para o relatório:**
> "O acionamento do MOSFET emprega um estágio driver push-pull com par complementar BC546/BC556 alimentado em 12V. O driver fornece e drena corrente para a capacitância de gate, acelerando o chaveamento e permitindo o uso do IRFZ44N (standard) com saturação plena, dispensando MOSFET logic-level. O isolamento entre lógica e potência é mantido pelo optoacoplador PC817 a montante do driver."

> ⚠️ **ATENÇÃO — distinção IRLZ44N × IRFZ44N:** esta versão usa **IRFZ44N** *propositalmente*, porque há driver de 12V. Se algum dia o driver for removido e o gate voltar a ser acionado em 5V, será obrigatório trocar para **IRLZ44N** (logic-level).

### 4.2 Dimensionamento da Ponte de Wheatstone

> ⚠️ **DESATUALIZADO — esquemático atual difere.** A foto de 18/jun mostra braços superiores de **4,7kΩ**, braço inferior de **100Ω** e **PT100** no braço variável (sem trimpot de balanceamento), **não** o quarter-bridge de 3×100Ω descrito abaixo. O texto a seguir é o dimensionamento *original* e serve só de referência histórica. **Recalcular** a tensão diferencial real com a topologia montada (impacta diretamente o ganho do AD620 — ver §4.3).

**Configuração (original):** Quarter bridge com PT100 e 3 resistores fixos de 100Ω/1%.

**Equação do PT100 (linearizada):**
```
R(T) = R₀ · (1 + α·T)
R₀ = 100Ω, α = 0,00385 Ω/(Ω·°C)
```

**Valores na faixa de operação:**
- T = 0°C → R = 100,00 Ω
- T = 20°C → R = 107,79 Ω (ponto de balanceamento)
- T = 60°C → R = 123,21 Ω
- **ΔR total (20°C a 60°C) = 15,4 Ω**

**Tensão diferencial de saída (V_cc = 5V):**
```
V_out ≈ (V_cc / 4) · (ΔR / R₀)
V_out ≈ 1,25 · (15,4 / 107,79) ≈ 179 mV
```

### 4.3 Dimensionamento do Amplificador de Instrumentação

**Objetivo:** Mapear a saída da ponte para a faixa do ADC do ESP32 (0-3,3V).

**CI usado: AD620AN** (o AD623 anterior queimou). Fórmula de ganho:
```
AD620:  G = 1 + (49,4kΩ / RG)
AD623:  G = 1 + (100kΩ  / RG)   ← peça antiga, NÃO usar esta fórmula
```

**Resultado do 1º teste:** com RG=750Ω → G = 1 + 49,4k/750 ≈ **67**. Saturou (saída presa em ~1V) e o CI esquentou.

**Ajuste de ganho — resistor FIXO 1% no RG (sem trimpot, decidido 01/jul). Valor a definir:**
```
RG = 4,7kΩ → G = 1 + 49,4k/4,7k ≈ 11,5
RG = 3,6kΩ → G ≈ 14,7
RG = 2,7kΩ → G ≈ 19,3
RG = 2,0kΩ → G ≈ 25,7
```
> Medir ΔV real da ponte (20–60°C) antes de fixar RG; escolher G que leve o topo da faixa a ~3,0V sem saturar (single-supply).

**Procedimento de bancada:**
1. Garantir capacitor 100nF entre pino 7 (V+) e GND, junto ao CI (sem ele oscila e esquenta).
2. RG = resistor fixo 1% (sem trimpot); começar por um valor de G baixo (~11) e subir se faltar swing.
3. A 20°C: ajustar para saída ≈ 0,3–0,5V.
4. A 60°C: conferir que saída chega ≈ 3,0V sem travar.
5. Se o CI esquentar mesmo com ganho baixo → investigar oscilação/curto/modo-comum, **não é o ganho** (ver §4.3-bis abaixo).
6. (Opcional) medir o RG final e substituir por resistor fixo 1% mais próximo.

> ⚠️ **Atenção single-supply:** AD620 não é rail-to-rail. Em 5V a saída útil fica ~0,1V a ~3,8V. Não esperar swing até 0V/5V.

### 4.4 Dimensionamento do Filtro Passa-Baixas

> ⚠️ **Não consta no esquemático atual (18/jun).** Mantido como projeto de referência caso se decida adicionar filtro analógico. Hoje a filtragem é feita por software (média de 64 amostras no `main.cpp`). Decidir: adicionar Sallen-Key em HW ou manter só média digital.

**Topologia:** Sallen-Key, 2ª ordem, ganho unitário (seguidor).

**Frequência de corte:** ~1 Hz (sistema térmico é lento, dinâmica de minutos).

**Componentes (corrigido):**
- R = 160 kΩ (x2)
- C = 1 µF (x2) — capacitor filme (poliéster)
- Amp-Op: TL072 ou LM358

```
fc = 1 / (2π · R · C) = 1 / (2π · 160e3 · 1e-6) ≈ 1 Hz ✓
```

### 4.5 Cálculo da Resistência de Aquecimento

**Potência alvo:** 10-25W (suficiente para câmara pequena isolada).

**Lei de Ohm:**
```
P = V² / R  →  R = V² / P
```

Com V = 12V:
- R = 4Ω (2×2Ω série) → P = 36W (corrente = 3,0A) ← **montado**
- R = 10Ω → P = 14,4W (corrente = 1,2A)

**Componente final:** 2× resistor de fio cerâmico **2Ω / 25W em série** = 4Ω.
```
I = V/R = 12/4 = 3,0 A
P_total = V²/R = 144/4 = 36 W
P_por_resistor = I²·R = 3,0²·2 = 18 W  (dentro do limite de 25W cada) ✓
```

> **Atenção térmica:** 36W aquece bem mais que os 14,4W previstos antes. Confirmar que a câmara isolada e a faixa 20–60°C não estouram (resfriamento via Peltier ajuda). Verificar se a fonte 12V suporta 3A só na resistência (+ Peltier ~6A + ventoinhas).

### 4.6 Otimização do MOSFET

Para corrente de 3,0A no IRFZ44N (capacidade 49A, R_DS(on) ≈ 0,0175Ω):
- Operação em ~6% da capacidade
- Dissipação: P = I² · R_DS(on) = 3,0² · 0,0175 ≈ 158mW
- **Esquenta pouco**, dissipador TO-220 pequeno é suficiente

---

## 5. Estrutura do Repositório (Sugerida)

```
projeto-instrumentacao-termica/
├── AGENT.md                    ← Este arquivo (contexto para IA)
├── README.md                   ← Visão geral pública
├── PROTOTIPAGEM.md             ← Guia passo a passo de montagem
│
├── docs/
│   ├── proposta-original.pdf
│   ├── relatorio-entrega-1.pdf
│   ├── datasheet-IRLZ44N.pdf
│   ├── datasheet-AD620.pdf
│   ├── datasheet-PT100.pdf
│   └── calculos.md             ← Memorial de cálculo
│
├── hardware/
│   ├── schematics/             ← Esquemáticos (KiCad/Eagle/Proteus)
│   │   ├── conditioning.sch
│   │   └── power-stage.sch
│   ├── simulations/            ← Arquivos LTspice/Falstad
│   └── pcb/                    ← Placas (se houver)
│
├── mechanical/
│   ├── cad/                    ← Modelos 3D (Fusion 360/Onshape)
│   ├── laser-cut/              ← DXF para corte a laser
│   └── renders/                ← Imagens para documentação
│
├── firmware/
│   ├── platformio.ini
│   ├── src/
│   │   ├── main.cpp
│   │   ├── sensor.cpp / .h     ← Leitura ADC + calibração PT100
│   │   ├── pid.cpp / .h        ← Controle PID
│   │   └── actuator.cpp / .h   ← PWM da resistência
│   └── README.md
│
└── photos/                     ← Fotos do protótipo
```

---

## 6. Stack de Software

### 6.1 Firmware

- **Microcontrolador:** ESP32 (Espressif)
- **Framework:** Arduino ou ESP-IDF
- **IDE recomendada:** PlatformIO (VS Code) ou Arduino IDE
- **Bibliotecas previstas:**
  - `Arduino.h` (base)
  - `PID_v1` (controle PID — alternativamente implementar do zero para fins didáticos)
  - `WiFi.h` / `WebServer.h` (opcional — interface web de monitoramento)
  - `ArduinoJson` (opcional — comunicação)

### 6.2 Periféricos do ESP32 utilizados

| Função | GPIO | Periférico |
|--------|------|------------|
| Leitura do sensor (saída do filtro) | GPIO34 | ADC1_CH6 (12 bits, 0-3,3V) |
| Saída PWM para optoacoplador (resistência) | GPIO25 | LEDC (PWM) |
| Saída PWM para Peltier (opcional) | GPIO26 | LEDC (PWM) |
| Serial debug | GPIO1/GPIO3 | UART0 (115200 baud) |

### 6.3 Arquitetura do Firmware (proposta)

```cpp
// Loop principal (pseudo-código)
void loop() {
    float temp = sensor.readTemperature();   // ADC + conversão calibrada
    float u = pid.compute(SETPOINT, temp);   // PID retorna 0-255
    actuator.setPower(u);                    // PWM no MOSFET
    logger.log(temp, u, millis());           // Serial / SD / wifi
    delay(100);                              // 10 Hz é suficiente
}
```

> **ESTADO REAL DO CONTROLE (v2.4, 02/jul) — o `main.cpp` já implementa isto:**
> A malha fecha sobre o **PT100** (variável `Tpt100`), convertido V→°C pela reta
> `pt100ToC` (ajuste GeoGebra `T = 172·V − 447,85` — refinar faixa). Leitura com
> **blanking** (amostra com aquecedor OFF) + mediana 128 + EMA. Controlador
> **selecionável** por serial/plotter: **MANUAL** (malha aberta, duty fixo) /
> **bang-bang** (`HEAT_DUTY_PCT`=50%, histerese) / **PI** (`u=Kp·e+Ki·∫e`,
> saturado 0–`MAX_DUTY_PCT`=80%, anti-windup por clamp do integral). **Sem termo
> D** (PT100 ruidoso/baixa resolução — D amplificaria ruído; térmico é lento).
> Ganhos `Kp`/`Ki` ajustáveis ao vivo (`kp`/`ki`), **ainda não sintonizados**
> (chute `Kp=8`, `Ki=0,15`). A classe genérica abaixo é referência de projeto.
>
> **Flash:** sempre `pio run -e esp32dev -t upload` (sem `-e`, o `relaytest`
> sobrescreve o firmware de controle). **Pendente p/ próxima sessão:** teste de
> degrau p/ caracterizar a planta (K, τ, L) → sintonizar o PI; refinar a reta PT100.

### 6.4 Estrutura PID

```cpp
class PID {
    float Kp, Ki, Kd;
    float integral = 0;
    float erro_anterior = 0;
    unsigned long t_anterior = 0;

    float compute(float setpoint, float pv) {
        unsigned long t = millis();
        float dt = (t - t_anterior) / 1000.0;
        float erro = setpoint - pv;
        integral += erro * dt;
        float derivada = (erro - erro_anterior) / dt;
        float u = Kp*erro + Ki*integral + Kd*derivada;
        u = constrain(u, 0, 255);
        erro_anterior = erro;
        t_anterior = t;
        return u;
    }
};
```

### 6.5 Calibração do PT100

Estratégia de calibração linear de 2 pontos:

```cpp
// Pontos medidos em laboratório
const float ADC_AT_0C = 500;      // exemplo
const float ADC_AT_60C = 3800;    // exemplo

float adcToTemperature(int adc) {
    return 0 + (adc - ADC_AT_0C) * (60.0 - 0.0) / (ADC_AT_60C - ADC_AT_0C);
}
```

---

## 7. Cronograma e Entregas

### 7.1 Entrega 1 — 29/maio

**Requisitos da professora:**
1. Listagem detalhada de componentes com modelos específicos [x] (pronta)
2. Projeto elétrico dos circuitos de condicionamento e potência ⚠️ (falta esquemático formal)
3. Esboço da estrutura mecânica ⚠️ (falta desenho/CAD)

**Preferencialmente:** Simulação em software (LTspice, Multisim, Falstad).

**Status atual:**
- [x] Lista de componentes
- [x] Dimensionamento da ponte
- [x] Dimensionamento do InAmp
- [x] Dimensionamento do MOSFET
- [x] Dimensionamento da resistência
- [ ] Esquemático formal (em software CAD elétrico)
- [ ] Simulação dos circuitos
- [ ] Esboço mecânico
- [ ] Documento de entrega consolidado

### 7.2 Próximas Entregas (a definir)

- Construção do protótipo
- Implementação do firmware
- Testes e caracterização
- Apresentação final

---

## 8. Pontos Pendentes / Decisões em Aberto

### 8.1 Críticos (resolver antes de prosseguir)

1. **Confirmar com professor**: AD620 (CI integrado) é aceito ou precisa montar InAmp com AmpOps discretos?
2. **Verificar disponibilidade no LMM** (Laboratório de Medição e Metrologia): PT100, AD620/INA126, TL072, etc.
3. **Confirmar a frequência de corte do filtro PB** — recalcular se necessário.

### 8.2 Decisões em Aberto

1. Modelagem 3D detalhada vs. esboço simples para entrega 1.
2. Como acionar o Peltier: ON/OFF, PWM ou controle bidirecional (ponte H)?
3. Estratégia de logging dos dados durante caracterização (Serial + planilha, ou interface web).
4. Material da estrutura: MDF (mais barato, isolante) vs acrílico (visual melhor).

### 8.3 Compras Pendentes

| Prioridade | Item | Status |
|------------|------|--------|
| **Alta** | IRLZ44N (kit 5un, R$40) | Anúncio identificado, ainda não comprado |
| **Alta** | Optoacoplador PC817/4N25 (2un) | Pesquisar |
| **Alta** | AD620 ou INA126 | Aguardar confirmação do professor |
| **Média** | Resistores de precisão 100Ω 1% (3-5un) | Pesquisar |
| **Média** | Resistor de potência 10Ω/25W | Pesquisar |
| **Média** | Módulo Peltier TEC1-12706 | Pesquisar |
| **Baixa** | Fonte 12V/5A | Verificar no LMM |

---

## 9. Convenções e Padrões

### 9.1 Para o Hardware

- **GND analógico (AGND)** e **GND digital (DGND)** separados, unidos em ponto único próximo ao ADC do ESP32.
- **GND de potência** (12V) isolado do GND lógico pelo **optoacoplador**.
- Capacitores de **desacoplamento de 100nF** em todos os Vcc dos CIs.
- Resistores de **precisão 1%** ou melhor para ponte e filtros.
- Resistores comuns (5%) aceitáveis em pull-downs, limitadores de LED, etc.

### 9.2 Para o Firmware

- **Idioma do código:** Inglês (variáveis, funções, comentários técnicos).
- **Idioma da documentação/README:** Português (BR).
- **Estilo:** seguir convenções Arduino/C++ (camelCase para variáveis, PascalCase para classes).
- **Comentários:** explicar o "porquê", não o "o quê".
- **Constantes** em `#define` ou `constexpr`, nunca números mágicos no meio do código.

### 9.3 Para Documentação

- Markdown para tudo que é texto.
- Esquemas em **ASCII art** para diagramas simples, imagens (PNG/SVG) para esquemáticos formais.
- Cálculos em LaTeX inline quando suportado (`$equação$`).

---

## 10. Instruções Específicas para Agentes de IA

### 10.1 Ao escrever código

- **Sempre justificar escolhas técnicas** nos comentários quando relacionadas a decisões físicas do projeto (ex: por que essa frequência de PWM, por que esse filtro, etc.).
- **Não introduzir dependências de bibliotecas** sem antes verificar se a função pode ser implementada manualmente — esta é uma disciplina didática.
- **Manter compatibilidade com ESP32 DevKit** (não usar features de placas mais avançadas).

### 10.2 Ao modificar o hardware

- **Nunca substituir componentes sem documentar a mudança** neste arquivo, na seção 3.
- **Sempre recalcular ganhos, tensões e correntes** se algum componente crítico mudar.
- **Verificar isolamento** entre estágio lógico e de potência em qualquer alteração.

### 10.3 Ao escrever documentação

- **Manter este AGENT.md atualizado** com qualquer decisão técnica nova.
- **Português (BR)** para textos voltados ao usuário/leitor.
- **Inglês** para identificadores no código.

### 10.4 Restrições conhecidas

- O **professor não aceita módulos prontos** (placas comerciais com função pré-montada).
- **CIs individuais são aceitos** (provável — confirmar) como componentes discretos.
- **ESP32 DevKit** é aceito (é o microcontrolador principal — confirmar com professor se houver dúvida).

---

## 11. Referências e Recursos

### 11.1 Datasheets críticos

- **IRFZ44N:** Infineon — MOSFET canal-N standard (acionado por driver 12V)
- **AD620:** Analog Devices — Amplificador de Instrumentação (G = 1 + 49,4k/RG; fonte simétrica, usado em single-supply 5V)
- **BC546 / BC556:** par complementar NPN/PNP — driver push-pull de gate
- **PT100 IEC 60751:** Norma internacional para PT100
- **PC817:** Sharp — Optoacoplador
- **INA219:** Texas Instruments — sensor de corrente/potência I²C
- **LM7805:** Regulador linear 5V

### 11.2 Origem do Projeto

- Bancada de testes de compressores do **Laboratório TEG-UFSC**
- Documento original: `Proposta_Projeto_Instrumentação.pdf` (em `docs/`)

### 11.3 Ferramentas Recomendadas

- **Esquemáticos:** KiCad (open-source) ou EasyEDA (web)
- **Simulação:** LTspice (gratuito), Falstad (web), Multisim
- **CAD Mecânico:** Fusion 360 (educacional gratuito) ou Onshape (web)
- **Firmware:** PlatformIO + VS Code
- **Versionamento:** Git + GitHub

---

## 12. Histórico de Alterações

| Data | Versão | Autor | Mudança |
|------|--------|-------|---------|
| 2026-05-25 | 1.0 | Gustavo + Claude | Criação inicial do documento |
| 2026-05-25 | 1.1 | Claude | Correção filtro PB: R=16kΩ+C=10nF → R=160kΩ+C=1µF (fc=1Hz correto) |
| 2026-06-24 | 2.0 | Gustavo + Claude | Sincronizado com esquemático real (foto 18/jun): InAmp AD620→**AD623** (RG=750Ω); MOSFET IRLZ44N→**IRFZ44N** + **driver push-pull BC546/BC556** (12V); resistência 10Ω→**4Ω (2×2Ω/25W)**; adicionado **INA219**; filtro Sallen-Key não consta no esquemático. Flags de recálculo (ponte/ganho/potência) marcadas para validação na bancada. |
| 2026-06-24 | 2.1 | Gustavo + Claude | **AD623 queimou** → substituído por **AD620AN** (drop-in, mas G = 1 + 49,4k/RG e single-supply). 1º teste com RG=750Ω deu G≈67: saturou (~1V) e esquentou. Ajuste de ganho via **trimpot multivolta 10kΩ** no RG + desacoplamento 100nF obrigatório. Funcionamento confirmado, falta calibrar ganho. |
| 2026-06-24 | 2.2 | Gustavo + Claude | Correção: ponte usa **resistores fixos** (2×4,7kΩ + 100Ω) + PT100, **sem trimpot de balanceamento** (offset tratado no firmware). Trimpot do RG cogitado: **5kΩ 3296W-502**. W102/1kΩ descartado (G mín ≈ 50). **DECISÃO EM ABERTO p/ próxima conversa:** seguir com trimpot no RG ou calcular ganho e usar resistor fixo. |
| 2026-07-01 | 2.3 | Gustavo + Claude | **RG DECIDIDO: resistor FIXO 1%, sem trimpot.** Valor exato a informar (alvo G≈11–26). §4.3 e README atualizados. Adicionadas fotos do protótipo físico fechado (caixa policarbonato, 2 ventoinhas + Peltier + resistores de potência). README reescrito com diagramas Mermaid + esquemático real. |
| 2026-07-02 | 2.4 | Gustavo + Claude | **Malha fecha no PT100** (não mais DHT22 — vira só referência). Calibração V→°C por reta no firmware (`pt100ToC`, ajuste GeoGebra: `T = 172·V − 447,85`; faixa ainda estreita, refinar). Leitura PT100 com **blanking** (amostra c/ aquecedor OFF) + mediana 128 + EMA. **Controlador selecionável**: MANUAL (malha aberta) / bang-bang (`HEAT_DUTY_PCT`=50%) / **PI** (`u=Kp·e+Ki·∫e`, anti-windup por clamp; ganhos `kp`/`ki` ao vivo, **não sintonizados**). Novos comandos serial: `mode man/bb/pi`, `duty N`, `kp`, `ki`. **Serial plotter** ganhou painel de controle (switch malha aberta/fechada + rádio ON-OFF/PI + caixa Kp/Ki) e sync de modo pós-boot (ESP reseta no DTR). **Flash: usar `-e esp32dev`** senão `relaytest` sobrescreve. **Próxima sessão: sintonizar o PI (teste de degrau) + refinar a reta do PT100.** |

---

> **Fim do AGENT.md.**
> Para dúvidas técnicas durante o desenvolvimento, consultar primeiro este arquivo, depois `PROTOTIPAGEM.md`, depois os datasheets em `/docs/`.
