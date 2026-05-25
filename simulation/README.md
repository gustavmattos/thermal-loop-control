# Simulações LTspice

Abrir com LTspice XVII ou LTspice 24.

## Arquivos

| Pasta | Circuito | O que simular |
|---|---|---|
| `conditioning/` | Ponte Wheatstone + AD620 + Filtro PB | Resposta em frequência, ganho, ruído |
| `power_stage/` | Optoacoplador + MOSFET IRLZ44N | Chaveamento PWM, tempos de comutação |

## Como usar

1. Abrir `.asc` no LTspice
2. Rodar simulação (Run → Transient ou AC Analysis)
3. Exportar dados: `File → Export Data` → salvar em `../data/`
