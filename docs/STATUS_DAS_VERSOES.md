# Estado das versões

## Pocket ESP32 Tool v1.5 (legado)
Projeto antigo para ESP32 clássico, OLED SSD1306 e DS3231. O README histórico informa explicitamente que a versão não compila. Mantida apenas como referência e histórico.

## ESP32Pocket v2.0
- Alvo: ESP32-S3 N16R8.
- Display: ST7735 128×160.
- Interface: launcher estilo celular.
- Apps: relógio, calendário, ajuste de data/hora, cronômetro, timer, Snake, sistema, Wi-Fi, Music Studio e WebRadio.
- Segurança: PIN local com hash SHA-256/salt e bloqueio.
- Conectividade: Wi-Fi AP+STA, painel web e OTA.
- Hardware extra: DS3231, MAX98357A, teclado USB HID e WS2812 onboard.
- Estado: revisão estática PRE-ALPHA; ainda requer build real e validação integral.

## ESP32Pocket v2.5 Metro Edition Rev.11
- Alvo: ESP32-S3 N16R8.
- Interface: LVGL, visual Metro/Windows Phone.
- Apps/recursos documentados: launcher, calculadora, bloco de notas, alarmes, configurações, Music Studio, WebRadio, tela de bloqueio com relógio/data NTP.
- Armazenamento: FFat para notas/arquivos conforme implementação.
- Áudio: MAX98357A, motor compartilhado entre música, rádio e alertas.
- Estado: usuário confirmou build bem-sucedido e teste físico satisfatório na placa.

## Critério de publicação
Não rotular uma versão como compilada ou testada sem evidência correspondente. Não usar BIN de uma revisão anterior como se fosse da Rev.11. A v2.0 deve permanecer marcada PRE-ALPHA até passar pelo build e pelos testes de hardware.
