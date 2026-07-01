<div align="center">

# 🔥 Controle de Malha Térmica

**Planta didática de controle de temperatura em câmara isolada**
Trabalho de Instrumentação — UFSC · baseado na bancada **TEG-UFSC**

Gustavo Mafra Terra Mattos · Marina Lobo Grisotti

![ESP32](https://img.shields.io/badge/MCU-ESP32-black?logo=espressif&logoColor=white)
![PlatformIO](https://img.shields.io/badge/build-PlatformIO-orange?logo=platformio&logoColor=white)
![C++](https://img.shields.io/badge/firmware-C%2B%2B-00599C?logo=cplusplus&logoColor=white)
![Web Serial](https://img.shields.io/badge/dashboard-Web%20Serial-4285F4?logo=googlechrome&logoColor=white)
![Faixa](https://img.shields.io/badge/faixa-20%E2%80%9360%C2%B0C-red)

</div>

---

## 📌 Visão Geral

Câmara isolada onde uma **resistência aquece** o ar e um **Peltier + ventoinha resfriam** (distúrbio). Um **ESP32** fecha a malha lendo a temperatura e modulando a potência via PWM. Foco da disciplina: o **estágio analógico de condicionamento de sinal** + a **lógica de controle digital**.

| Sinal | Papel | Cadeia física |
|---|---|---|
| 🌡️ **PV** | Temperatura interna | PT100 → Ponte Wheatstone → **AD620** → (filtro PB) → ADC ESP32 · **DHT22** valida a malha |
| ⚡ **MV** | Potência de aquecimento | PWM → opto **PC817** → driver push-pull → MOSFET **IRFZ44N** → resistência **4 Ω** |
| 📊 **Monitor** | Tensão / Corrente / Potência | **INA219** (I²C) no barramento da carga |
| ❄️ **DV** | Distúrbio de resfriamento | Peltier **TEC1-12706** + ventoinha (relé on/off) |

**Faixa:** 20 – 60 °C · **Potência:** 12 V DC · **Analógico:** 5 V DC · **Lógica:** 3,3 V

---

## 📷 Protótipo Físico

Caixa fechada em **placas de policarbonato**, com as **2 ventoinhas**, o **Peltier** (dissipador AMD no lado quente) e os **resistores de potência** já montados. A protoboard fica na tampa: ESP32 + INA219 + AD620 + driver push-pull.

<div align="center">

| Vista geral | Detalhe interno |
|:---:|:---:|
| ![Protótipo — vista geral](docs/images/prototipo-caixa-2026-07-01-a.jpeg) | ![Protótipo — detalhe interno](docs/images/prototipo-caixa-2026-07-01-b.jpeg) |
| Câmara + eletrônica na tampa | Ventoinha interna, resistores cerâmicos e cooler do Peltier |

</div>

---

## 🔁 Fluxo do Sistema

Do sensor ao atuador, com a malha fechada pelo firmware:

```mermaid
flowchart LR
    subgraph SENS["🌡️ Sensoriamento (PV)"]
        PT[PT100] --> BR[Ponte<br/>Wheatstone]
        BR --> IA[AD620<br/>InAmp]
        IA --> FI[Filtro PB<br/>fc≈1Hz]
        FI --> ADC[ADC<br/>GPIO34]
        DHT[DHT22]
    end

    subgraph CTRL["🧠 Controle (ESP32)"]
        LOOP{{"bang-bang<br/>+ histerese"}}
    end

    subgraph POW["⚡ Potência (MV)"]
        OPTO[Opto<br/>PC817] --> DRV[Driver<br/>push-pull<br/>BC546/BC556]
        DRV --> MOS[MOSFET<br/>IRFZ44N]
        MOS --> RES[Resistência<br/>4Ω / 36W]
    end

    subgraph PLANT["🔥 Câmara Térmica"]
        AR[Ar interno]
        FAN[Ventoinha<br/>+ Peltier]
    end

    ADC -. log .-> LOOP
    DHT -->|PV real| LOOP
    LOOP -->|PWM 1kHz| OPTO
    RES --> AR
    AR -->|calor| PT
    AR -->|calor| DHT
    FAN -. DV .-> AR
    INA[INA219<br/>I²C] -. V/I/P .-> LOOP
    RES --- INA

    classDef s fill:#1f2937,stroke:#60a5fa,color:#e5e7eb
    classDef c fill:#7c2d12,stroke:#fb923c,color:#fed7aa
    classDef p fill:#450a0a,stroke:#f87171,color:#fecaca
    class PT,BR,IA,FI,ADC,DHT s
    class LOOP c
    class OPTO,DRV,MOS,RES,INA p
```

### Malha de controle

```mermaid
flowchart LR
    SP([Setpoint<br/>35°C]) --> E((➖))
    E -->|erro| C[Controlador<br/>bang-bang + histerese]
    C -->|PWM / duty| A[Atuador<br/>opto→driver→MOSFET→R]
    A --> P[Planta<br/>câmara isolada]
    P --> M[Sensor<br/>DHT22 / PT100]
    M -->|PV| E
    D([Distúrbio<br/>Peltier+fan]) -.-> P

    classDef n fill:#0f172a,stroke:#38bdf8,color:#e2e8f0
    class SP,E,C,A,P,M,D n
```

> Hoje a malha fecha sobre o **DHT22** (validação rápida da planta). O caminho PT100→AD620→ADC é lido e logado em paralelo; entra na malha após calibração. PID (`pid.h`) já está pronto para substituir o bang-bang depois da caracterização por degrau.

---

## 🛠️ Esquemático Real (protótipo, 18/jun/2026)

<div align="center">

![Esquemático do protótipo](docs/images/prototipo-2026-06-18.jpeg)

</div>

Circuito efetivamente montado na bancada. Detalhes que divergem do desenho:

- **InAmp:** o desenho marca **AD623**, mas essa peça **queimou** e foi trocada por **AD620AN** (drop-in, porém `G = 1 + 49,4k/RG` e single-supply). O `RG = 750 Ω` (2×1,5k ∥) do desenho deu ganho ≈ 67 → **saturou**; será trocado por **resistor fixo** (sem trimpot), valor a definir (alvo `G ≈ 11–26`).
- **Ponte:** braços fixos **2×4,7 kΩ + 100 Ω** + PT100 no braço variável, **sem trimpot de balanceamento** (offset tratado na calibração 2 pontos do firmware).
- **Filtro Sallen-Key** projetado **não** consta no desenho — filtragem hoje é por média de 64 amostras em software.

<details>
<summary>📐 Circuito de condicionamento (ASCII)</summary>

```
        +5V (regulado)
          ├──────────┬──────────┐
         R1(4k7)    R2(4k7)      │
        ─┴──A      B─┴─          │
       R3(100Ω)   PT100(~108Ω)   │
          ├──────────┤          Vcc
         GND        GND          │
       (A)─────┐  ┌─────(B)      │
             ┌─▼──▼─┐            │
             │ AD620 │◀──────────┘
             │ RG ───┤◀── Resistor fixo → G ≈ 11–26 (valor a definir)
             │  Vout │
             └───┬───┘
                 ▼
         Filtro PB ativo (fc≈1Hz, R=160k C=1µF)  →  ESP32 GPIO34 (ADC1_CH6)
```

</details>

<details>
<summary>⚡ Circuito de potência (ASCII)</summary>

```
   ESP32 GPIO25 (PWM 1kHz)
        │
     [R 420Ω] ── LED PC817 ─┐
                            │  (isolamento lógico ↔ potência)
             ┌── fototransistor ──┐
       +12V ─┤ BC546 (NPN) push   │
             ├── bases ──[10Ω]── GATE IRFZ44N
             ┤ BC556 (PNP) pull   │
            1k                   Drain ── Resistência 2×2Ω/25W (4Ω) ── +12V (via INA219)
            GND                  Source ── GND (potência)
```

> ⚠️ GND lógico e GND de potência **separados** até o optoacoplador. `IRFZ44N` é proposital: o driver excita o gate em **12 V**, saturando o MOSFET standard (sem driver, exigiria `IRLZ44N` logic-level).

</details>

---

## 💻 Firmware

Estado atual (`firmware/src/main.cpp`):

- **Aquisição:** INA219 (V/I/P da carga, média + EMA anti-aliasing do PWM) · DHT22 (PV real) · PT100 via AD620 (logado).
- **Atuação:** PWM 1 kHz / 8 bits no GPIO25, limitado a `MAX_DUTY_PCT` (segurança — resistência 4 Ω puxa ~3 A em 100 %).
- **Controle:** bang-bang com histerese sobre o DHT22 (`pid.h` pronto p/ próximo passo).
- **Distúrbio (DV):** ventoinha + Peltier por **relé no GPIO26** — só perturbação, sem controle.

### Pipeline de telemetria

```mermaid
flowchart LR
    ESP[ESP32] -->|USB Serial<br/>115200| PORT[(Porta COM)]
    PORT --> TP[Teleplot<br/>VSCode]
    PORT --> WEB[serial-plotter<br/>Web Serial]
    WEB -->|comandos| PORT
    PORT --> ESP

    classDef n fill:#0f172a,stroke:#22c55e,color:#e2e8f0
    class ESP,PORT,TP,WEB n
```

Saída em formato **Teleplot** (`>nome:valor`) — consumida pela extensão do VSCode ou pelo dashboard web.

### Comandos serial (115200, LF)

| Comando | Ação |
|---|---|
| `35` | setpoint = 35 °C |
| `h0.2` | histerese = 0,2 °C |
| `d30` | duty de aquecimento = 30 % |
| `off` / `on` | desliga / liga o controle |
| `fan on` / `fan off` / `fan` | liga / desliga / comuta a ventoinha (DV) |

### Pinos

| Função | GPIO |
|---|---|
| PWM aquecimento | 25 |
| ADC PT100 (AD620) | 34 |
| I²C INA219 (SDA / SCL) | 21 / 22 |
| DHT22 (DAT) | 27 |
| Relé ventoinha/Peltier (DV) | 26 |

### Relé da ventoinha (DV)

- **Módulo relé 1 canal 5 V com opto** (Songle SRD-05VDC, 10 A/30 VDC — segura ~4 A).
- Ligação: `IN → GPIO26` · `VCC → 5V/VIN` · `GND → GND` · `COM + NO` em série na linha 12 V.
- `FAN_ACTIVE_LOW 1` no firmware (troque p/ `0` se inverter).
- Extras: **diodo flyback ≥ 5 A**, fonte 12 V ≥ 6 A, fio AWG18-20, **heatsink no lado quente do Peltier**.

---

## 📈 Serial Plotter (web)

Dashboard de telemetria próprio em `serial-plotter/index.html` — **HTML único, sem servidor, roda offline**.

- 🔌 **Web Serial API** (Chrome/Edge): conecta direto na ESP32, lê e envia comandos.
- 🎨 Gráficos canvas em tempo real: linha neon + área, retina, **crosshair + tooltip**.
- 🪟 Painéis **redimensionáveis**, autoscale ou min/max por série, janela de tempo ajustável.
- 👁️ **Olho** (estilo Fusion 360) pra ocultar/mostrar cada gráfico.
- 🚩 **Marcadores de evento:** degraus de `duty`/`SP`/`fan` marcam sozinhos; tecla **M** crava marca manual.
- ⚡ Botões rápidos de setpoint, controle ON/OFF e ventoinha ON/OFF.
- 💾 Cards de telemetria, pausar/limpar e **export CSV**.

> Uso: abrir o arquivo no Chrome/Edge → **Conectar** → escolher a porta COM. Fechar Teleplot/monitor antes (1 app por porta).

**Roadmap:** ✅ marcadores de evento · ⬜ overlay multi-série · ⬜ grid arrastável · ⬜ tema claro · ⬜ gravação + replay.

---

## 📂 Estrutura

```
firmware/       → ESP32 (PlatformIO, C++)
serial-plotter/ → Dashboard web (Web Serial + canvas)
simulation/     → LTspice (.asc)
hardware/       → BOM
docs/           → Relatório + imagens (esquemático)
data/           → Logs Serial (CSV)
```

---

## 🚀 Setup

**Firmware**
```bash
cd firmware
pio run --target upload      # firmware principal
pio device monitor
pio run -e relaytest -t upload   # teste isolado do relé (DV)
```

**Serial Plotter** — abrir `serial-plotter/index.html` no Chrome/Edge → **Conectar** → porta COM.

**Simulação** — abrir `.asc` no LTspice XVII / 24.

---

## ✅ Progresso

| Bloco | Status |
|---|:---:|
| Estágio de potência isolado (IRFZ44N + push-pull) | ✅ |
| Leitura ADC ESP32 | ✅ |
| Amplificação AD620 | ✅ |
| Sensor de corrente INA219 | ✅ |
| DHT22 (temperatura de validação) | ✅ |
| Malha aberta — degrau de duty por serial | ✅ |
| Malha fechada — bang-bang com histerese (DHT22) | ✅ |
| Serial Plotter web (Web Serial + marcadores) | ✅ |
| Ponte Wheatstone + calibração PT100 | ⬜ |
| Filtro passa-baixas (HW ou só software) | ⬜ |
| Distúrbio (DV) — relé no GPIO26 *(firmware pronto)* | ⬜ |
| PID firmware | ⬜ |
| Caixa estrutural (policarbonato, fans + Peltier + resistores) | ✅ |
| Caracterização da planta (degrau) + sintonia | ⬜ |
| Documentar resultados | ⬜ |

---

<div align="center">

*Para o contexto técnico completo (decisões, cálculos, BOM), veja [`AGENT.md`](AGENT.md).*

</div>
