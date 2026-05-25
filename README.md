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
