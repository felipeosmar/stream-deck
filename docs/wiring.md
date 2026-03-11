# Stream Deck — Guia de Ligacoes

## Arduino Pro Micro — Pinout utilizado

```
         +--------+
         | USB    |
    D1 --|        |-- RAW
    D0 --|        |-- GND
    GND -|        |-- RST
    GND -|        |-- VCC
 *  D2 --|        |-- A3  * (POT 3)
 *  D3 --|        |-- A2  * (POT 2)
 *  D4 --|        |-- A1  * (POT 1)
 *  D5 --|        |-- A0  * (POT 0)
 *  D6 --|        |-- D15
 *  D7 --|        |-- D14
 *  D8 --|        |-- D16
    D9 --|        |-- D10
         +--------+

  * = pinos utilizados pelo Stream Deck
```

## Matriz de Teclas (3 linhas x 4 colunas)

### Esquema de ligacao

Cada tecla e um botao momentaneo (push button) conectado entre uma linha (ROW) e uma coluna (COL).
Nao sao necessarios resistores externos — o firmware usa pull-up interno do ATmega32U4.

```
          COL0(D2)   COL1(D3)   COL2(D4)   COL3(D5)
             |          |          |          |
ROW0(D6) ---[SW0]------[SW1]------[SW2]------[SW3]---
             |          |          |          |
ROW1(D7) ---[SW4]------[SW5]------[SW6]------[SW7]---
             |          |          |          |
ROW2(D8) ---[SW8]------[SW9]------[SW10]-----[SW11]--
             |          |          |          |
```

### Tabela de conexoes

| Tecla | Indice | Pino ROW | Pino COL |
|-------|--------|----------|----------|
| SW0   | 0      | D6       | D2       |
| SW1   | 1      | D6       | D3       |
| SW2   | 2      | D6       | D4       |
| SW3   | 3      | D6       | D5       |
| SW4   | 4      | D7       | D2       |
| SW5   | 5      | D7       | D3       |
| SW6   | 6      | D7       | D4       |
| SW7   | 7      | D7       | D5       |
| SW8   | 8      | D8       | D2       |
| SW9   | 9      | D8       | D3       |
| SW10  | 10     | D8       | D4       |
| SW11  | 11     | D8       | D5       |

### Como funciona

1. Cada botao tem dois terminais
2. Um terminal vai para o pino da LINHA (ROW)
3. O outro terminal vai para o pino da COLUNA (COL)
4. Nao precisa de diodos se nao houver necessidade de detectar 3+ teclas simultaneas (NKRO)

## Potenciometros

### Esquema de ligacao

Cada potenciometro tem 3 pinos. Usar potenciometros lineares (B10K ou B100K recomendado).

```
     VCC (5V)
       |
       +---[Pot 0 pino 3]
       |       |
       |   [Pot 0 pino 2 (wiper)] ----> A0
       |       |
       +---[Pot 0 pino 1]
       |
      GND


     VCC (5V)
       |
       +---[Pot 1 pino 3]
       |       |
       |   [Pot 1 pino 2 (wiper)] ----> A1
       |       |
       +---[Pot 1 pino 1]
       |
      GND


     VCC (5V)
       |
       +---[Pot 2 pino 3]
       |       |
       |   [Pot 2 pino 2 (wiper)] ----> A2
       |       |
       +---[Pot 2 pino 1]
       |
      GND


     VCC (5V)
       |
       +---[Pot 3 pino 3]
       |       |
       |   [Pot 3 pino 2 (wiper)] ----> A3
       |       |
       +---[Pot 3 pino 1]
       |
      GND
```

### Tabela de conexoes

| Pot | Pino 1 (esquerdo) | Pino 2 (central/wiper) | Pino 3 (direito) |
|-----|--------------------|-----------------------|-------------------|
| 0   | GND                | A0                    | VCC (5V)          |
| 1   | GND                | A1                    | VCC (5V)          |
| 2   | GND                | A2                    | VCC (5V)          |
| 3   | GND                | A3                    | VCC (5V)          |

### Notas

- **Pino 1 (GND):** Girar o pot totalmente para este lado = valor 0
- **Pino 3 (VCC):** Girar o pot totalmente para este lado = valor 127
- Se o sentido estiver invertido, basta trocar os fios do pino 1 e pino 3
- Usar VCC do Arduino Pro Micro (5V no RAW ou regulado)

## Resumo de pinos

| Pino Arduino | Funcao           |
|-------------|------------------|
| D2          | Coluna 0 (COL0)  |
| D3          | Coluna 1 (COL1)  |
| D4          | Coluna 2 (COL2)  |
| D5          | Coluna 3 (COL3)  |
| D6          | Linha 0 (ROW0)   |
| D7          | Linha 1 (ROW1)   |
| D8          | Linha 2 (ROW2)   |
| A0          | Potenciometro 0  |
| A1          | Potenciometro 1  |
| A2          | Potenciometro 2  |
| A3          | Potenciometro 3  |
| VCC         | Alimentacao pots  |
| GND         | Referencia pots   |
