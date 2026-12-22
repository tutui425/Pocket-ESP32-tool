# Pocket Edition — integração completa e critérios de aceite

Este documento é a lista-mestra de integração. Código no repositório não significa incluído no firmware, e incluído no firmware não significa validado no hardware.

## Regras invioláveis

- Não editar drivers da Guition JC3248W535C: AXS15231B, QSPI, touch, reset/IRQ, inicialização do painel ou startup da placa.
- Não habilitar partial updates nem rotação por comandos de hardware.
- Não alterar pinagem, DTS ou perfil da placa usando dados de outra revisão.
- Todos os apps próprios devem ser registrados por AppManifest e compilados junto com Tactility; não distribuir APKs/pacotes externos.
- Apps instalados por App Hub/gerenciador Tactility devem ser descobertos pelo app manager, sem lista fixa.
- Reutilizar Files, Notes, Image Viewer, System Info, Time & Date, App Hub e serviços nativos.
- Manter o launcher original como recuperação até validação física.

## Estado verificável nesta branch

| Componente | Estado | O que falta para aceite |
|---|---|---|
| Pocket Launcher | Fonte C++ e registro preparados | Compilar na revisão Guition, validar LVGL, instalar/remover app via App Hub e verificar atualização automática |
| Descoberta de apps | Usa coleção nativa APPS_MODE e listener de pacotes | Testar eventos install/uninstall, ícones e apps sem UI |
| Calculadora | Fonte C++ e manifesto preparados | Compilar, validar teclado/foco e testar operações/erros |
| Conversor | Fonte C++ e manifesto preparados | Compilar e testar as quatro conversões |
| Notes / Files | Apps nativos reutilizados | Confirmar presença na revisão Guition |
| Image Viewer | App nativo reutilizável | Confirmar argumentos de abertura e paths |
| System Info | App nativo reutilizável | Confirmar métricas na revisão Guition |
| App Hub | Serviço/app nativo reutilizado | Testar instalação/remoção com launcher aberto |
| Galeria dedicada | Planejada, sem fonte | Confirmar ponto de montagem SD e API de abertura de imagem |
| Player MP3/WAV | Planejado, sem fonte | Confirmar módulo/codec, API de stream, formatos habilitados e áudio real |
| WebRadio | Planejado, sem fonte | Player de stream, rede STA, URLs/favoritos e exclusividade do áudio |
| Bateria/statusbar | Integração nativa pesquisada | Confirmar perfil Guition, ADC GPIO5, calibrar contra multímetro e testar carga/descarga |
| NTP Brasil | Serviço nativo identificado | Confirmar configuração na revisão-alvo, timezone America/Sao_Paulo e servidores brasileiros |
| Tela de bloqueio/PIN | Planejada, sem fonte | API de boot/UI, armazenamento seguro em NVS/Preferences e fluxo de recuperação |
| Alarmes | Planejados, sem fonte | Confirmar RTC presente; se não houver, implementar alarme por software sem alegar funcionamento desligado |
| Personalização Metro | Parcial/planejada | Persistir tiles, ordem, tamanhos, cores, papel de parede e restaurar defaults |
| Firmware Guition | Não compilado | Compilar a fonte exata e registrar logs/configuração |
| Teste físico | Não executado | Gravar em JC3248W535C e validar tela, toque, rede, SD, áudio, bateria e recuperação |

## Dependência bloqueadora: revisão exata do Tactility Guition

O BIN corrigido conhecido pelo usuário pode não corresponder ao ZIP de fontes. O overlay atual foi elaborado com APIs upstream observadas em outro commit. Antes de integrar componentes dependentes de hardware, obter a fonte correspondente ao BIN ou identificar com precisão a revisão usada pelo fabricante.

Não contornar essa dependência adivinhando nomes de APIs, mount points, codecs ou nós DTS. O script apply-overlay.sh deve parar quando o patch InitApps.cpp não corresponder.

## Sequência de integração

### Fase A — base nativa
1. Aplicar overlay em checkout limpo da revisão confirmada.
2. Compilar apps e firmware para o perfil Guition.
3. Corrigir incompatibilidades apenas na camada de apps/serviços.
4. Testar launcher, calculadora, conversor e recuperação para launcher stock.
5. Testar App Hub install/uninstall enquanto launcher está aberto.

### Fase B — integração de sistema
1. Reutilizar Files, Notes, Image Viewer, System Info, App Hub e Time & Date.
2. Configurar timezone America/Sao_Paulo e NTP brasileiro no serviço existente.
3. Integrar GPIO5 ao battery-sense genérico apenas após conferir o perfil e calibrar ADC.
4. Implementar PIN/tela de bloqueio com armazenamento NVS e recuperação documentada.
5. Implementar alarmes conforme RTC realmente presente; não presumir DS3231.

### Fase C — mídia
1. Confirmar SD mount path e APIs de diretório.
2. Implementar Galeria JPEG com miniaturas reduzidas, cache limitado e um bitmap grande por vez.
3. Confirmar codec/stream no perfil Guition.
4. Implementar player MP3/WAV com leitura em blocos e uma única tarefa dona do áudio.
5. Implementar WebRadio usando a mesma saída de áudio, sem playback concorrente.

### Fase D — acabamento Metro
1. Persistir tiles favoritos, ordem, tamanho e cor.
2. Adicionar papel de parede e temas com uso de memória limitado.
3. Adicionar indicadores de status usando a statusbar nativa.
4. Manter animações discretas e redesenho integral compatível com o controlador.
5. Criar procedimento de recuperação para o launcher stock.

## Critérios mínimos antes de chamar uma versão de estável

- Build limpo e reproduzível para a placa/perfil corretos.
- Nenhuma mudança nos drivers protegidos ou configuração física sem necessidade e autorização.
- Todos os apps próprios constam no firmware e não dependem de instalação externa.
- Apps de terceiros instalados/removidos aparecem/desaparecem sem reiniciar launcher.
- Teste de navegação/toque prolongado sem crash ou vazamento de memória evidente.
- Teste SD, JPEG, áudio, Wi-Fi, bateria e relógio no hardware real.
- Launcher stock continua recuperável.
- Publicar commit/tag e logs do build; só então marcar como release.

## Estado atual

A branch contém o overlay de três apps (launcher, calculadora e conversor), patch de registro e script de aplicação. Esses arquivos ainda não foram compilados contra a fonte Guition e não foram testados na placa. As demais funções estão descritas e pesquisadas, mas não devem ser anunciadas como implementadas.
