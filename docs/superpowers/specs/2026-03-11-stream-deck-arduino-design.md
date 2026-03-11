# Stream Deck — Arduino Pro Micro

## Visao Geral

Stream Deck customizado usando Arduino Pro Micro (ATmega32U4) com matriz de 12 teclas (3 linhas x 4 colunas) e 4 potenciometros. O dispositivo se apresenta ao computador como um dispositivo USB composto: HID Keyboard + HID Consumer Control + MIDI. Todas as teclas e potenciometros sao configuraveis via protocolo serial texto, com persistencia na EEPROM.

## Hardware & Pinagem

### Matriz de teclas — 3 linhas x 4 colunas (12 teclas)

- 4 colunas (COLS): pinos `D2`, `D3`, `D4`, `D5`
- 3 linhas (ROWS): pinos `D6`, `D7`, `D8`
- Leitura por varredura com pull-up interno (sem resistores externos)
- Keypad library: `ROWS=3`, `COLS=4`, `rowPins={D6,D7,D8}`, `colPins={D2,D3,D4,D5}`

Disposicao logica (indice 0-11):

```
       Col0  Col1  Col2  Col3
Row0  [ 0]  [ 1]  [ 2]  [ 3]
Row1  [ 4]  [ 5]  [ 6]  [ 7]
Row2  [ 8]  [ 9]  [10]  [11]
```

### 4 Potenciometros

| Pot | Pino |
|-----|------|
| 0   | A0   |
| 1   | A1   |
| 2   | A2   |
| 3   | A3   |

## Interface USB

Dispositivo USB composto com tres interfaces via PluggableUSB:

1. **HID Keyboard** — para envio de atalhos de teclado (hotkeys)
2. **HID Consumer Control** — para controle de volume do sistema
3. **MIDI** — para envio de notas e Control Change

**Risco de integracao:** As bibliotecas MIDIUSB e HID-Project ambas usam PluggableUSB para registrar suas interfaces. A ordem de inclusao dos headers importa — `HID-Project` deve ser incluido antes de `MIDIUSB` para que ambos os descritores USB sejam registrados corretamente. Ha relatos de conflitos entre essas bibliotecas (ex: NicoHood/HID issue #113). Se durante a implementacao o host nao reconhecer o dispositivo MIDI, a alternativa e usar a biblioteca `Control Surface` que gerencia MIDI + HID nativamente, ou substituir `HID-Project` por uso direto de `HID_.AppendDescriptor()` com descritores customizados.

## Estrutura de Dados & EEPROM

### Layout da EEPROM

Total: 78 bytes de 1024 disponiveis.

| Endereco | Tamanho  | Conteudo                                        |
|----------|----------|-------------------------------------------------|
| 0        | 1 byte   | Magic byte (`0x5D`) — indica EEPROM inicializada |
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
- Teclas 0-11: Hotkey mapeadas para F13-F24 (modifier=0x00, velocity=0x00, reservado=0x00)
- Pots 0-3: MIDI CC 1, 2, 3, 4

## Protocolo Serial de Configuracao

### Parametros

- Baud rate: 115200 (USB-CDC opera em velocidade USB independente do baud configurado, entao nao ha custo em usar um valor alto)
- O modulo `serial_cmd` acumula caracteres em um buffer de linha ate receber `\n` (newline), e so entao parseia o comando
- Respostas: `OK <detalhes>` (sucesso) ou `ERR <mensagem>` (erro)

### Comandos

| Comando                                | Descricao                        | Exemplo                          |
|----------------------------------------|----------------------------------|----------------------------------|
| `SET KEY <n> HOTKEY <mod> <keycode>`   | Tecla como atalho de teclado     | `SET KEY 0 HOTKEY CTRL+SHIFT F13`|
| `SET KEY <n> MIDI NOTE <nota> <vel>`   | Tecla como nota MIDI             | `SET KEY 3 MIDI NOTE 60 127`     |
| `SET KEY <n> MIDI CC <cc> <value>`     | Tecla como MIDI CC momentaneo    | `SET KEY 5 MIDI CC 64 127`       |
| `SET POT <n> MIDI CC <cc>`            | Pot como MIDI CC                 | `SET POT 0 MIDI CC 7`            |
| `SET POT <n> VOLUME`                  | Pot como volume do sistema       | `SET POT 3 VOLUME`               |
| `SET CHANNEL <n>`                     | Canal MIDI (1-16)                | `SET CHANNEL 10`                 |
| `GET KEY <n>`                         | Mostra config de uma tecla       | `GET KEY 0`                      |
| `GET POT <n>`                         | Mostra config de um pot          | `GET POT 2`                      |
| `GET CHANNEL`                         | Mostra canal MIDI atual          | `GET CHANNEL`                    |
| `GET ALL`                             | Mostra toda a configuracao       | `GET ALL`                        |
| `RESET`                               | Restaura defaults de fabrica     | `RESET`                          |

### Formato de resposta do GET ALL

```
CHANNEL 1
KEY 0 HOTKEY NONE F13
KEY 1 HOTKEY NONE F14
...
KEY 11 HOTKEY NONE F24
POT 0 MIDI CC 1
POT 1 MIDI CC 2
POT 2 MIDI CC 3
POT 3 MIDI CC 4
OK
```

Cada linha segue o mesmo formato do GET individual. A ultima linha e `OK`.

Formato por tipo de pot:
- MIDI CC: `POT <n> MIDI CC <cc>`
- Volume: `POT <n> VOLUME`

### Modificadores validos para HOTKEY

`CTRL`, `SHIFT`, `ALT`, `GUI`, `NONE`, combinados com `+` (ex: `CTRL+ALT`). `NONE` indica sem modifier.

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

- Varredura delegada a biblioteca Keypad
- Debounce de 20ms via `keypad.setDebounceTime(20)` chamado no `setup()`
- Comportamento momentaneo para todos os tipos:
  - Na pressao: Hotkey press / MIDI Note On (nota, velocity) / MIDI CC (cc, value)
  - Na soltura: Hotkey release / MIDI Note Off (nota, velocity 0) / MIDI CC (cc, value 0)

### Potenciometros

- Leitura a cada ~10ms
- Media movel de 8 amostras para suavizar ruido
- Mapeamento de 10-bit (0-1023) para 7-bit (0-127)
- So envia novo valor quando difere do ultimo enviado (evita flood)
- MIDI CC: envia CC no canal configurado
- Volume: para cada mudanca de 1 unidade no valor filtrado (0-127), envia um evento HID Consumer Control VOLUME_UP ou VOLUME_DOWN. O firmware rastreia o ultimo valor enviado e envia a quantidade necessaria de steps para chegar ao novo valor.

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
  1. Inicializar Serial (115200 baud)
  2. Inicializar HID (Keyboard + Consumer Control)
  3. Verificar magic byte na EEPROM
     - Presente: carregar configuracoes da EEPROM para RAM
     - Ausente: gravar defaults de fabrica na EEPROM e carregar
  4. Inicializar Keypad com pinos e layout da matriz
  5. Configurar keypad.setDebounceTime(20)
  6. Inicializar array de medias moveis dos pots
  7. Enviar "READY" pela serial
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

**Nota:** Incluir `HID-Project` antes de `MIDIUSB` nos includes. Se houver conflito de descritores USB, substituir por biblioteca `Control Surface` como fallback.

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
- **serial_cmd** — le Serial, acumula em buffer de linha, parseia comandos, chama eeprom_manager para salvar
- **midi_out** — funcoes sendNoteOn, sendNoteOff, sendCC
- **hid_out** — funcoes pressKey, releaseKey, setVolume
