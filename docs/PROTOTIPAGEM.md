
# Controle de Malha Térmica — Guia de Prototipagem

> **Trabalho de Instrumentação — UFSC**
> Autores: Gustavo Mafra Terra Mattos · Marina Lobo Grisotti

Este documento descreve passo a passo a prototipagem da planta didática de controle térmico, baseada na bancada de testes de compressores do Laboratório TEG-UFSC.

---

## Sumário

1. [Visão Geral do Sistema](#1-visão-geral-do-sistema)
2. [Lista de Componentes](#2-lista-de-componentes)
3. [Diagrama de Blocos](#3-diagrama-de-blocos)
4. [Diagrama de Montagem](#4-diagrama-de-montagem)
5. [Passo a Passo da Prototipagem](#5-passo-a-passo-da-prototipagem)
6. [Testes e Validação](#6-testes-e-validação)
7. [Referências](#7-referências)

---

## 1. Visão Geral do Sistema

O sistema implementa uma malha fechada de controle de temperatura em uma câmara isolada.

| Variável | Descrição | Implementação |
|---|---|---|
| **PV** — Process Variable | Temperatura interna do ar | PT100 + Ponte de Wheatstone + InAmp |
| **MV** — Manipulated Variable | Potência da resistência de aquecimento | PWM do ESP32 → Optoacoplador → MOSFET |
| **DV** — Disturbance Variable | Resfriamento convectivo | Módulo Peltier + ventoinha |

**Faixa de operação:** 20°C a 60°C
**Tensão de alimentação do estágio de potência:** 12V DC
**Tensão de alimentação do estágio analógico:** 5V DC (referência da ponte)
**Microcontrolador:** ESP32 (ADC 12 bits, PWM nativo)

---

## 2. Lista de Componentes

### 2.1 Sensoriamento e Condicionamento de Sinal

| Item | Componente | Especificação | Quantidade |
|---|---|---|---|
| 1 | Termoresistor PT100 | Classe A ou B, 2/3/4 fios | 1 |
| 2 | Resistor de precisão | 100Ω, 1% (ou melhor), 1/4W | 3 |
| 3 | Trimpot multi-volta | 100Ω (balanceamento da ponte) | 1 |
| 4 | Amplificador de Instrumentação | AD620 ou INA126 (DIP-8) | 1 |
| 5 | Trimpot multi-volta | 5kΩ (ajuste de ganho RG) | 1 |
| 6 | Amplificador Operacional | TL072 ou LM358 (filtro ativo) | 1 |
| 7 | Capacitor cerâmico | 100nF (desacoplamento) | 4 |
| 8 | Capacitor filme (poliéster) | 1µF (filtro PB) | 2 |
| 9 | Resistor | 160kΩ, 1% (filtro PB) | 2 |

### 2.2 Estágio de Potência (Atuação)

| Item | Componente | Especificação | Quantidade |
|---|---|---|---|
| 10 | Resistor de fio cerâmico | 10Ω / 25W | 1 |
| 11 | MOSFET canal-N | IRLZ44N (logic-level) | 1 |
| 12 | Optoacoplador | 4N25 ou PC817 | 1 |
| 13 | Resistor | 330Ω (limitador LED opto) | 1 |
| 14 | Resistor | 220Ω (gate do MOSFET) | 1 |
| 15 | Resistor pull-down | 10kΩ (gate-source) | 1 |
| 16 | Diodo de roda livre | 1N4007 (proteção) | 1 |
| 17 | Dissipador para MOSFET | TO-220 pequeno | 1 |

### 2.3 Distúrbio Controlado (Resfriamento)

| Item | Componente | Especificação | Quantidade |
|---|---|---|---|
| 18 | Módulo Peltier | TEC1-12706 (12V / ~6A) | 1 |
| 19 | Dissipador + ventoinha | Para o lado quente do Peltier | 1 |
| 20 | Ventoinha DC | Cooler 12V (circulação interna) | 1 |

### 2.4 Controle e Alimentação

| Item | Componente | Especificação | Quantidade |
|---|---|---|---|
| 21 | Microcontrolador | ESP32 DevKit | 1 |
| 22 | Fonte chaveada | 12V / 5A | 1 |
| 23 | Regulador de tensão | LM7805 (gera 5V analógico) | 1 |
| 24 | Capacitor eletrolítico | 470µF / 25V | 1 |
| 25 | Capacitor eletrolítico | 100µF / 16V | 1 |

### 2.5 Estrutura Física

| Item | Componente | Especificação | Quantidade |
|---|---|---|---|
| 26 | Caixa estrutural | Acrílico, MDF ou isopor (~30×20×20cm) | 1 |
| 27 | Material isolante | Isopor ou espuma PU (paredes internas) | — |
| 28 | Defletor de ar | Acrílico ou papelão duro | 1 |
| 29 | Protoboard | 830 pontos | 2 |
| 30 | Jumpers macho-macho | Variados | — |
| 31 | Cabo flexível | Para ligação do PT100 | — |

---

## 3. Diagrama de Blocos

```
┌─────────┐    ┌──────────────┐    ┌────────┐    ┌─────────┐    ┌──────┐
│  PT100  │───▶│ Ponte de     │───▶│ InAmp  │───▶│ Filtro  │───▶│ ADC  │
│         │    │ Wheatstone   │    │ AD620  │    │ PB ativo│    │ ESP32│
└─────────┘    └──────────────┘    └────────┘    └─────────┘    └──┬───┘
     ▲                                                              │
     │                                                              ▼
     │                                                       ┌──────────┐
     │                                                       │   PID    │
     │                                                       │  Digital │
     │                                                       └──┬───────┘
     │                                                          │
     │                                                          ▼ (PWM)
┌────┴─────────────────────────────────────────┐        ┌───────────────┐
│            CÂMARA TÉRMICA                    │        │ Optoacoplador │
│   ┌─────────────┐         ┌──────────────┐   │        └───────┬───────┘
│   │ Resistência │◀────────│  Ventoinha   │   │                │
│   │ aquecimento │         │  + Peltier   │   │                ▼
│   └─────────────┘         └──────────────┘   │        ┌───────────────┐
│         ▲                                    │◀───────│   MOSFET      │
│         │                                    │        │   IRLZ44N     │
└─────────┼────────────────────────────────────┘        └───────────────┘
          │
       12V DC
```

---

## 4. Diagrama de Montagem

### 4.1 Circuito de Condicionamento de Sinal

```
        +5V (regulado)
          │
          ├──────────┬──────────┐
          │          │          │
         R1         R2          │
       (100Ω)     (100Ω)        │
          │          │          │
        ─┴──A      B─┴─         │
          │          │          │
         R3        PT100        │
       (100Ω)     (~108Ω        │
          │       a 20°C)       │
          ├──────────┤          │
          │          │          │
         GND        GND         │
                                │
       (A)─────┐  ┌─────(B)     │
               │  │             │
             ┌─▼──▼─┐           │
             │ +    -│          │
             │ AD620 │◀─────────┘  Vcc
             │       │
             │ RG ───┤◀── Trimpot 5kΩ → ~2.6kΩ (G ≈ 20)
             │       │
             │  Vout │
             └───┬───┘
                 │
                 ▼
         ┌───────────────┐
         │ Filtro PB     │
         │ ativo (fc≈1Hz)│
         │ R=160k, C=1µF │
         └───────┬───────┘
                 │
                 ▼
         ESP32 GPIO34 (ADC1_CH6)
```

### 4.2 Circuito de Potência (Acionamento da Resistência)

```
    ESP32                                              +12V
   GPIO25 ──┐                                           │
   (PWM)    │                                           │
            ▼                                          ┌┴┐
         ┌──────┐                                      │ │ Resistência
         │  R   │ 330Ω                                 │ │ 10Ω / 25W
         └──┬───┘                                      │ │
            │                                          └┬┘
          ┌─▼─┐ Anodo                                   │
          │ ▼ │                  ┌────────┐ Drain       │
   PC817  │ ─ │ LED              │   D    │◀────────────┘
   ou     │ ─ │                  │        │
   4N25   │   │                  │   G    │◀── R 220Ω ──┐
          │ ┌─┘ Catodo            │        │             │
          └─┼──── GND             │   S    │◀──┐         │
            │                    └────────┘   │         │
            │  (lado isolado)                 │      ┌──┴──┐
            │                                 │      │ R   │ 10k pull-down
            │  ┌─── Coletor ────── +5V        │      └──┬──┘
            │  │                              │         │
          ┌─▼──▼─┐                            │         │
          │ ─    │ Fototransistor             │         │
          │   ─  │                            ▼         ▼
          │      │                           GND       GND
          └──┬───┘
             │ Emissor ── R(220Ω) ── Gate IRLZ44N
             │
            GND (lado de potência)
```

> **Atenção:** O GND do ESP32 e o GND do circuito de potência **devem ser separados** até o optoacoplador. Esse é o ponto-chave do isolamento.

### 4.3 Diodo de Roda Livre

Embora a resistência seja uma carga puramente resistiva, é boa prática proteger o MOSFET contra eventuais surtos:

```
       +12V ───┬─── Drain MOSFET
               │
              ─┴─  Diodo 1N4007
               ▼   (catodo no +12V, anodo no Drain)
              ─┬─
               │
            Resistência
               │
              GND
```

---

## 5. Passo a Passo da Prototipagem

### Etapa 1 — Preparação da Estrutura Física

1. Construa uma caixa de aproximadamente **30×20×20 cm** em acrílico, MDF ou isopor.
2. Revista internamente com isopor ou espuma PU para isolamento térmico.
3. Posicione:
   - **Resistência de aquecimento** em uma extremidade
   - **Ventoinha + Peltier** na extremidade oposta
   - **Sensor PT100** no centro do volume, longe de ambos
4. Instale um defletor de acrílico para forçar o ar a circular pelo perímetro antes de passar pelo sensor.
5. Faça furos passantes vedados para os fios saírem da caixa.

### Etapa 2 — Montagem do Circuito de Condicionamento

1. **Monte a Ponte de Wheatstone** na protoboard:
   - 3 resistores de 100Ω / 1%
   - Conecte o PT100 com fios curtos (ideal: configuração 3 fios para compensar resistência dos cabos)
2. **Alimente a ponte com 5V regulados** (use o LM7805 com capacitores de 470µF na entrada e 100nF na saída).
3. **Conecte os pontos A e B aos pinos de entrada do AD620** (pinos 2 e 3).
4. **Configure o ganho** colocando o trimpot de 5kΩ entre os pinos 1 e 8 do AD620:
   - Ajuste inicial: ~2,6kΩ → ganho de aproximadamente 20
5. **Adicione capacitores de desacoplamento** de 100nF próximos a Vcc e GND do AD620.
6. **Saída do AD620 (pino 6) → entrada do filtro passa-baixas ativo.**

### Etapa 3 — Filtro Passa-Baixas Ativo

Use uma topologia **Sallen-Key** de 2ª ordem com fc ≈ 1Hz (suficiente para resposta térmica lenta):

- R = 160kΩ (x2)
- C = 1µF (x2) — capacitor filme (poliéster)
- Amp-Op: TL072 ou LM358
- Configuração: ganho unitário (seguidor)

```
fc = 1 / (2π · R · C) = 1 / (2π · 160e3 · 1e-6) ≈ 1 Hz ✓
```

A saída do filtro vai para o **GPIO34** do ESP32 (entrada ADC).

### Etapa 4 — Calibração da Ponte

1. Coloque o PT100 em **água com gelo (0°C)** ou ambiente conhecido.
2. Ajuste o **trimpot de balanceamento** (100Ω no lugar de um dos R fixos da ponte) até a saída do AD620 ser zero.
3. Aqueça o PT100 a uma temperatura conhecida (água a 40°C, por exemplo) e verifique se a saída do AD620 está coerente.
4. Anote os pontos de calibração para uso no firmware do ESP32.

### Etapa 5 — Montagem do Estágio de Potência

1. **Monte o optoacoplador** numa região separada da protoboard:
   - LED do opto conectado ao GPIO25 do ESP32 via resistor de 330Ω
   - Fototransistor ligado entre +5V (coletor) e o gate do MOSFET via resistor de 220Ω
2. **Adicione resistor pull-down de 10kΩ** entre gate e source do MOSFET — garante que ele fica desligado se o sinal de controle falhar.
3. **Conecte o MOSFET:**
   - Source → GND da fonte 12V
   - Drain → terminal da resistência
   - O outro terminal da resistência → +12V
4. **Fixe o MOSFET em um dissipador pequeno.**
5. **Teste o chaveamento sem a resistência primeiro:** com o gate em 3,3V, meça continuidade Drain-Source com multímetro.

### Etapa 6 — Integração do Peltier e Ventoinha

1. Conecte o **lado quente do Peltier a um dissipador com ventoinha** (fora da câmara).
2. O **lado frio fica dentro da câmara**, com uma ventoinha auxiliar para distribuir o ar resfriado.
3. Inicialmente o Peltier pode ser controlado em **ON/OFF manual** ou via outro canal PWM do ESP32 (GPIO26, por exemplo) — também precisará de seu próprio MOSFET ou ponte H se quiser inverter polaridade.

### Etapa 7 — Programação do ESP32

Estrutura básica do firmware:

```cpp
// Pseudocódigo
const int PIN_SENSOR = 34;   // ADC
const int PIN_PWM = 25;       // Saída PWM para optoacoplador
const float SETPOINT = 40.0;  // °C

float Kp = 5.0, Ki = 0.1, Kd = 1.0;
float erro, integral, derivada, erro_anterior;
unsigned long t_anterior;

void loop() {
  float temp = lerTemperatura();   // converte ADC em °C via calibração
  float dt = (millis() - t_anterior) / 1000.0;
  erro = SETPOINT - temp;
  integral += erro * dt;
  derivada = (erro - erro_anterior) / dt;
  float u = Kp*erro + Ki*integral + Kd*derivada;
  u = constrain(u, 0, 255);
  ledcWrite(0, u);                 // PWM 0–255
  erro_anterior = erro;
  t_anterior = millis();
  delay(100);
}
```

### Etapa 8 — Sintonia do PID

1. Comece com **Ki = 0 e Kd = 0** (apenas P).
2. Aumente Kp até a saída oscilar levemente em torno do setpoint.
3. Acrescente Ki gradualmente para eliminar erro de regime.
4. Adicione Kd para reduzir overshoot, se necessário.
5. Considere os métodos clássicos de Ziegler-Nichols como ponto de partida.

---

## 6. Testes e Validação

### 6.1 Testes do Circuito Analógico

| Teste | Procedimento | Critério de Aceite |
|---|---|---|
| Tensão de excitação da ponte | Medir +5V no nó superior | 4,95 a 5,05 V |
| Balanceamento da ponte | PT100 a temperatura ambiente | Vout(A-B) ≈ 0 mV ± 1 mV |
| Ganho do InAmp | Aplicar 10mV diferencial, medir saída | 200 mV ± 5% (G=20) |
| Filtro passa-baixas | Aplicar onda quadrada de 10Hz | Atenuação visível |
| Resposta à temperatura | Aquecer PT100 com a mão | Saída sobe gradualmente |

### 6.2 Testes do Estágio de Potência

| Teste | Procedimento | Critério de Aceite |
|---|---|---|
| Isolamento | Continuidade entre GND_ESP32 e GND_12V | Sem continuidade |
| Chaveamento | PWM em 50%, medir tensão na resistência | ~6V médio (12V x 50%) |
| Aquecimento | Resistência ligada a 100% por 30s | Temperatura interna sobe |

### 6.3 Teste de Malha Fechada

1. Defina setpoint de 35°C.
2. Inicie com câmara em temperatura ambiente.
3. Plote temperatura ao longo do tempo (ESP32 → Serial → planilha ou ferramenta de log).
4. Aplique um distúrbio (ligar o Peltier) e observe a rejeição.
5. Avalie: tempo de subida, overshoot, tempo de acomodação e erro em regime.

---

## 7. Referências

- IEC 60751 — Industrial Platinum Resistance Thermometers (PT100 standard)
- Datasheet AD620 — Analog Devices
- Datasheet IRLZ44N — Infineon
- Datasheet PC817 — Sharp Electronics
- Bancada de Testes de Compressores — Laboratório TEG, UFSC

---

## Próximos Passos

- [ ] Construir caixa estrutural
- [ ] Montar e calibrar a ponte de Wheatstone
- [ ] Validar saída do AD620 com tensão conhecida
- [ ] Implementar filtro passa-baixas
- [ ] Montar estágio de potência isolado
- [ ] Programar leitura ADC no ESP32
- [ ] Implementar controle PID
- [ ] Caracterizar a planta (resposta ao degrau)
- [ ] Sintonizar PID
- [ ] Documentar resultados

---

> Documento elaborado como guia técnico para a disciplina de Instrumentação — UFSC.
