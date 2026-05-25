# Relatório — Controle de Malha Térmica

> Disciplina: Instrumentação — UFSC  
> Autores: Gustavo Mafra Terra Mattos · Marina Lobo Grisotti  
> Data: 2026

---

## 1. Introdução

<!-- Contexto, motivação, objetivo do trabalho -->

## 2. Descrição do Sistema

### 2.1 Planta

### 2.2 Variáveis de Processo

| Variável | Símbolo | Implementação |
|---|---|---|
| Process Variable | PV | PT100 → AD620 → ADC |
| Manipulated Variable | MV | PWM → MOSFET → Resistência |
| Disturbance Variable | DV | Peltier + ventoinha |

## 3. Circuito de Condicionamento de Sinal

### 3.1 Sensor PT100 e Ponte de Wheatstone

### 3.2 Amplificador de Instrumentação (AD620)

### 3.3 Filtro Passa-Baixas Ativo (Sallen-Key, fc ≈ 1 Hz)

## 4. Estágio de Potência

### 4.1 Isolamento via Optoacoplador

### 4.2 Chaveamento MOSFET

## 5. Controlador PID Digital

### 5.1 Discretização

### 5.2 Ganhos e Sintonia

| Parâmetro | Valor |
|---|---|
| Kp | |
| Ki | |
| Kd | |

## 6. Simulações LTspice

### 6.1 Circuito de Condicionamento

### 6.2 Estágio de Potência

## 7. Resultados Experimentais

### 7.1 Calibração do Sensor

### 7.2 Resposta ao Degrau

### 7.3 Rejeição de Distúrbio

## 8. Conclusão

## Referências

- IEC 60751 — Industrial Platinum Resistance Thermometers
- Datasheet AD620 — Analog Devices
- Datasheet IRLZ44N — Infineon
- Datasheet PC817 — Sharp Electronics
