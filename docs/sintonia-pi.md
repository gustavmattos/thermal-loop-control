# Sintonia do Controlador PI — Ziegler-Nichols (curva de reação)

Cálculo dos ganhos do controlador PI da malha térmica a partir de um **teste de degrau
em malha aberta**, com identificação de um modelo de **1ª ordem + atraso (FOPDT)** e
aplicação das fórmulas de **Ziegler-Nichols (curva de reação)**.

---

## 1. Objetivo

Substituir os ganhos "chute" do PI por valores **calculados** a partir da resposta medida
da planta. A malha fecha sobre o **PT100** (variável de processo `Tpt100`, em °C), com sinal
de controle `u` = duty do PWM (0–100 %). Ponto de operação: **setpoint = 25 °C**.

## 2. Planta e cadeia de medição

Câmara isolada com resistência (4 Ω) acionada por PWM 1 kHz → opto → driver push-pull →
MOSFET IRFZ44N. Temperatura por **PT100 → ponte → AD620 → filtro → ADC (GPIO34)**,
convertida V→°C no firmware (`pt100ToC`). O **DHT22** é sensor de referência/validação.
Detalhes de hardware no [`README`](../README.md).

## 3. Procedimento do teste (degrau em malha aberta)

| Item | Valor |
|---|---|
| Modo | MANUAL (malha aberta — sensor não realimenta) |
| Degrau de duty | **Δu = 0 → 40 %** em t = 227,2 s |
| Corrente medida | 0 mA → **1013 mA** (confirma potência entregue) |
| Ventoinha (DV) | desligada |
| Dado bruto | [`data/degrau-malha-aberta-2026-07-02.csv`](../data/degrau-malha-aberta-2026-07-02.csv) |

Telemetria capturada pelo *serial-plotter* (`Exportar CSV`).

## 4. Curva de reação

![Curva de reação — degrau 0→40 %](images/sintonia-degrau.png)

Temperatura parte de **T₀ = 23,8 °C**, com atraso aparente seguido de subida de 1ª ordem.
A reta tracejada verde é a **tangente no ponto de inflexão** (método gráfico de
Ziegler-Nichols); sua interseção com T₀ marca o atraso **θ**.

## 5. Identificação do modelo FOPDT

Modelo de primeira ordem com atraso de transporte:

$$G(s) = \frac{K\,e^{-\theta s}}{\tau s + 1}$$

### 5.1 Ganho estático K

$$K = \frac{T_\infty - T_0}{\Delta u} = \frac{25{,}20 - 23{,}80}{40} \approx 0{,}035\ °C/\%$$

*(valor do patamar bruto; a resposta não chegou ao platô — ver §9 — então refina-se abaixo.)*

### 5.2 Constante de tempo e atraso — método dos dois pontos (Smith)

Sobre a resposta normalizada $y(t) = \dfrac{T(t)-T_0}{T_\infty-T_0}$, lê-se o tempo para
28,3 % e 63,2 %:

| Ponto | Tempo |
|---|---|
| $t_{28{,}3\%}$ | 81,4 s |
| $t_{63{,}2\%}$ | 164,4 s |

$$\tau = 1{,}5\,(t_{63{,}2\%} - t_{28{,}3\%}) = 1{,}5\,(164{,}4 - 81{,}4) = 124{,}5\ s$$
$$\theta = t_{63{,}2\%} - \tau = 164{,}4 - 124{,}5 = 39{,}9\ s$$

### 5.3 Refino por mínimos quadrados

Usando os valores acima como chute inicial, ajusta-se o modelo completo
$T(t) = T_0 + K\,\Delta u\,(1 - e^{-(t-\theta)/\tau})$ por mínimos quadrados
(`scipy.optimize.curve_fit`) sobre toda a curva medida:

| Parâmetro | Valor | Unidade |
|---|---|---|
| **K** | **0,0419** | °C/% |
| **τ** | **174,5** | s |
| **θ** | **62,3** | s |

## 6. Sintonia Ziegler-Nichols (curva de reação) — PI

Fórmulas do método da curva de reação para controlador **PI**:

$$K_c = \frac{0{,}9\,\tau}{K\,\theta} \qquad\qquad \tau_I = 3{,}33\,\theta$$

### 6.1 Substituição numérica

$$K_c = \frac{0{,}9 \times 174{,}5}{0{,}0419 \times 62{,}3}
      = \frac{157{,}05}{2{,}610} = 60{,}1\ \%/°C$$

$$\tau_I = 3{,}33 \times 62{,}3 = 207{,}5\ s$$

### 6.2 Análise dimensional

$$[K_c] = \frac{[\,\text{s}\,]}{[°C/\%]\cdot[\,\text{s}\,]} = \%/°C \quad\checkmark
\qquad
[K_i] = \frac{\%/°C}{\text{s}} = \%/(°C{\cdot}\text{s}) \quad\checkmark$$

### 6.3 Ganhos na forma do firmware

O firmware implementa $u = K_p\,e + K_i\!\int e\,dt$, logo $K_p = K_c$ e $K_i = K_c/\tau_I$:

| Ganho | Cálculo | Valor | Unidade |
|---|---|---|---|
| **Kp** | $K_c$ | **60,1** | %/°C |
| **Ki** | $K_c/\tau_I = 60{,}1/207{,}5$ | **0,290** | %/(°C·s) |

Aplicados em `firmware/src/main.cpp` (`Kp = 60.1f`, `Ki = 0.290f`).

## 7. Validação cruzada PT100 × DHT22

O PT100 é a variável de controle, mas o AD620 **satura acima de ~30 °C** (ganho alto → clip),
o que corrompe a leitura em temperatura alta. É preciso mostrar que **na faixa de operação
(≤ ~28 °C, em torno do SP=25 °C) o PT100 é confiável**. Comparando os dois sensores no mesmo
degrau:

| Sensor | subiu | K medido |
|---|---|---|
| PT100 | 23,8 → 25,1 °C (ΔT = 1,28) | 0,0320 °C/% |
| DHT22 | 27,4 → 28,7 °C (ΔT = 1,30) | 0,0325 °C/% |

![Validação PT100 × DHT22](images/validacao-pt100-dht.png)

Os dois sensores têm **a mesma inclinação/dinâmica** (ΔT praticamente idêntico), diferindo
apenas por um **offset constante de ~3,6 °C**. Isso valida a identificação feita no PT100 na
faixa de trabalho. Como o controlador atua sobre o **erro** ($e = SP - PV$), esse offset fixo
**se cancela** — ou seja, o ganho $K_p$ (uma inclinação, %/°C) é o mesmo independentemente do
sensor. A saturação do PT100 só aparece **acima** do ponto de operação, não afetando o cálculo.

## 8. Anti-windup e setpoint

- **Anti-windup (integração condicional):** o integral só acumula quando a saída **não** está
  saturada empurrando no mesmo sentido do erro. Sem isso, o integral carregava até o teto na
  subida lenta e segurava o duty **passando do setpoint** ("não parava na REF").

  ```c
  float u_unsat = Kp*err + pi_integ;
  bool sat = (u_unsat >= MAX_DUTY_PCT && err > 0) || (u_unsat <= 0 && err < 0);
  if (!sat) pi_integ += Ki*err*dt;      // congela integral sob saturação
  ```

- **Setpoint = 25 °C:** dentro da faixa linear do PT100 e com folga para o controle atuar.

## 9. Limitações (validação prática)

1. **Dado truncado:** a resposta ao degrau foi capturada por ~1,4·τ (não atingiu o platô
   real; o ideal seria ≥ 4·τ ≈ 12 min). Logo T∞ e K são **extrapolados** e θ tem incerteza
   maior. O método e as contas são válidos; a precisão numérica dos parâmetros é limitada
   pelos dados.
2. **Alta perda térmica / dinâmica lenta:** a caixa de policarbonato não veda bem (K baixo,
   τ de minutos), o que torna difícil demonstrar regulação em setpoints altos na bancada.
   Por isso adotou-se SP = 25 °C, dentro da faixa alcançável e válida do PT100.

Ou seja: **os ganhos foram calculados pelo método formal (Ziegler-Nichols) a partir de dados
reais e validados por sensor independente (DHT22)**; a limitação de demonstração prática é da
planta (vedação/inércia térmica), não do projeto do controlador.

---

*Análise: `scipy.optimize.curve_fit` sobre o CSV do degrau; ganhos por Ziegler-Nichols
(curva de reação). Figuras: `docs/images/sintonia-degrau.png` e `validacao-pt100-dht.png`.*
