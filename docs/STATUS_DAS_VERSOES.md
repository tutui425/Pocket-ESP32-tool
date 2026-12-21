# Estado das versões

## Pocket ESP32 Tool v1.5 (legado)
Projeto antigo para ESP32 clássico, OLED SSD1306 e DS3231. O README histórico informa explicitamente que a versão não compila. Mantida apenas como referência e histórico.

## ESP32Pocket v1.6
- Alvo: ESP32-S3 N16R8.
- Display: OLED SSD1306 128×64.
- Hardware: DS3231, MAX98357A, teclado USB HID Host e WS2812.
- Recursos: relógio, calendário, ajuste de data/hora, cronômetro, timer, Snake, configurações, sistema, Wi-Fi AP, painel web e OTA.
- Estado: testada fisicamente pelo autor e confirmada funcional.

## ESP32Pocket v2.0
- Alvo: ESP32-S3 N16R8.
- Display: ST7735 128×160.
- Interface: launcher estilo celular.
- Recursos: relógio, calendário, ajuste de data/hora, cronômetro, timer, Snake, sistema, Wi-Fi AP+STA, painel web, OTA, PIN, Music Studio e WebRadio.
- Hardware: DS3231, MAX98357A, teclado USB HID e WS2812.
- Estado: testada fisicamente pelo autor e confirmada funcional.

## ESP32Pocket v2.5 Metro Edition Rev.11
- Alvo: ESP32-S3 N16R8.
- Interface: LVGL, visual Metro/Windows Phone.
- Recursos documentados: launcher, calculadora, bloco de notas, alarmes, configurações, Music Studio, WebRadio e tela de bloqueio com relógio/data NTP.
- Armazenamento: FFat para notas/arquivos conforme implementação.
- Áudio: MAX98357A, motor compartilhado entre música, rádio e alertas.
- Estado: compilada com sucesso, testada fisicamente pelo autor e confirmada funcional.

## Critério de publicação
As confirmações de teste acima foram fornecidas pelo autor. Cada versão deve manter seus próprios fontes, configurações e tabela de partições. Não misturar arquivos entre revisões.


## Arquivos publicados
- v1.6: sketch `.ino` e imagem `.bin` na pasta `ESP32Pocket-v1.6/`.
- v2.0: sketch `.ino` e imagem `.bin` na pasta `ESP32Pocket-v2.0/`.
- v2.5 Metro Rev.11: pacote-fonte ZIP e imagem `.bin` na pasta `ESP32Pocket-v2.5/`.

O ZIP da Rev.11 foi conferido com o arquivo enviado pelo autor: tamanho de 132.600 bytes e Git blob SHA `006f8241f01bda29c2b4c3b78f81c8646b84fd8b`. O pacote inclui o sketch principal, `metro_ui.cpp/.h`, `lv_conf.h`, `platformio.ini`, `partitions.csv`, instruções e documentos de auditoria. Há uma cópia interna duplicada da pasta do projeto dentro do ZIP; os arquivos correspondentes foram conferidos como idênticos.
