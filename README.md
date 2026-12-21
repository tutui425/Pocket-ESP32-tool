# Pocket ESP32 Tool / ESP32Pocket

Repositório do projeto portátil ESP32, preservando o histórico do Pocket ESP32 Tool v1.5 e reunindo as gerações ESP32Pocket v1.6, v2.0 e v2.5 Metro Edition Rev.11.

## Estado das versões

| Versão | Hardware/plataforma | Estado |
|---|---|---|
| Pocket ESP32 Tool v1.5 | ESP32 clássico, OLED SSD1306 | Legado histórico; README antigo informa que não compila |
| ESP32Pocket v1.6 | ESP32-S3 N16R8, OLED SSD1306 | **Testada fisicamente e funcional** |
| ESP32Pocket v2.0 | ESP32-S3 N16R8, ST7735 128×160 | **Testada fisicamente e funcional** |
| ESP32Pocket v2.5 Metro Edition Rev.11 | ESP32-S3 N16R8, ST7735/LVGL | **Compilada, testada fisicamente e funcional** |

As versões v1.6, v2.0 e v2.5 Rev.11 foram confirmadas pelo autor como funcionais em hardware. Cada versão deve ser tratada como uma base independente; não misture arquivos de revisões diferentes.

## Código-fonte publicado

Os sketches principais das versões v1.6 e v2.0 estão organizados por versão. O pacote completo da Rev.11 está disponível em ZIP:

- [ESP32Pocket v1.6 — sketch para ESP32-S3 N16R8](ESP32Pocket-v1.6/ESP32Pocket-v1.6-N16R8.ino)
- [ESP32Pocket v2.0 — sketch para ESP32-S3 N16R8](ESP32Pocket-v2.0/ESP32Pocket-v2.0-N16R8.ino)
- [ESP32Pocket v2.5 Metro Rev.11 — pacote-fonte ZIP](ESP32Pocket-v2.5/ESP32Pocket_v2_5_Metro_Rev11.zip)
- [ESP32Pocket v2.5 Metro Rev.11 — firmware BIN para ESP32-S3 N16R8](ESP32Pocket-v2.5/ESP32Pocket_v2_5_Metro_Rev11_N16R8_merged.bin)

Também há imagens BIN publicadas nas pastas v1.6 e v2.0. Os BINs são arquivos de firmware pronto; os fontes e configurações continuam sendo a referência para inspeção e recompilação.

## Hardware

### Base ESP32-S3 (v1.6 e v2.x)
- Placa ESP32-S3 N16R8: 16 MB flash e 8 MB PSRAM OPI.
- Display OLED SSD1306 I²C 128×64 na v1.6; TFT ST7735 SPI 128×160 nas v2.x.
- Amplificador I²S MAX98357A e alto-falante compatível.
- Teclado USB compatível com USB HID Host.
- LED RGB WS2812 integrado (GPIO48).
- RTC DS3231 usado na v1.6 e v2.0; a Rev.11 usa NTP e não depende de DS3231/RTClib.

### Pinagem principal documentada

| Função | GPIO | Versões/observação |
|---|---:|---|
| MAX98357A BCLK | 16 | I²S |
| MAX98357A WS/LRC | 17 | I²S |
| MAX98357A DIN | 18 | I²S |
| WS2812 onboard | 48 | RGB |
| USB HID D− | 19 | USB Host |
| USB HID D+ | 20 | USB Host |
| DS3231 SDA | 8 | I²C, v1.6/v2.0 |
| DS3231 SCL | 9 | I²C, v1.6/v2.0 |
| ST7735 SCK | 12 | SPI, v2.x; conferir módulo/placa |
| ST7735 MOSI/SDA | 11 | MOSI SPI, não SDA I²C |
| ST7735 CS | 10 | Conferir revisão da placa |
| ST7735 DC/A0 | 7 | Conferir revisão da placa |
| ST7735 RESET | 6 | Conferir revisão da placa |
| ST7735 BL/LED | 5 | Backlight conforme montagem |

O módulo ST7735 descrito usa VCC de 3,3 V. Não aplique 5 V ao VCC desse módulo. A pinagem do display e a variante de inicialização podem depender do módulo exato; confira a documentação e o código da versão antes de ligar.

## ESP32Pocket v1.6

Base funcional com OLED SSD1306 128×64, RTC DS3231, teclado USB HID Host, Wi-Fi e áudio I²S.

- Relógio, calendário, ajuste de data/hora, cronômetro e timer.
- Snake, configurações e informações do sistema.
- Wi-Fi em modo AP, painel web e atualização OTA.
- Mensagem enviada pelo painel web para o dispositivo.
- Áudio pelo MAX98357A.
- Teclado USB HID com layout PT-BR.

Pinagem v1.6: DS3231 SDA GPIO8/SCL GPIO9; MAX98357A BCLK GPIO16, WS GPIO17 e DIN GPIO18; USB HID D− GPIO19/D+ GPIO20; WS2812 GPIO48. A senha padrão documentada do AP é 12345678; altere-a antes de usar fora de uma rede de testes.

## ESP32Pocket v2.0

Evolução da v1.6 com display TFT ST7735 colorido e interface estilo celular.

- Launcher, relógio, calendário, ajuste de data/hora, cronômetro, timer, Snake e sistema.
- Wi-Fi AP+STA, painel web e OTA.
- Tela de bloqueio com PIN configurável e bloqueio automático/manual.
- Music Studio com piano pelo teclado, timbre chiptune, canais, sequenciador, BPM e padrões.
- WebRadio com estações de exemplo, URLs personalizadas e favoritos.
- Áudio compartilhado pelo MAX98357A; apenas uma fonte de áudio por vez.

## ESP32Pocket v2.5 Metro Edition Rev.11

Interface LVGL com estética Metro/Windows Phone e navegação por teclado.

- Launcher Metro e tiles.
- Calculadora e Bloco de Notas (FFat).
- WebRadio com lista de estações e controle de reprodução.
- Alarmes com quatro horários e alertas pelo MAX98357A.
- Configurações de brilho, volume, som e timeout.
- Tela de bloqueio com relógio/data sincronizados por NTP.
- Music Studio com canais, passos, BPM, piano/chiptune e reprodução.
- Áudio compartilhado entre música, rádio e alertas; alarmes/timer podem interromper a reprodução corrente.

A Rev.11 não depende de DS3231/RTClib para relógio e alarmes; usa NTP. O pacote-fonte ZIP contém o sketch principal, os módulos Metro/LVGL, configurações, tabela de partições, instruções e documentação de auditoria.

## Áudio e armazenamento

O MAX98357A é a saída de áudio compartilhada. Music Studio, WebRadio e alertas não devem tocar simultaneamente. NVS/Preferences guarda configurações e dados pequenos; FFat guarda arquivos conforme a implementação de cada versão. Preserve a tabela de partições correspondente a cada build.

## Compilação e instalação

Use os arquivos de configuração incluídos na pasta de cada versão (por exemplo, platformio.ini, partitions.csv, lv_conf.h e instruções específicas). Não copie configurações entre versões sem verificar compatibilidade. Mesmo com versões testadas, confira a pinagem da sua montagem e as dependências indicadas nos arquivos da revisão.

## Segurança

- Altere a senha padrão do ponto de acesso antes de usar fora de uma rede de testes.
- Não exponha painel web/OTA em redes públicas sem avaliar a segurança.
- Confira tensão, pinagem e alimentação antes de conectar módulos.
- Use amplificador e alto-falante dentro dos limites elétricos e auditivos seguros.

## Documentação

- docs/HARDWARE_E_PINAGEM.md — hardware e pinagem documentada.
- docs/STATUS_DAS_VERSOES.md — situação e histórico das versões.

## Autor

**tutui425**
