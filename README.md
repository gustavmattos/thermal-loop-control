# Controle de Malha Térmica

> Trabalho de Instrumentação — UFSC  
> Autores: Gustavo Mafra Terra Mattos · Marina Lobo Grisotti

Planta didática de controle de temperatura em câmara isolada, baseada na bancada TEG-UFSC.

## Visão Geral

| Variável | Implementação |
|---|---|
| **PV** — Temperatura interna | PT100 → Ponte Wheatstone → AD620 → Filtro PB → ADC ESP32 |
| **MV** — Potência de aquecimento | PID digital → PWM → Opto 4N25 → MOSFET IRLZ44N → Resistência 10Ω/25W |
| **DV** — Distúrbio de resfriamento | Peltier TEC1-12706 + ventoinha |

**Faixa:** 20°C – 60°C | **MCU:** ESP32 | **Potência:** 12V DC | **Analógico:** 5V DC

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
         │ R=16k, C=10nF │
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

## Estrutura

```
firmware/       → ESP32 (PlatformIO, C++)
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

### Simulação
Abrir arquivos `.asc` no LTspice XVII ou LTspice 24.

## Progresso

- [ ] Caixa estrutural
- [ ] Ponte de Wheatstone + calibração
- [ ] Validar AD620
- [ ] Filtro passa-baixas
- [ ] Estágio de potência isolado
- [ ] Leitura ADC ESP32
- [ ] PID firmware
- [ ] Caracterização da planta (degrau)
- [ ] Sintonia PID
- [ ] Documentar resultados
