<div align="center">

# Controle de Malha Térmica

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

## Visão Geral

Câmara isolada onde uma **resistência aquece** o ar e um **Peltier + ventoinha resfriam** (distúrbio). Um **ESP32** fecha a malha lendo a temperatura e modulando a potência via PWM. Foco da disciplina: o **estágio analógico de condicionamento de sinal** + a **lógica de controle digital**.

| Sinal | Papel | Cadeia física |
|---|---|---|
| **PV** | Temperatura interna | PT100 → Ponte Wheatstone → **AD620** → (filtro PB) → ADC ESP32 · **fecha a malha** (calibração V→°C no firmware) · **DHT22** de referência |
| **MV** | Potência de aquecimento | PWM → opto **PC817** → driver push-pull → MOSFET **IRFZ44N** → resistência **4 Ω** |
| **Monitor** | Tensão / Corrente / Potência | **INA219** (I²C) no barramento da carga |
| **DV** | Distúrbio de resfriamento | Peltier **TEC1-12706** + ventoinha (relé on/off) |

**Faixa:** 20 – 60 °C · **Potência:** 12 V DC · **Analógico:** 5 V DC · **Lógica:** 3,3 V

---

## Protótipo Físico

Caixa fechada em **placas de policarbonato**, com as **2 ventoinhas**, o **Peltier** (dissipador AMD no lado quente) e os **resistores de potência** já montados. A protoboard fica na tampa: ESP32 + INA219 + AD620 + driver push-pull.

<div align="center">

| Vista geral | Detalhe interno |
|:---:|:---:|
| ![Protótipo — vista geral](docs/images/prototipo-caixa-2026-07-01-a.jpeg) | ![Protótipo — detalhe interno](docs/images/prototipo-caixa-2026-07-01-b.jpeg) |
| Câmara + eletrônica na tampa | Ventoinha interna, resistores cerâmicos e cooler do Peltier |

</div>

---

## Fabricação (Corte a Laser)

A câmara é montada a partir de **chapas planas cortadas a laser** (policarbonato) e um **modelo 3D** de referência. Arquivos-fonte em [`Modelagem 3d/`](Modelagem%203d):

| Arquivo | Formato | Uso |
|---|---|---|
| [`Caixa termica.step`](Modelagem%203d/Caixa%20termica.step) | STEP | Modelo 3D completo (montagem — abrir em CAD) |
| [`Tampa Superior.dxf`](Modelagem%203d/corte-laser-dxf/Tampa%20Superior.dxf) | DXF | Face superior |
| [`Tampa Inferior.dxf`](Modelagem%203d/corte-laser-dxf/Tampa%20Inferior.dxf) | DXF | Face inferior |
| [`Tampa Frontal.dxf`](Modelagem%203d/corte-laser-dxf/Tampa%20Frontal.dxf) | DXF | Face frontal |
| [`Tampa Traseira.dxf`](Modelagem%203d/corte-laser-dxf/Tampa%20Traseira.dxf) | DXF | Face traseira |
| [`Tampa Esquerda e Direita.dxf`](Modelagem%203d/corte-laser-dxf/Tampa%20Esquerda%20e%20Direita.dxf) | DXF | Faces laterais |
| [`Chapa Interna Suporte Horizontal.dxf`](Modelagem%203d/corte-laser-dxf/Chapa%20Interna%20Suporte%20Horizontal.dxf) | DXF | Suporte interno horizontal |
| [`Chapa Interna Suporte Vertical.dxf`](Modelagem%203d/corte-laser-dxf/Chapa%20Interna%20Suporte%20Vertical.dxf) | DXF | Suporte interno vertical |

> **STEP** = geometria 3D paramétrica (referência de montagem). **DXF** = vetores 2D prontos pra máquina de corte a laser. As 7 chapas fecham a caixa + os suportes internos.

---

## Fluxo do Sistema

Do sensor ao atuador, com a malha fechada pelo firmware:

```mermaid
flowchart LR
    subgraph SENS["Sensoriamento (PV)"]
        PT[PT100] --> BR[Ponte<br/>Wheatstone]
        BR --> IA[AD620<br/>InAmp]
        IA --> FI[Filtro PB<br/>fc≈1Hz]
        FI --> ADC[ADC<br/>GPIO34]
        DHT[DHT22]
    end

    subgraph CTRL["Controle (ESP32)"]
        LOOP{{"MANUAL / ONOFF<br/>/ PI — selecionável"}}
    end

    subgraph POW["Potência (MV)"]
        OPTO[Opto<br/>PC817] --> DRV[Driver<br/>push-pull<br/>BC546/BC556]
        DRV --> MOS[MOSFET<br/>IRFZ44N]
        MOS --> RES[Resistência<br/>4Ω / 36W]
    end

    subgraph PLANT["Câmara Térmica"]
        AR[Ar interno]
        FAN[Ventoinha<br/>+ Peltier]
    end

    ADC -->|PV| LOOP
    DHT -. referência .-> LOOP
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
    SP([Setpoint<br/>25°C]) --> E(("Σ"))
    E -->|erro| C[Controlador<br/>ONOFF OU PI]
    C -->|PWM / duty| A[Atuador<br/>opto→driver→MOSFET→R]
    A --> P[Planta<br/>câmara isolada]
    P --> M[Sensor<br/>PT100 → AD620 · DHT22 ref]
    M -->|PV| E
    D([Distúrbio<br/>Peltier+fan]) -.-> P

    classDef n fill:#0f172a,stroke:#38bdf8,color:#e2e8f0
    class SP,E,C,A,P,M,D n
```

> A malha fecha sobre o **PT100** (variável de processo `Tpt100`), convertido V→°C por reta calibrada no firmware (`pt100ToC`, ajuste GeoGebra 02/jul: `T = 172·V − 447,85`). O **DHT22** vira só referência de validação. Controlador **selecionável** por serial/plotter: **MANUAL** (malha aberta, duty fixo), **ONOFF** (ON-OFF com histerese) ou **PI** (`u = Kp·e + Ki·∫e`, anti-windup por integração condicional). PI **sintonizado por Ziegler-Nichols** (`Kp = 60,1`, `Ki = 0,290`) a partir de um degrau de malha aberta — cálculo detalhado na [seção abaixo](#cálculo-do-controlador-pi) e em [`docs/sintonia-pi.md`](docs/sintonia-pi.md).

---

## Esquemático Real (protótipo, 18/jun/2026)

<div align="center">

![Esquemático do protótipo](docs/images/prototipo-2026-06-18.jpeg)

</div>

Circuito efetivamente montado na bancada. Detalhes que divergem do desenho:

- **InAmp:** o desenho marca **AD623**, mas essa peça **queimou** e foi trocada por **AD620AN** (drop-in, porém `G = 1 + 49,4k/RG` e single-supply). O `RG = 750 Ω` (2×1,5k ∥) do desenho deu ganho ≈ 67 → **saturou**; será trocado por **resistor fixo** (sem trimpot), valor a definir (alvo `G ≈ 11–26`).
- **Ponte:** braços fixos **2×4,7 kΩ + 100 Ω** + PT100 no braço variável, **sem trimpot de balanceamento** (offset tratado na calibração 2 pontos do firmware).
- **Filtro Sallen-Key** projetado **não** consta no desenho — filtragem hoje é por média de 64 amostras em software.

<details>
<summary>Circuito de condicionamento (ASCII)</summary>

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
<summary>Circuito de potência (ASCII)</summary>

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

## Resolução do ADC e Sensibilidade do Sensor

Ponto crítico do condicionamento analógico: **quantos °C cabem em 1 bit do conversor.**

O ADC do **ESP32** (SAR) tem **12 bits** → **4096 níveis** (0–4095 counts). Com a atenuação `ADC_11db` a fundo de escala é ≈ **3,3 V**, logo:

$$\text{LSB} = \frac{3{,}3\ \text{V}}{2^{12}} = \frac{3300\ \text{mV}}{4096} \approx \mathbf{0{,}806\ mV/count}$$

A sensibilidade **medida** da cadeia PT100 → ponte → AD620 (G≈23,5) hoje é ≈ **3,0 mV/°C**. Combinando:

| Grandeza | Valor | Cálculo |
|---|---|---|
| Bits do ADC | **12** | SAR nativo do ESP32 |
| Níveis | **4096** | 2¹² |
| Fundo de escala | **≈ 3,3 V** | atenuação `ADC_11db` |
| **LSB (quantum)** | **≈ 0,806 mV** | 3300 mV / 4096 |
| Sensibilidade da cadeia | **≈ 3,0 mV/°C** | ponte + AD620 (G≈23,5) |
| **Resolução efetiva** | **≈ 0,27 °C/count** | 0,806 / 3,0 → só **~3,7 counts/°C** |

> ⚠️ **Consequência:** cada grau ocupa só ~3,7 counts. O ruído do ADC (±alguns counts) vira **±0,3–1 °C de flutuação** na leitura — é o que se observa "pulando". Pior ainda, o sinal do PT100 fica num **pedestal de ~2,76 V** (offset da ponte), desperdiçando ~97 % da faixa do ADC. Média de N amostras reduz ruído por √N, mas o **teto de resolução é do hardware**, não do software.
>
> **Fix real (roadmap):** anular o pedestal (balancear a ponte / usar o pino `REF` do AD620) → só então **aumentar o ganho** para a faixa de trabalho (20–60 °C) ocupar boa parte de 0–3,3 V. Alvo ~100 mV/°C → ~124 counts/°C → resolução ~0,008 °C. Ordem importa: subir ganho **antes** de anular o offset satura o ADC.

---

## Firmware

Estado atual (`firmware/src/main.cpp`):

- **Aquisição:** INA219 (V/I/P da carga, média + EMA anti-aliasing do PWM) · **PT100 via AD620 = variável de controle** (`Tpt100`, com **blanking** — amostra sempre com aquecedor OFF — + mediana de 128 + EMA) · DHT22 (referência).
- **Atuação:** PWM 1 kHz / 8 bits no GPIO25, saturado em `MAX_DUTY_PCT = 100 %`.
- **Controle selecionável:** **MANUAL** (malha aberta, duty fixo) · **ONOFF** com histerese (aquece a `HEAT_DUTY_PCT = 50 %`) · **PI** (`u = Kp·e + Ki·∫e`, saturado 0–100 %, anti-windup por integração condicional). Boot em **MANUAL ativo**, `setpoint = 25 °C`. Ganhos **sintonizados por Ziegler-Nichols** (`Kp = 60,1`, `Ki = 0,290`) e ajustáveis ao vivo (`kp`/`ki`) — ver [Cálculo do Controlador PI](#cálculo-do-controlador-pi).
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
| `mode man` / `mode bb` / `mode pi` | modo: MANUAL (malha aberta) / ONOFF / PI |
| `duty 50` | vira MANUAL e aplica 50 % de duty |
| `kp 8` / `ki 0.15` | ganhos do PI (%/°C e %/(°C·s)) |
| `h0.2` | histerese = 0,2 °C (ONOFF) |
| `d50` | duty de aquecimento do ONOFF = 50 % |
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

## Cálculo do Controlador PI

Os ganhos do PI **não são chute** — saem de um **teste de degrau em malha aberta**, identificação de um modelo de **1ª ordem + atraso (FOPDT)** e aplicação das fórmulas de **Ziegler-Nichols (curva de reação)**. Memória de cálculo completa, dados e limitações em [`docs/sintonia-pi.md`](docs/sintonia-pi.md).

### 1. Teste de degrau (malha aberta)

Em MANUAL (sensor não realimenta), aplica-se um degrau de duty e registra-se a temperatura do PT100 pelo serial-plotter (`Exportar CSV`).

| Item | Valor |
|---|---|
| Degrau de duty | **Δu = 0 → 40 %** |
| Corrente medida | 0 → **1013 mA** (confirma potência entregue) |
| Temperatura inicial | **T₀ = 23,8 °C** · Ventoinha (DV): desligada |
| Dado bruto | [`data/degrau-malha-aberta-2026-07-02.csv`](data/degrau-malha-aberta-2026-07-02.csv) |

![Curva de reação — degrau 0→40 %](docs/images/sintonia-degrau.png)

### 2. Modelo FOPDT

$$G(s) = \frac{K\,e^{-\theta s}}{\tau s + 1}$$

Parâmetros por **método dos dois pontos (Smith)** — τ = 1,5·(t₆₃,₂% − t₂₈,₃%), θ = t₆₃,₂% − τ — e **refino por mínimos quadrados** (`scipy.optimize.curve_fit`) sobre `T(t) = T₀ + K·Δu·(1 − e^{−(t−θ)/τ})`:

| Parâmetro | Valor | Significado |
|---|---|---|
| **K** | **0,0419 °C/%** | ganho estático |
| **τ** | **174,5 s** | constante de tempo |
| **θ** | **62,3 s** | atraso de transporte |

### 3. Ziegler-Nichols (curva de reação) → PI

$$K_c = \frac{0{,}9\,\tau}{K\,\theta} = \frac{0{,}9 \times 174{,}5}{0{,}0419 \times 62{,}3} = 60{,}1\ \%/°C
\qquad
\tau_I = 3{,}33\,\theta = 207{,}5\ s$$

O firmware implementa $u = K_p\,e + K_i\!\int e\,dt$, logo $K_p = K_c$ e $K_i = K_c/\tau_I$:

| Ganho | Cálculo | Valor | Unidade |
|---|---|---|---|
| **Kp** | $K_c$ | **60,1** | %/°C |
| **Ki** | $K_c/\tau_I = 60{,}1/207{,}5$ | **0,290** | %/(°C·s) |

Aplicados em `firmware/src/main.cpp` (`Kp = 60.1f`, `Ki = 0.290f`). Setpoint de operação **25 °C** (faixa linear do PT100).

### 4. Validação cruzada PT100 × DHT22

O PT100 é a variável de controle, mas o AD620 **satura acima de ~30 °C**. Para provar que na faixa de operação (~25 °C) a identificação é confiável, compara-se com o DHT22 no mesmo degrau:

| Sensor | subiu | K medido |
|---|---|---|
| PT100 | 23,8 → 25,1 °C (ΔT = 1,28) | 0,0320 °C/% |
| DHT22 | 27,4 → 28,7 °C (ΔT = 1,30) | 0,0325 °C/% |

![Validação PT100 × DHT22](docs/images/validacao-pt100-dht.png)

Mesma inclinação/dinâmica (ΔT idêntico), diferindo só por **offset fixo ~3,6 °C** — que **se cancela** no erro ($e = SP - PV$), então $K_p$ (uma inclinação) independe do sensor.

> **Anti-windup (integração condicional):** o integral só acumula quando a saída **não** está saturada empurrando no sentido do erro. Sem isso o integral carregava até o teto na subida lenta e passava do setpoint.
>
> **Limitação prática:** a resposta ao degrau foi capturada por ~1,4·τ (não atingiu o platô), então T∞ e K são extrapolados — o método é válido, a precisão numérica é limitada pelos dados. A caixa de policarbonato não veda bem (K baixo, τ de minutos), dificultando regulação em setpoints altos; daí SP = 25 °C.

---

## Serial Plotter (web)

Dashboard de telemetria próprio em `serial-plotter/index.html` — **HTML único, sem servidor, roda offline**.

- **Web Serial API** (Chrome/Edge): conecta direto na ESP32, lê e envia comandos.
- Gráficos canvas em tempo real: linha neon + área, retina, **crosshair + tooltip**.
- Painéis **redimensionáveis**, autoscale ou min/max por série, janela de tempo ajustável.
- **Olho** (estilo Fusion 360) pra ocultar/mostrar cada gráfico.
- **Marcadores de evento:** degraus de `duty`/`SP`/`fan` marcam sozinhos (suprimidos no PI, onde o duty é contínuo); tecla **M** crava marca manual.
- **Painel de controle:** switch **malha aberta ⟷ fechada**; em malha fechada, rádio **ON-OFF / PI**; no PI, caixa para ajustar **Kp/Ki** ao vivo. As seleções mandam `mode man/bb/pi` + `kp`/`ki` pro firmware.
- **Sync pós-boot:** o ESP32 reinicia ao abrir a serial (DTR) e sobe em MANUAL; o plotter espera o firmware **falar** (banner `# Boot` ou 1º `>SP`) e reempurra o modo da UI — evita descasar painel × firmware.
- `SP` (setpoint) desenhado como **degrau (ZOH)** sobre os gráficos de temperatura; painel de **`u (duty)` fixado no topo**.
- Botões rápidos de setpoint e ventoinha; cards de telemetria, pausar/limpar e **export CSV**.

> Uso: abrir o arquivo no Chrome/Edge → **Conectar** → escolher a porta COM → esperar o boot. Fechar Teleplot/monitor antes (1 app por porta).

**Roadmap:** [x] marcadores de evento · [x] painel de controle (malha/modo/ganhos) · [ ] overlay multi-série · [ ] gravação + replay.

---

## Estrutura

```
firmware/       → ESP32 (PlatformIO, C++)
serial-plotter/ → Dashboard web (Web Serial + canvas)
simulation/     → LTspice (.asc)
hardware/       → BOM
Modelagem 3d/   → Modelo 3D (STEP) + DXF de corte a laser
docs/           → Relatório + imagens (esquemático)
data/           → Logs Serial (CSV)
```

---

## Setup

**Firmware**
```bash
cd firmware
pio run -e esp32dev -t upload     # firmware principal — SEMPRE com -e esp32dev
pio device monitor
pio run -e relaytest -t upload    # teste isolado do relé (DV)
```
> ⚠️ Use sempre `-e esp32dev`. Sem `-e`, o `pio run -t upload` flasha **os dois** ambientes em sequência e o `relaytest` **sobrescreve** o firmware de controle na placa.

**Serial Plotter** — abrir `serial-plotter/index.html` no Chrome/Edge → **Conectar** → porta COM.

**Simulação** — abrir `.asc` no LTspice XVII / 24.

---

## Progresso

| Bloco | Status |
|---|:---:|
| Estágio de potência isolado (IRFZ44N + push-pull) | [x] |
| Leitura ADC ESP32 | [x] |
| Amplificação AD620 | [x] |
| Sensor de corrente INA219 | [x] |
| DHT22 (temperatura de validação) | [x] |
| Malha aberta (MANUAL) — duty fixo por serial/plotter | [x] |
| Malha fechada — ONOFF com histerese (**PT100**) | [x] |
| Malha fechada — **PI** (sintonizado por Ziegler-Nichols) | [x] |
| Serial Plotter web (Web Serial + painel de controle) | [x] |
| Calibração PT100 V→°C (reta GeoGebra — refinar faixa) | [~] |
| Ponte Wheatstone + resolução do ADC (melhorar HW) | [ ] |
| Filtro passa-baixas (HW ou só software) | [ ] |
| Distúrbio (DV) — relé no GPIO26 *(firmware pronto)* | [ ] |
| Caixa estrutural (policarbonato, fans + Peltier + resistores) | [x] |
| **Caracterização da planta (degrau) + sintonia do PI** | [x] |
| Documentar resultados | [~] |

---

<div align="center">

*Para o contexto técnico completo (decisões, cálculos, BOM), veja [`AGENT.md`](AGENT.md).*

</div>
