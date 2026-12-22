# Pocket Edition — integração e critérios de aceite

Este documento distingue código publicado, integração na fonte, compilação e teste físico. Um arquivo no repositório não significa que esteja integrado ao firmware.

## Regras invioláveis

- Não editar drivers da Guition JC3248W535C: AXS15231B, QSPI, touch, reset/IRQ, inicialização do painel ou startup da placa.
- Não habilitar partial updates nem rotação por comandos de hardware.
- Não alterar pinagem, DTS ou perfil da placa usando dados de outra revisão.
- Todos os apps próprios devem ser registrados por AppManifest e compilados junto com Tactility; não distribuir APKs/pacotes externos.
- Apps de terceiros instalados por App Hub/gerenciador Tactility devem ser descobertos pelo app registry.
- Reutilizar Files, Notes, Image Viewer, System Info, Time & Date e App Hub nativos.
- Manter o launcher original como recuperação até validação física.

## Base de desenvolvimento

A fonte fornecida é Tactility 0.7.0 e possui perfil para Guition JC3248W535C. O BIN funcional é identificado como 0.7.0 para essa placa, mas ainda não foi provado que foi compilado exatamente do ZIP de fontes fornecido. O overlay antigo em `native-overlay/` usa APIs mais novas e não deve ser aplicado à fonte 0.7.0. O overlay compatível em desenvolvimento fica em `native-overlay-0.7.0/`.

## Estado verificável na branch

| Componente | Estado atual | Próximo critério de aceite |
|---|---|---|
| Pocket Launcher 0.7.0 | Fonte C++ adicionada; remove manifests nulos antes de ordenar; registra via overlay | Compilar, abrir no display e testar navegação/toque |
| Descoberta de apps | Enumera `getAppManifests()` em `onShow()`; apps externos registrados no boot aparecem e a lista atualiza ao retornar ao launcher após App Hub; sem listener live | Testar instalação/remoção e validar o ciclo de vida no hardware |
| Calculadora | Removida da Pocket Edition, conforme solicitado; a fonte Tactility 0.7.0 fornecida não contém um app Calculator registrado, então a calculadora disponível no dispositivo precisa ser confirmada no firmware final | Confirmar que a calculadora nativa aparece no launcher |
| Conversor | Fonte 0.7.0 revisada; valida entrada vazia/malformada e valores não finitos; comprimento, massa e temperatura; toolbar nativa com botão fechar adicionada | Recompilar e testar conversões, limites numéricos e retorno ao app anterior |
| Notes / Files | Apps nativos presentes na fonte 0.7.0 | Confirmar no build Guition |
| Image Viewer | App nativo presente na fonte 0.7.0 | Confirmar argumentos de abertura e paths |
| System Info | App nativo presente na fonte 0.7.0 | Confirmar métricas no build Guition |
| App Hub | App nativo e registro de apps externos identificados | Testar instalação/remoção; a lista é atualizada quando o launcher reaparece após o App Hub |
| Galeria dedicada | Navegador abre diretamente em `/sdcard/pic`; lista subpastas e JPG/JPEG/PNG/BMP, lista rolável, abre Image Viewer nativo e inclui toolbar de retorno | Recompilar e testar leitura real do cartão, paths/formatos e retorno da Galeria e do Image Viewer |
| Player MP3/WAV | I2S TX existe na plataforma; fonte 0.7.0 não inclui pipeline MP3/codec confirmado para esta placa | Confirmar codec/amplificador, clocking, decoder e alocação DMA antes de implementar playback |
| WebRadio | Planejado, sem fonte 0.7.0 | Reutilizar pipeline de áudio, STA, URLs/favoritos e exclusividade de saída |
| Bateria/statusbar | Overlay adiciona `PowerDevice` no perfil Guition via GPIO5/ADC1_CH4, divisor 1,33 e calibração ESP-IDF quando disponível; statusbar nativa exibe o nível e app nativo Power lê nível/tensão | Compilar, conferir ícone, comparar tensão com multímetro e calibrar; estado/corrente de carga não são medidos por este circuito ADC |
| NTP Brasil | Script configura o serviço SNTP nativo para `pool.ntp.br`; timezone padrão do sistema alterado para `America/Sao_Paulo` usando as preferências nativas | Validar sincronização com Wi-Fi, reinicialização e regras de horário na placa |
| Tela de bloqueio | Pocket Launcher passa a exibir tela de bloqueio visual com relógio/data e botão de desbloqueio; boot seleciona Pocket Launcher após setup inicial | Compilar e validar retorno do setup, bloqueio a cada reinicialização e fallback do launcher stock; PIN ainda não foi integrado |
| Alarmes | Não implementados; perfil Guition não declara RTC externo | Identificar RTC real na revisão da placa ou implementar alarmes apenas enquanto o sistema estiver ligado, sem prometer wake-from-sleep |
| Personalização Metro | Planejada; launcher inicial ainda sem persistência de tiles | Implementar favoritos, ordem, tamanhos, cores e wallpaper |
| Firmware Guition | Build aprovado: ESP-IDF 5.5.2, `esp32s3`, flash 16 MB, PSRAM OPI 8 MB; link concluído | Verificar gravação e comportamento no hardware |
| Teste físico | Não realizado neste ambiente | Gravar e validar no JC3248W535C; não declarar funcionamento físico |

## Hardware conhecido

- Display 320×480 AXS15231B QSPI e touch capacitivo integrado.
- microSD via SPI3: CS GPIO10, MOSI GPIO11, MISO GPIO13, CLK GPIO12; mount path observado na fonte: `/sdcard`.
- I2S descrito no DTS: BCLK GPIO42, WS GPIO2, DATA GPIO41.
- Bateria: GPIO5 / ADC1_CH4; divisor resistivo documentado com fator aproximado 1,33, sujeito a calibração.
- Não reutilizar a pinagem ST7735 de outro projeto.

## Integração do launcher 0.7.0

O registro de apps internos fica em `Tactility/Source/Tactility.cpp`. Apps instalados são procurados em diretórios `/app` de filesystems montados durante o boot. O overlay 0.7.0 adiciona o Pocket Launcher nesse registro e usa `getAppManifests()` para construir a grade. Isso permite mostrar os apps que já foram registrados no momento em que o launcher inicia; não equivale a listener de instalação em tempo real.

O script `native-overlay-0.7.0/apply-overlay.sh` valida todas as fontes e âncoras antes de escrever, prepara as alterações e tenta restaurar os arquivos originais em caso de falha durante a aplicação. Ele não altera arquivos do perfil Guition nem drivers. A revisão de código corrigiu o contexto de callbacks da Galeria, manteve a lista rolável, adicionou validação numérica ao Conversor e protegeu a ordenação do Launcher contra manifests nulos, isolou a propriedade dos manifests nos tiles e corrigiu o staging do script para evitar falhas de rename entre sistemas de arquivos. Essas correções foram compiladas com sucesso no perfil Guition. O teste físico ainda não foi realizado. O mesmo script também corrige a dependência EPDiy quebrada, usando `https://github.com/vroland/epdiy.git`, referência `2.1.0` e commit `3e678e90fb2312b26d3760022af1643c58f750e1`, e remove a corrida de build causada pela regra `AlwaysRun` do gerador de Device Tree.

## Sequência de integração

1. Aplicar o overlay em uma cópia limpa da fonte 0.7.0 e verificar rollback em caso de âncora inválida.
2. Compilar o perfil Guition com ESP-IDF 5.5.2; o build aprovado gera `Tactility.bin`, bootloader, tabela de partições e imagens `system.bin`/`data.bin`.
3. Testar Pocket Launcher, Conversor e Galeria; manter o launcher stock como recuperação.
4. Testar App Hub, install/uninstall e atualização da lista ao retornar ao launcher.
5. Integrar bateria e PIN usando APIs/serviços compatíveis, sem tocar nos drivers protegidos.
6. Implementar áudio após confirmar codecs, I2S e memória DMA disponíveis.
7. Adicionar personalização Metro persistente.
8. Fazer teste físico completo e publicar logs antes de marcar qualquer versão como estável.

## Critérios mínimos de release

- Build limpo e reproduzível para o perfil correto.
- Nenhuma alteração nos drivers protegidos.
- Apps próprios compilados dentro do firmware.
- Apps externos descobertos corretamente.
- SD, JPEG, áudio, Wi-Fi, bateria e relógio testados no hardware real.
- Launcher stock recuperável.
- Logs de build e teste publicados; somente então criar release.

## Build aprovado

- Árvore auditada: `/tmp/Tactility-Pocket-Audit-0.7.0`
- Comando: `idf.py reconfigure && idf.py build`
- Resultado: `BUILD_EXIT=0`; link de `Tactility.elf` e geração de `Tactility.bin` concluídos.
- EPDiy: `vroland/epdiy`, ref `2.1.0`, commit `3e678e90fb2312b26d3760022af1643c58f750e1`; a tag mantém `version: "2.0.0"` no manifesto interno, mas o lockfile registra a revisão correta.
- Correção de build: remoção de `AlwaysRun`, que apagava `build/esp-idf/Firmware/Generated/devicetree.c` em paralelo à compilação.
- Drivers protegidos, DTS, pinagem, painel, touch, QSPI, reset/IRQ e buffers não foram alterados pelo overlay.
- Teste físico: não realizado; não há declaração de funcionamento na placa.

Os hashes e instruções de gravação ficam em `release/SHA256SUMS` e `release/flash-instructions.md`.


## Correção pós-primeiro teste físico — navegação de saída

O primeiro teste na Guition revelou que Calculadora, Conversor e Galeria não apresentavam um controle para fechar o app. A API Tactility 0.7.0 já oferece o widget nativo `tt::lvgl::toolbar_create(parent, title)`, cujo botão de fechar chama `app::stop()` e retorna ao app anterior na pilha. Foi integrado esse toolbar nos três aplicativos. A Galeria mantém o caminho atual abaixo da barra; o botão de fechar fica sempre disponível, inclusive na raiz `/sdcard`. Esta correção foi publicada na branch, mas exige novo build e novo flash antes de validar no hardware. O Pocket Launcher é a tela inicial pretendida e, portanto, não recebe botão de fechar.


## Correções da revisão de dezembro — bateria, home, bloqueio e galeria

- Calculadora própria removida do overlay conforme solicitado. Observação: o ZIP de fonte Tactility 0.7.0 analisado não contém um app Calculator nativo registrado; validar a calculadora existente no firmware/dispositivo antes de considerar essa função coberta.
- Galeria inicia em `/sdcard/pic`; navegação de pastas permanece relativa a esse diretório.
- Novo overlay de hardware em `native-overlay-0.7.0/Devices/guition-jc3248w535c/` registra um `PowerDevice` que lê GPIO5 / ADC1_CH4, aplica o divisor aproximado 1,33 e usa calibração ADC do ESP-IDF quando disponível.
- O indicador de bateria da statusbar e o app nativo `Power` consomem o mesmo HAL. A placa não fornece, por esse circuito, corrente nem sinal de carregamento; esses campos permanecem indisponíveis em vez de inventados.
- `apply-overlay.sh` também executa `apply-hardware-overlay.sh`, que registra o HAL de bateria e seleciona Pocket Launcher como home padrão após a configuração inicial, preservando o launcher original como fallback.
- Pocket Launcher tem tela de bloqueio visual com relógio/data. **PIN não está implementado nesta revisão**; não tratar a tela como proteção de acesso.
- Alterações ainda precisam de build limpo e teste físico. Nenhum driver, DTS, pinagem, display, touch ou QSPI foi alterado.
