# Hardware e pinagem — ESP32Pocket v2.x

Este documento consolida os componentes e a pinagem descritos nas fontes v2.0 e v2.5 Metro Rev.11. Onde há diferença entre revisões, ela está explicitada.

## Plataforma comum

- ESP32-S3 N16R8 (flash 16 MB, PSRAM OPI 8 MB).
- Display ST7735 SPI 128×160, 1,8".
- MAX98357A (amplificador I2S).
- Teclado USB HID Host.
- LED RGB WS2812 integrado, GPIO48.

## Pinagem confirmada na documentação da v2.0

| Sinal | GPIO | Interface |
|---|---:|---|
| TFT SCK | 12 | SPI |
| TFT MOSI/SDA | 11 | SPI |
| TFT CS | 10 | SPI |
| TFT DC/A0 | 7 | Controle |
| TFT RESET | 6 | Controle |
| TFT BL/LED | 5 | PWM/backlight |
| RTC SDA | 8 | I2C |
| RTC SCL | 9 | I2C |
| MAX98357A BCLK | 16 | I2S |
| MAX98357A WS/LRC | 17 | I2S |
| MAX98357A DIN | 18 | I2S |
| USB D− | 19 | USB HID Host |
| USB D+ | 20 | USB HID Host |
| WS2812 onboard | 48 | RGB |

**Atenção:** os pinos do ST7735 além de VCC e do backlight permanecem sujeitos à confirmação na revisão exata da placa. O usuário confirmou VCC do módulo em 3,3 V e relatou teste do backlight por GPIO. Não confundir MOSI/SDA do TFT com SDA do barramento I2C.

## Diferenças entre versões

### v2.0
- RTC DS3231: SDA GPIO8, SCL GPIO9.
- Teclado USB: D− GPIO19, D+ GPIO20; EspUsbHost 2.11.1, layout PT-BR.
- ST7735: pinagem acima, com validação pendente.
- Áudio I2S MAX98357A: GPIO16/17/18.

### v2.5 Metro Rev.11
- Usa ST7735 e LVGL 8.3.11 conforme os arquivos de configuração.
- A documentação da Rev.11 declara que não há dependência DS3231/RTClib; hora e alarmes usam NTP.
- MAX98357A I2S e USB HID são mantidos pela base do projeto; conferir a definição exata no fonte desta revisão antes de qualquer alteração elétrica.

## Alimentação e segurança

- Alimente o módulo ST7735 em 3,3 V conforme a identificação do módulo documentado.
- Todos os módulos devem compartilhar GND.
- Não conecte sinais de 5 V diretamente a GPIOs do ESP32-S3.
- Verifique consumo do display, backlight e amplificador; não alimente o alto-falante diretamente por GPIO.
- Faça alterações de ligação com o dispositivo desligado.
