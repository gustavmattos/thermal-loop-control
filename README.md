# Controle de Malha Térmica

> Trabalho de Instrumentação — UFSC  
> Autores: Gustavo Mafra Terra Mattos · Marina Lobo Grisotti

Planta didática de controle de temperatura em câmara isolada, baseada na bancada TEG-UFSC.

## Visão Geral

| Variável | Implementação |
|---|---|
| **PV** — Temperatura interna | PT100 → Ponte Wheatstone → AD620 → Filtro PB → ADC ESP32  ·  **DHT22** (validação/malha) |
| **MV** — Potência de aquecimento | Controle digital → PWM → Opto PC817 → driver push-pull → MOSFET **IRFZ44N** → Resistência 4Ω |
| **Monitor** — Tensão/Corrente/Potência | **INA219** (I²C) no barramento da carga |
| **DV** — Distúrbio de resfriamento | Peltier TEC1-12706 + ventoinha |

**Faixa:** 20°C – 60°C | **MCU:** ESP32 | **Potência:** 12V DC | **Analógico:** 5V DC

> Os diagramas abaixo são conceituais. O protótipo atual usa **IRFZ44N + driver push-pull**, resistência **4Ω** e **INA219** monitorando V/I/P da carga.

## Diagrama de Blocos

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

## Circuito de Condicionamento de Sinal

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

## Circuito de Potência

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
          │ ┌─┘ Catodo           │        │             │
          └─┼──── GND            │   S    │◀──┐         │
            │                   └────────┘   │         │
            │  (lado isolado)                │      ┌──┴──┐
            │                               │      │ R   │ 10k pull-down
            │  ┌─── Coletor ────── +5V      │      └──┬──┘
            │  │                            │         │
          ┌─▼──▼─┐                          │         │
          │ ─    │ Fototransistor           │         │
          │   ─  │                          ▼         ▼
          │      │                         GND       GND
          └──┬───┘
             │ Emissor ── R(220Ω) ── Gate IRLZ44N
             │
            GND (lado de potência)
```

> **Atenção:** GND do ESP32 e GND do circuito de potência **devem ser separados** até o optoacoplador.

## Firmware — Modos de Operação

Estado atual (`firmware/src/main.cpp`):

- **Aquisição:** INA219 (V/I/P da carga, I²C) + DHT22 (temperatura real) + PT100 via AD620 (logado).
- **Atuação:** PWM 1 kHz / 8 bits no GPIO25, limitado a `MAX_DUTY_PCT` (segurança).
- **Controle (malha fechada):** bang-bang com histerese sobre o DHT22 — valida a planta antes de sintonizar PID (`pid.h` pronto p/ próximo passo).
- **Distúrbio (DV):** ventoinha + Peltier (~4 A @12V) acionados on/off por **relé no GPIO26** — só perturbação, sem controle.

### Comandos serial (115200, LF)
| Comando | Ação |
|---|---|
| `35`   | setpoint = 35 °C |
| `h0.2` | histerese = 0,2 °C |
| `d30`  | duty de aquecimento = 30 % |
| `off` / `on` | desliga / liga o controle |
| `fan on` / `fan off` / `fan` | liga / desliga / comuta a ventoinha (DV) |

Saída em formato Teleplot (`>nome:valor`) → consumida pelo Serial Plotter.

### Pinos
| Função | GPIO |
|---|---|
| PWM aquecimento | 25 |
| ADC PT100 (AD620) | 34 |
| I²C INA219 (SDA / SCL) | 21 / 22 |
| DHT22 (DAT) | 27 |
| Relé ventoinha/Peltier (DV) | 26 |

### Relé da ventoinha (DV)
- **Módulo relé 1 canal 5V com optoacoplador** (Songle SRD-05VDC, 10A/30VDC — segura ~4 A).
- Ligação: `IN → GPIO26` · `VCC → 5V/VIN` · `GND → GND` · `COM + NO` em série na linha 12V.
- `FAN_ACTIVE_LOW 1` no firmware (módulos comuns acionam em LOW; trocar p/ 0 se inverter).
- Extras de potência: **diodo flyback ≥5 A** na carga, fonte 12V ≥6 A, fio AWG18-20, **heatsink no lado quente do Peltier**.

## Serial Plotter (web)

Dashboard de telemetria próprio em `serial-plotter/index.html` — HTML único, sem servidor, roda offline.

- **Web Serial API** (Chrome/Edge): conecta direto na ESP32, lê e envia comandos.
- Gráficos canvas em tempo real: linha neon + área, retina (devicePixelRatio), ticks arredondados, **crosshair + tooltip**.
- Painéis **redimensionáveis**, autoscale ou min/max por série, janela de tempo ajustável.
- **Olho** (estilo Fusion 360) pra ocultar/mostrar cada gráfico.
- **Marcadores de evento:** degraus de `duty`/`SP`/`fan` marcam sozinhos (linha + tag); hover = detalhe; tecla **M** crava marca manual.
- Botões rápidos de setpoint, controle ON/OFF e **ventoinha ON/OFF**.
- Cards de telemetria, pausar/limpar e **export CSV**.
- Identidade visual escura (ref. KARTUP.PRO Coach).

Uso: abrir o arquivo no Chrome/Edge → **Conectar** → escolher a porta COM. Fechar Teleplot/monitor antes (1 app por porta).

### Roadmap do plotter
- [x] Marcadores de evento (degraus de duty/setpoint/fan + manual)
- [ ] Overlay de várias séries no mesmo painel (ex: SP + Tdht)
- [ ] Grid de painéis arrastável / reordenável
- [ ] Tema claro / paletas
- [ ] Gravação de sessão + replay

## Estrutura

```
firmware/       → ESP32 (PlatformIO, C++)
serial-plotter/ → Dashboard web (Web Serial + canvas)
simulation/     → LTspice (.asc)
hardware/       → BOM
docs/           → Relatório Markdown + imagens
data/           → Logs Serial (CSV)
```

## Setup

### Firmware
```bash
cd firmware
pio run --target upload
pio device monitor
```

### Serial Plotter
Abrir `serial-plotter/index.html` no Chrome ou Edge → **Conectar** → escolher a porta COM.

### Simulação
Abrir arquivos `.asc` no LTspice XVII ou LTspice 24.

## Progresso

- [ ] Caixa estrutural
- [ ] Ponte de Wheatstone + calibração PT100
- [x] Validar AD620
- [ ] Filtro passa-baixas
- [x] Estágio de potência isolado (IRFZ44N + push-pull)
- [x] Leitura ADC ESP32
- [x] Sensor de corrente INA219
- [x] DHT22 (temperatura de validação)
- [x] Malha aberta — degrau de duty por serial
- [x] Malha fechada — bang-bang com histerese (DHT22)
- [x] Serial Plotter web (Web Serial + canvas + marcadores de evento)
- [ ] Distúrbio (DV) — relé ventoinha/Peltier no GPIO26 *(firmware pronto, montar hardware)*
- [ ] PID firmware
- [ ] Caracterização da planta (degrau)
- [ ] Sintonia PID
- [ ] Documentar resultados
