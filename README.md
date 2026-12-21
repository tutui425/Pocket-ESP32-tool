# Pocket ESP32 Tool / ESP32Pocket

Projeto de firmware portátil baseado em ESP32. Este repositório preserva o histórico do **Pocket ESP32 Tool v1.5** e passa a documentar também a nova geração **ESP32Pocket v2.0** e **ESP32Pocket v2.5 Metro Edition Rev.11**.

> **Importante:** a v1.5 é histórica e está marcada como não compilável. Não a use como base atual. A v2.0 é uma revisão PRE-ALPHA, ainda sem validação final de build/teste físico. A v2.5 Rev.11 foi compilada e testada fisicamente pelo autor na ESP32-S3 N16R8, com resultado positivo.

## Versões

| Versão | Plataforma | Estado |
|---|---|---|
| Pocket ESP32 Tool v1.5 | ESP32 clássico, OLED SSD1306 | Arquivo histórico; não compila |
| ESP32Pocket v2.0 | ESP32-S3 N16R8, ST7735 | PRE-ALPHA; revisão estática, requer build e validação |
| ESP32Pocket v2.5 Metro Rev.11 | ESP32-S3 N16R8, ST7735/LVGL | Build e teste físico confirmados pelo autor |

## Hardware principal (v2.x)

- Placa **ESP32-S3 N16R8**: 16 MB flash e 8 MB PSRAM OPI.
- Display TFT **ST7735 1,8", 128×160**, interface SPI.
- Amplificador I2S **MAX98357A** e alto-falante compatível.
- Teclado USB compatível com USB HID Host.
- LED RGB endereçável WS2812 integrado (GPIO48).
- Alimentação USB adequada à placa e periféricos.
- RTC DS3231 para a v2.0; **a Rev.11 não depende de DS3231/RTClib** e usa NTP para relógio/alarmes.

### Pinagem documentada

| Função | GPIO | Observação |
|---|---:|---|
| MAX98357A BCLK | 16 | I2S |
| MAX98357A WS/LRC | 17 | I2S |
| MAX98357A DIN | 18 | I2S |
| WS2812 onboard | 48 | RGB |
| USB HID D− | 19 | USB Host |
| USB HID D+ | 20 | USB Host |
| DS3231 SDA | 8 | I2C, v2.0 |
| DS3231 SCL | 9 | I2C, v2.0 |
| ST7735 SCK | 12 | SPI, v2.0; validar na placa |
| ST7735 MOSI/SDA | 11 | SPI, não é SDA I2C |
| ST7735 CS | 10 | Validar na placa |
| ST7735 DC/A0 | 7 | Validar na placa |
| ST7735 RESET | 6 | Validar na placa |
| ST7735 BL/LED | 5 | PWM proposto/testado para backlight pelo autor |

**Atenção à pinagem do TFT:** GPIOs 5, 6, 7, 10, 11 e 12 devem ser conferidos na revisão exata da placa e contra periféricos onboard. O módulo ST7735 descrito usa VCC de **3,3 V**. Não aplique 5 V ao VCC desse módulo. A linha SDA do display é MOSI SPI, não o SDA do RTC. A variante de inicialização (BLACKTAB/GREENTAB/REDTAB) pode depender do módulo.

### Teclado USB

O teclado deve ser compatível com USB HID Host e com a ligação USB utilizada pelo firmware. Na base v2.0, D−/D+ são GPIO19/20 e a dependência indicada é EspUsbHost 2.11.1, layout PT-BR. Consulte o código e a configuração de cada revisão antes de conectar.

## Recursos da v2.0

A v2.0 é a migração da base funcional v1.6 para display colorido ST7735:

- Launcher com aparência de celular, ícones e barra superior com hora e estados Wi-Fi.
- Display ST7735 128×160 e dois framebuffers RGB565 (40 KiB cada).
- Relógio, calendário, ajuste de data/hora, cronômetro, timer, Snake e informações do sistema.
- Ajustes de brilho do backlight, volume, som e timeout de tela.
- Wi-Fi AP+STA: ponto de acesso local permanece disponível durante conexão STA.
- Painel web para configurar Wi-Fi, estações de rádio, enviar mensagem à tela, redefinir PIN e OTA.
- Tela de bloqueio com PIN de 4 a 8 dígitos, hash SHA-256 com salt/iterações, bloqueio automático/manual e espera após tentativas incorretas.
- Music Studio: piano pelo teclado, timbre chiptune, quatro canais, sequenciador de 16 passos, BPM, gravação e salvamento de padrões.
- WebRadio: estações de exemplo, URLs personalizadas e favoritos.
- Áudio pelo MAX98357A usando ESP32-audioI2S; saída mono e compartilhada entre apps.

### Controles da v2.0

- Launcher: setas, Enter, Esc, L (bloqueio), F1 (sistema).
- PIN: números, Backspace e Enter.
- Music Studio: Z/S/X/D/C/V/G/B/H/N/J/M para notas; setas para canal/passo; Enter alterna passo; Espaço play/stop; +/- BPM; R alterna timbre.
- WebRadio: setas selecionam; Enter reproduz/para; F favorito.
- Wi-Fi: Enter reconecta; Espaço liga/desliga.
- Configurações: setas e teclas +/- conforme indicação na tela.
- Cronômetro: Enter inicia/pausa; R zera.
- Timer: setas ajustam; Enter inicia/pausa; Esc cancela.
- Snake: setas movem; R reinicia.

## Recursos da v2.5 Metro Edition Rev.11

A Rev.11 usa interface LVGL com estética Metro/Windows Phone e tiles:

- Launcher Metro e navegação por teclado.
- Calculadora com teclado visual e navegação direcional.
- Bloco de Notas, salvando notas em FFat (/notes.txt).
- WebRadio com lista de estações, estado da reprodução e ação de parar.
- Alarmes com quatro horários, edição de hora/minuto e alertas pelo MAX98357A.
- Configurações de brilho, volume, som e timeout.
- Tela de bloqueio com relógio/data sincronizados por NTP, PIN e papel de parede geométrico.
- Music Studio com canais, passos, BPM, piano/chiptune e reprodução.
- Timer e recursos de sistema herdados conforme o código desta revisão.

**Relógio/alarmes na Rev.11:** não há dependência de DS3231/RTClib no código dessa revisão; a referência de horário é NTP.

### Controles da Rev.11

- Launcher: setas selecionam; Enter abre.
- Calculadora: setas movem o foco; Enter seleciona; Esc retorna.
- Alarmes: setas selecionam; Enter ativa/desativa; direita edita; esquerda/direita escolhem hora/minuto; cima/baixo ajustam; Enter confirma. Durante o toque, Enter/Espaço silencia.
- Configurações: cima/baixo selecionam; esquerda/direita ajustam; Enter/Espaço alternam opções.
- Notas: digitação pelo teclado USB; Enter salva; Backspace apaga.
- Music Studio: setas selecionam canal/passo; Enter alterna nota; Espaço play/stop; Z/S/X/D/C/V/G/B/H/N/J/M tocam notas; +/- BPM; R timbre.
- WebRadio: cima/baixo selecionam; Enter inicia; F favorito; Espaço para.

## Áudio

Music Studio, WebRadio, alarmes e timer compartilham um único motor de áudio e o MAX98357A. Apenas uma fonte toca por vez. Na Rev.11, alarmes e timer podem interromper a reprodução corrente para emitir o alerta. Streams dependem de URL acessível, codec compatível e conexão Wi-Fi.

## Armazenamento

- **NVS/Preferences:** configurações, credenciais/estado e dados pequenos persistentes conforme a versão.
- **FFat:** arquivos de áudio/notas e dados de aplicações conforme a revisão.
- A tabela de partições de cada versão faz parte do projeto. Não substitua o CSV por outro sem conferir os endereços e tamanhos.

## Compilação

### v2.0
A configuração está em `v2.0/platformio.ini` e `v2.0/partitions.csv`. A documentação dessa revisão indica Arduino-ESP32 4.0.0, EspUsbHost 2.11.1 e PSRAM OPI. **Não é uma versão pronta para gravação:** precisa de build real e validação de display, GPIOs, USB, RTC, Wi-Fi, OTA, PIN e áudio.

### v2.5 Rev.11
Consulte `v2.5-Rev11/platformio.ini`, `partitions.csv`, `include/lv_conf.h` e `MANUS_BUILD_INSTRUCTIONS.md`. O projeto usa LVGL 8.3.11 conforme a configuração da revisão. Preserve as opções de PSRAM/flash e a tabela de partições fornecida.

## Segurança e uso responsável

- Troque a senha padrão do AP antes de usar fora de uma rede de testes. Na v2.0, a senha inicial documentada é `12345678`.
- Não exponha painel web/OTA a redes públicas sem revisar autenticação e segurança.
- Confira tensão, pinagem e alimentação antes de conectar módulos.
- Use alto-falante e amplificador dentro dos limites elétricos e auditivos seguros.
- Não grave versões PRE-ALPHA ou não validadas em hardware de uso diário.

## Estrutura

```
.
├── README.md
├── legacy-v1.5/             # projeto antigo, histórico e não compilável
├── v2.0/                    # ESP32-S3 + ST7735, PRE-ALPHA
│   ├── src/
│   ├── platformio.ini
│   ├── partitions.csv
│   └── REVISAO_TECNICA.md
└── v2.5-Rev11/              # Metro Edition Rev.11
    ├── src/
    ├── include/
    ├── docs/
    ├── platformio.ini
    └── BUILD_VALIDATION.md
```

## Histórico e créditos

Autor: **tutui425**. O repositório mantém o histórico da versão Pocket ESP32 Tool v1.5 e documenta a evolução para ESP32Pocket v2.x. Consulte os avisos de cada versão antes de compilar ou instalar.
