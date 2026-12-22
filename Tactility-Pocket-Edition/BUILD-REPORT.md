# Relatório de build — Pocket Edition 0.7.0

Data da auditoria: 22/12/2026. Branch autorizada: `tactility-pocket-edition`.

## Resultado

Build limpo aprovado na árvore `/tmp/Tactility-Pocket-Verify-0.7.0`, depois de selecionar `guition-jc3248w535c` com `python device.py guition-jc3248w535c`:

```text
ESP-IDF: 5.5.2
Tactility: v0.7.0
Target: esp32s3
Flash: 16 MB
PSRAM: OPI 8 MB
BUILD_EXIT=0
```

A compilação percorreu 1960 etapas, compilou os quatro aplicativos nativos, fez o link de `Tactility.elf` e gerou `firmware.bin`. A partição de aplicação ficou com 33% livres.

## Correções aplicadas

- `PocketLauncher.cpp`: includes públicos da versão 0.7.0 para `lvgl_module.h` e `lvgl_fonts.h`.
- `PocketCalculator.cpp`: include público da versão 0.7.0 para `lvgl_module.h`.
- Registro nativo dos quatro manifests via `getAppManifests()`/`start()` conforme as APIs disponíveis.
- NTP nativo em `pool.ntp.br` e timezone padrão `America/Sao_Paulo` com offset fixo `"<-03>3"`.
- Dependência EPDiy: URL oficial `https://github.com/vroland/epdiy.git`, referência `2.1.0`, commit `3e678e90fb2312b26d3760022af1643c58f750e1`.
- Remoção da regra CMake `AlwaysRun`, que apagava `devicetree.c` enquanto o Ninja ainda o compilava em paralelo.

## Testes

- Aplicação do overlay em cópia limpa: passou.
- Rollback com âncora duplicada: passou; hash do arquivo permaneceu inalterado.
- Build da árvore aplicada pelo overlay: passou.
- Verificação do ZIP: passou com `unzip -t`.
- Arquivos protegidos de driver, DTS, pinagem, painel, touch, QSPI, reset/IRQ e buffers: não alterados pelo overlay.
- Teste físico na placa Guition: **não realizado**. Não há declaração de funcionamento de tela, touch, SD, NTP, estabilidade ou ausência de crash em hardware.

## Artefatos

Os arquivos estão no diretório `release/`. Os SHA256 completos estão em `release/SHA256SUMS`.

| Arquivo | SHA256 |
|---|---|
| `firmware.bin` | `b49300c0dd49b02810b1b88c15643bcdc4af968671e768ec7395e1517c85b192` |
| `bootloader.bin` | `3889ba6e1b742c43c3803855858e7f4f9f4112a2ddd15e9fe2e4b7e57818e4a6` |
| `partition-table.bin` | `1ba55b771354608526f866952ad9dbc2e17e5dc31014490667a96c4b0faeb70f` |
| `system.bin` | `ac14ffa9c3c9fcfed6dd808d268e695332f108ed2688c85f34f63c2fecb9356d` |
| `data.bin` | `a89484c1d2310d7f3de062315c9bb3961b11b2191f9257c9f441b3d775444081` |
| `Tactility.elf` | `b55f00b4953455fa67db20f81c683b520f38c02af6d9cc0ffe3e1bbf5b39e1e0` |
| `flash_args` | `8c12ba767b842b4273fc1692171e33642b7720a49c46866daea8859902054084` |

Logs locais preservados durante a auditoria: `/tmp/pocket-build-overlay-verify2.log`, `/tmp/pocket-reconfigure-verify2.log`, `/tmp/pocket-overlay-verify.log` e `/tmp/pocket-overlay-rollback.log`.

## Pendências

A gravação deve ser feita somente após preservar o firmware original. Na primeira inicialização, manter o launcher stock como recuperação e validar manualmente display, toque, montagem do `/sdcard`, abertura da Galeria/Image Viewer, calculadora, conversor, sincronização NTP e estabilidade. A bateria em GPIO5 permanece uma integração futura e não foi introduzida nos drivers protegidos.
