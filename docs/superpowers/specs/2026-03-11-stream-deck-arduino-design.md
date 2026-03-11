# Stream Deck — Arduino Pro Micro

## Visao Geral

Stream Deck customizado usando Arduino Pro Micro (ATmega32U4) com matriz de 12 teclas (4x3) e 4 potenciometros. O dispositivo se apresenta ao computador como um dispositivo USB composto: HID Keyboard + HID Consumer Control + MIDI. Todas as teclas e potenciometros sao configuraveis via protocolo serial texto, com persistencia na EEPROM.

## Hardware & Pinagem

### Matriz de teclas 4x3 (12 teclas)

- 4 colunas: pinos `D2`, `D3`, `D4`, `D5`
- 3 linhas: pinos `D6`, `D7`, `D8`
- Leitura por varredura com pull-up interno (sem resistores externos)

Disposicao logica (indice 0-11):

```
[ 0][ 1][ 2][ 3]
[ 4][ 5][ 6][ 7]
[ 8][ 9][10][11]
```

### 4 Potenciometros

| Pot | Pino |
|-----|------|
| 0   | A0   |
| 1   | A1   |
| 2   | A2   |
| 3   | A3   |

## Interface USB

Dispositivo USB composto com tres interfaces:

1. **HID Keyboard** — para envio de atalhos de teclado (hotkeys)
2. **HID Consumer Control** — para controle de volume do sistema
3. **MIDI** — para envio de notas e Control Change

## Estrutura de Dados & EEPROM

### Layout da EEPROM

Total estimado: ~110 bytes de 1024 disponiveis.

| Endereco | Tamanho  | Conteudo                                        |
|----------|----------|-------------------------------------------------|
| 0        | 1 byte   | Magic byte (`0xSD`) — EEPROM inicializada       |
| 1        | 1 byte   | Canal MIDI (1-16)                                |
| 2-61     | 60 bytes | Configuracao das 12 teclas (5 bytes cada)        |
| 62-77    | 16 bytes | Configuracao dos 4 pots (4 bytes cada)           |

### Configuracao por tecla (5 bytes)

| Byte | Conteudo                                                      |
|------|---------------------------------------------------------------|
| 0    | Tipo: `0x01` = Hotkey, `0x02` = MIDI Note, `0x03` = MIDI CC  |
| 1    | Modifier bitmask (Ctrl/Shift/Alt/GUI) — usado so em Hotkey    |
| 2    | Keycode HID, ou nota MIDI, ou CC number                       |
| 3    | Velocity / CC value (MIDI) ou `0x00` (Hotkey)                 |
| 4    | Reservado (futuro)                                            |

### Configuracao por pot (4 bytes)

| Byte | Conteudo                                            |
|------|-----------------------------------------------------|
| 0    | Tipo: `0x01` = MIDI CC, `0x02` = Volume do sistema  |
| 1    | CC number (MIDI) ou `0x00` (volume)                  |
| 2-3  | Reservado (futuro)                                   |

### Defaults de fabrica

Aplicados quando magic byte nao encontrado:

- Canal MIDI: 1
- Teclas 0-11: Hotkey mapeadas para F13-F24
- Pots 0-3: MIDI CC 1, 2, 3, 4

## Protocolo Serial de Configuracao

### Parametros

- Baud rate: 9600
- Respostas: `OK <detalhes>` (sucesso) ou `ERR <mensagem>` (erro)

### Comandos

| Comando                                | Descricao                        | Exemplo                          |
|----------------------------------------|----------------------------------|----------------------------------|
| `SET KEY <n> HOTKEY <mod> <keycode>`   | Tecla como atalho de teclado     | `SET KEY 0 HOTKEY CTRL+SHIFT F13`|
| `SET KEY <n> MIDI NOTE <nota> <vel>`   | Tecla como nota MIDI             | `SET KEY 3 MIDI NOTE 60 127`     |
| `SET KEY <n> MIDI CC <cc> <value>`     | Tecla como MIDI CC toggle        | `SET KEY 5 MIDI CC 64 127`       |
| `SET POT <n> MIDI CC <cc>`            | Pot como MIDI CC                 | `SET POT 0 MIDI CC 7`            |
| `SET POT <n> VOLUME`                  | Pot como volume do sistema       | `SET POT 3 VOLUME`               |
| `SET CHANNEL <n>`                     | Canal MIDI (1-16)                | `SET CHANNEL 10`                 |
| `GET KEY <n>`                         | Mostra config de uma tecla       | `GET KEY 0`                      |
| `GET POT <n>`                         | Mostra config de um pot          | `GET POT 2`                      |
| `GET CHANNEL`                         | Mostra canal MIDI atual          | `GET CHANNEL`                    |
| `GET ALL`                             | Mostra toda a configuracao       | `GET ALL`                        |
| `RESET`                               | Restaura defaults de fabrica     | `RESET`                          |

### Modificadores validos para HOTKEY

`CTRL`, `SHIFT`, `ALT`, `GUI`, combinados com `+` (ex: `CTRL+ALT`)

### Keycodes validos para HOTKEY

`F1`-`F24`, `A`-`Z`, `0`-`9`, `ENTER`, `ESC`, `SPACE`, `TAB`, `UP`, `DOWN`, `LEFT`, `RIGHT`

### Erros

| Codigo                  | Causa                             |
|-------------------------|-----------------------------------|
| `ERR UNKNOWN_CMD`       | Comando nao reconhecido           |
| `ERR KEY_OUT_OF_RANGE`  | Indice de tecla fora de 0-11      |
| `ERR POT_OUT_OF_RANGE`  | Indice de pot fora de 0-3         |
| `ERR CHANNEL_OUT_OF_RANGE` | Canal MIDI fora de 1-16        |
| `ERR INVALID_MODIFIER`  | Modifier nao reconhecido          |
| `ERR INVALID_KEYCODE`   | Keycode nao reconhecido           |
| `ERR MISSING_PARAMS`    | Parametros insuficientes          |

## Logica de Leitura & Processamento

### Matriz de teclas

- Varredura a cada ~5ms
- Debounce de 20ms (estado estavel por 20ms para confirmar)
- Na pressao: envia acao conforme tipo (Hotkey press, MIDI Note On, MIDI CC com value)
- Na soltura: envia acao inversa (Hotkey release, MIDI Note Off, MIDI CC com value 0)

### Potenciometros

- Leitura a cada ~10ms
- Media movel de 8 amostras para suavizar ruido
- Mapeamento de 10-bit (0-1023) para 7-bit (0-127)
- So envia novo valor quando difere do ultimo enviado (evita flood)
- MIDI CC: envia CC no canal configurado
- Volume: envia HID Consumer Control (Volume Up/Down incremental)

### Loop principal

```
loop() {
  1. Varrer matriz de teclas -> detectar mudancas -> executar acoes
  2. Ler potenciometros -> filtrar -> detectar mudancas -> executar acoes
  3. Verificar serial -> parsear comando -> executar configuracao
}
```

Prioridade: teclado e pots primeiro (baixa latencia), serial por ultimo (nao e time-critical).

## Fluxo de Inicializacao

```
setup() {
  1. Inicializar Serial (9600 baud)
  2. Inicializar HID (Keyboard + Consumer Control)
  3. Verificar magic byte na EEPROM
     - Presente: carregar configuracoes da EEPROM para RAM
     - Ausente: gravar defaults de fabrica na EEPROM e carregar
  4. Inicializar Keypad com pinos e layout da matriz
  5. Inicializar array de medias moveis dos pots
  6. Enviar "READY" pela serial
}
```

## Tratamento de Erros

- Erros de protocolo serial retornam mensagens `ERR` descritivas
- Escrita na EEPROM so ocorre em comandos `SET` ou `RESET` (nunca no loop)
- Sem watchdog — loop simples e deterministico
- Sem wear-leveling — ~100.000 ciclos por celula e suficiente para uso esporadico

## Bibliotecas

| Biblioteca   | Funcao                                      |
|-------------|---------------------------------------------|
| `MIDIUSB`   | Envio de mensagens MIDI via USB nativo       |
| `HID-Project`| Keyboard e Consumer Control HID             |
| `Keypad`    | Varredura da matriz de teclas                |
| `EEPROM`    | Leitura/escrita da EEPROM (core do Arduino)  |

## Estrutura de Arquivos

```
stream-deck/
  stream-deck.ino      # Setup, loop principal, includes
  config.h             # Defines (pinos, constantes, defaults)
  eeprom_manager.h     # Leitura/escrita/reset da EEPROM
  eeprom_manager.cpp
  key_matrix.h         # Varredura da matriz e execucao de acoes das teclas
  key_matrix.cpp
  pots.h               # Leitura dos pots, filtro, execucao de acoes
  pots.cpp
  serial_cmd.h         # Parser de comandos serial
  serial_cmd.cpp
  midi_out.h           # Wrapper para envio MIDI (Note On/Off, CC)
  midi_out.cpp
  hid_out.h            # Wrapper para envio HID (Keyboard, Consumer)
  hid_out.cpp
```

### Responsabilidades

- **config.h** — pinos, tamanho da matriz, tamanho do filtro, magic byte, enderecos EEPROM
- **eeprom_manager** — load/save/reset das configuracoes, abstrai enderecos
- **key_matrix** — inicializa Keypad, detecta press/release, chama midi_out ou hid_out
- **pots** — le analogicos, aplica media movel, detecta mudancas, chama midi_out ou hid_out
- **serial_cmd** — le Serial, parseia comandos, chama eeprom_manager para salvar
- **midi_out** — funcoes sendNoteOn, sendNoteOff, sendCC
- **hid_out** — funcoes pressKey, releaseKey, setVolume
