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
| Pocket Launcher 0.7.0 | Fonte C++ adicionada e registro integrado via script | Compilar, abrir no display e testar navegação/toque |
| Descoberta de apps | Enumera `getAppManifests()` a cada exibição; inclui apps externos registrados durante boot e reflete install/uninstall ao retornar do App Hub | Testar apps internos/externos e implementar atualização live após install/uninstall |
| Calculadora | Fonte inicial 0.7.0 adicionada e registrada pelo overlay; operações básicas +, −, ×, ÷, decimal e limpar | Revisar UX/estados, compilar e testar operações/teclado/toque |
| Conversor | Fonte inicial 0.7.0 adicionada e registrada; comprimento, massa e temperatura | Validar entrada/precisão, compilar e testar cada conversão |
| Notes / Files | Apps nativos presentes na fonte 0.7.0 | Confirmar no build Guition |
| Image Viewer | App nativo presente na fonte 0.7.0 | Confirmar argumentos de abertura e paths |
| System Info | App nativo presente na fonte 0.7.0 | Confirmar métricas no build Guition |
| App Hub | App nativo e registro de apps externos identificados | Testar instalação/remoção; atualmente descoberta pelo launcher ocorre no próximo start |
| Galeria dedicada | Navegador inicial 0.7.0 adicionado: lista pastas e JPG/JPEG/PNG/BMP no `/sdcard` e abre o Image Viewer nativo | Compilar, testar navegação/paths/formatos; depois acrescentar miniaturas, zoom e filtros |
| Player MP3/WAV | I2S TX existe na plataforma; fonte 0.7.0 não inclui pipeline MP3/codec confirmado para esta placa | Confirmar codec/amplificador, clocking, decoder e alocação DMA antes de implementar playback |
| WebRadio | Planejado, sem fonte 0.7.0 | Reutilizar pipeline de áudio, STA, URLs/favoritos e exclusividade de saída |
| Bateria/statusbar | Statusbar 0.7.0 usa `hal::power::PowerDevice`; fonte Guition não declara ADC/battery-sense para GPIO5 | Encontrar API ADC compatível e ownership do GPIO5; integrar HAL sem editar drivers protegidos e calibrar com multímetro |
| NTP Brasil | Script configura o serviço SNTP nativo para `pool.ntp.br`; timezone padrão do sistema alterado para `America/Sao_Paulo` usando as preferências nativas | Validar sincronização com Wi-Fi, reinicialização e regras de horário na placa |
| Tela de bloqueio/PIN | Planejada, sem fonte 0.7.0 | Definir lifecycle, persistência NVS e recuperação |
| Alarmes | Não implementados; perfil Guition não declara RTC externo | Identificar RTC real na revisão da placa ou implementar alarmes apenas enquanto o sistema estiver ligado, sem prometer wake-from-sleep |
| Personalização Metro | Planejada; launcher inicial ainda sem persistência de tiles | Implementar favoritos, ordem, tamanhos, cores e wallpaper |
| Firmware Guition | Não compilado | Build reproduzível com ESP-IDF e perfil exato |
| Teste físico | Não executado | Gravar e validar no JC3248W535C |

## Hardware conhecido

- Display 320×480 AXS15231B QSPI e touch capacitivo integrado.
- microSD via SPI3: CS GPIO10, MOSI GPIO11, MISO GPIO13, CLK GPIO12; mount path observado na fonte: `/sdcard`.
- I2S descrito no DTS: BCLK GPIO42, WS GPIO2, DATA GPIO41.
- Bateria: GPIO5 / ADC1_CH4; divisor resistivo documentado com fator aproximado 1,33, sujeito a calibração.
- Não reutilizar a pinagem ST7735 de outro projeto.

## Integração do launcher 0.7.0

O registro de apps internos fica em `Tactility/Source/Tactility.cpp`. Apps instalados são procurados em diretórios `/app` de filesystems montados durante o boot. O overlay 0.7.0 adiciona o Pocket Launcher nesse registro e usa `getAppManifests()` para construir a grade. Isso permite mostrar os apps que já foram registrados no momento em que o launcher inicia; não equivale a listener de instalação em tempo real.

O script `native-overlay-0.7.0/apply-overlay.sh` valida os pontos de inserção antes de alterar a fonte. Ele não altera arquivos do perfil Guition nem drivers.

## Sequência de integração

1. Validar o script em cópia limpa da fonte 0.7.0.
2. Compilar o perfil Guition e corrigir eventuais incompatibilidades somente na camada de apps.
3. Testar o Pocket Launcher e manter o launcher stock como recuperação.
4. Portar calculadora e conversor para a API 0.7.0.
5. Testar App Hub e implementar atualização da lista de apps após install/uninstall.
6. Integrar configuração NTP/timezone, bateria e PIN usando serviços/APIs existentes.
7. Implementar galeria e áudio após confirmar APIs de filesystem, codecs e I2S.
8. Adicionar personalização Metro persistente.
9. Fazer teste físico completo e publicar logs antes de marcar qualquer versão como estável.

## Critérios mínimos de release

- Build limpo e reproduzível para o perfil correto.
- Nenhuma alteração nos drivers protegidos.
- Apps próprios compilados dentro do firmware.
- Apps externos descobertos corretamente.
- SD, JPEG, áudio, Wi-Fi, bateria e relógio testados no hardware real.
- Launcher stock recuperável.
- Logs de build e teste publicados; somente então criar release.
