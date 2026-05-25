# AGENT.md — Contexto do Projeto

> **Documento de contexto para agentes de IA (Claude Code, Cursor, etc.)**
> Leia este arquivo antes de fazer qualquer alteração no projeto.
> Última atualização: Maio/2026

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
| **PV** (Process Variable) | Temperatura interna do ar | PT100 + Ponte de Wheatstone + InAmp + Filtro PB + ADC |
| **MV** (Manipulated Variable) | Potência da resistência de aquecimento | PWM ESP32 → Optoacoplador → MOSFET → Resistência |
| **DV** (Disturbance Variable) | Resfriamento convectivo | Módulo Peltier + Ventoinha |

### 2.2 Faixa de Operação

- **Temperatura:** 20°C a 60°C (faixa de projeto)
- **Tensão estágio analógico:** 5V DC (referência da ponte de Wheatstone)
- **Tensão estágio potência:** 12V DC (resistência, Peltier, ventoinha)
- **Tensão lógica:** 3,3V (ESP32)

### 2.3 Diagrama de Blocos

```
┌─────────┐    ┌──────────────┐    ┌────────┐    ┌─────────┐    ┌──────┐
│  PT100  │───▶│ Ponte de     │───▶│ InAmp  │───▶│ Filtro  │───▶│ ADC  │
│  3 fios │    │ Wheatstone   │    │ G≈20   │    │ PB ~1Hz │    │ESP32 │
└─────────┘    └──────────────┘    └────────┘    └─────────┘    └──┬───┘
     ▲                                                              │
     │                                                              ▼
     │                                                       ┌──────────┐
     │                                                       │ PID      │
     │                                                       │ Digital  │
     │                                                       └─────┬────┘
     │                                                             │
     │                                                             ▼ (PWM)
┌────┴─────────────────────────────────────────┐        ┌──────────────┐
│            CÂMARA TÉRMICA                    │        │Optoacoplador │
│   ┌─────────────┐         ┌──────────────┐   │        └──────┬───────┘
│   │ Resistência │◀────────│  Ventoinha   │   │               │
│   │ 10Ω / 25W   │         │  + Peltier   │   │               ▼
│   └─────────────┘         └──────────────┘   │        ┌──────────────┐
│         ▲                                    │◀───────│   MOSFET     │
│         │                                    │        │   IRLZ44N    │
└─────────┼────────────────────────────────────┘        └──────────────┘
       12V DC
```

---

## 3. Componentes (Lista Final)

### 3.1 Sensoriamento e Condicionamento

| # | Componente | Especificação | Qtd | Status |
|---|-----------|---------------|-----|--------|
| 1 | Termoresistor PT100 | Classe A/B, ligação 3 fios | 1 | A confirmar (LMM) |
| 2 | Resistor de precisão | 100Ω, 1% — ponte | 3 | A adquirir |
| 3 | Trimpot multi-volta | 100Ω — balanceamento ponte | 1 | A adquirir |
| 4 | Amplificador de Instrumentação | **AD620** ou **INA126** (DIP-8) | 1 | A confirmar com prof. |
| 5 | Trimpot multi-volta | 5kΩ — ajuste ganho RG | 1 | A adquirir |
| 6 | Amp. Operacional | TL072 ou LM358 — filtro ativo | 1 | A confirmar (LMM) |
| 7 | Capacitor cerâmico | 100nF — desacoplamento | 4 | LMM |
| 8 | Capacitor cerâmico | 10nF — filtro PB | 2 | LMM |
| 9 | Resistor de precisão | 16kΩ, 1% — filtro PB | 2 | A adquirir |

> **NOTA IMPORTANTE — AD620 vs InAmp discreto:**
> O professor desta disciplina não gosta de módulos prontos. CIs individuais como o AD620 **provavelmente** são aceitos (são componentes, não módulos), mas existe a possibilidade de ele exigir a montagem do InAmp com 3 AmpOps discretos (2x TL072 + 5 resistores casados 10kΩ 0,1%). **CONFIRMAR ANTES DE COMPRAR.**

### 3.2 Estágio de Potência

| # | Componente | Especificação | Qtd | Status |
|---|-----------|---------------|-----|--------|
| 10 | Resistor cerâmico | 10Ω / 25W | 1 | A adquirir |
| 11 | MOSFET canal-N | **IRLZ44N** (logic-level, NÃO o IRFZ44N!) | 2-5 | **Confirmado kit 5un por R$40** |
| 12 | Optoacoplador | PC817 ou 4N25 | 2 | A adquirir |
| 13 | Resistor | 330Ω — limitador LED do opto | 1 | LMM |
| 14 | Resistor | 220Ω — gate do MOSFET | 1 | LMM |
| 15 | Resistor pull-down | 10kΩ — gate-source | 1 | LMM |
| 16 | Diodo | 1N4007 — roda livre | 1 | LMM |
| 17 | Dissipador | TO-220 pequeno | 1 | A adquirir |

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

### 4.1 Por que IRLZ44N (e não IRF540N ou IRFZ44N)?

**Critério decisivo:** Compatibilidade com tensão lógica do ESP32 (3,3V) e opto-saída (5V).

| MOSFET | VGS(th) | Liga com 5V? | Veredito |
|--------|---------|--------------|----------|
| IRLZ44N | 1-2V (logic level) | ✅ Satura | **Escolhido** |
| IRF540N | 2-4V (standard) | ❌ Não satura | Rejeitado |
| IRFZ44N | 2-4V (standard) | ❌ Não satura | Rejeitado |

**Justificativa para o relatório:**
> "Optou-se pelo IRLZ44N (logic-level) em vez do IRF540N tradicional, pois o threshold de gate baixo (1-2V) permite acionamento direto pelo optoacoplador alimentado em 5V, dispensando estágio adicional de driver de gate."

### 4.2 Dimensionamento da Ponte de Wheatstone

**Configuração:** Quarter bridge com PT100 e 3 resistores fixos de 100Ω/1%.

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

**Objetivo:** Mapear a saída da ponte (≈179mV) para a faixa do ADC do ESP32 (0-3,3V).

**Ganho necessário:**
```
G = 3,3V / 0,179V ≈ 18,4 → arredondar para G = 20
```

**Resistor RG (para AD620):**
```
RG = 49,4kΩ / (G - 1) = 49,4kΩ / 19 ≈ 2,6 kΩ
```

→ Usar **trimpot de 5kΩ** para ajuste fino na bancada.

### 4.4 Dimensionamento do Filtro Passa-Baixas

**Topologia:** Sallen-Key, 2ª ordem, ganho unitário (seguidor).

**Frequência de corte:** ~1 Hz (sistema térmico é lento, dinâmica de minutos).

**Componentes:**
- R = 16 kΩ (x2)
- C = 10 nF (x2)
- Amp-Op: TL072 ou LM358

```
fc = 1 / (2π · R · C) = 1 / (2π · 16e3 · 10e-9) ≈ 995 Hz
```

> ⚠️ **CORREÇÃO NECESSÁRIA:** Os valores acima dão fc ≈ 1kHz, não 1Hz. Para fc = 1Hz, usar R = 160kΩ e C = 1µF, OU revisar a fc desejada. **Validar isso no design final.**

### 4.5 Cálculo da Resistência de Aquecimento

**Potência alvo:** 10-25W (suficiente para câmara pequena isolada).

**Lei de Ohm:**
```
P = V² / R  →  R = V² / P
```

Com V = 12V:
- R = 10Ω → P = 14,4W (corrente = 1,2A) ← **escolhido**
- R = 5Ω → P = 28,8W (corrente = 2,4A)

**Componente final:** Resistor de fio cerâmico **10Ω / 25W**.

### 4.6 Otimização do MOSFET

Para corrente de 1,2A no IRLZ44N (capacidade 47A):
- Operação em ~2,5% da capacidade
- Dissipação: P = I² · R_DS(on) = 1,2² · 0,022 ≈ 32mW
- **Praticamente não esquenta**, dissipador pequeno é suficiente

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
1. Listagem detalhada de componentes com modelos específicos ✅ (pronta)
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

- **IRLZ44N:** Infineon — MOSFET canal-N logic level
- **AD620:** Analog Devices — Amplificador de Instrumentação
- **PT100 IEC 60751:** Norma internacional para PT100
- **PC817:** Sharp — Optoacoplador
- **TL072 / LM358:** Amplificadores operacionais genéricos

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

---

> **Fim do AGENT.md.**
> Para dúvidas técnicas durante o desenvolvimento, consultar primeiro este arquivo, depois `PROTOTIPAGEM.md`, depois os datasheets em `/docs/`.
