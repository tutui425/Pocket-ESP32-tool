# ESP32Pocket v2.5 Metro Edition Rev.11

<badge> não </badge>

Versão para ESP32-S3 N16R8 com interface LVGL no estilo Metro/Windows Phone. **Rev.11 compilada com sucesso, testada fisicamente e confirmada funcional pelo autor.**

## Downloads

- [Pacote-fonte completo (ZIP)](ESP32Pocket_v2_5_Metro_Rev11.zip)
- [Firmware compilado para ESP32-S3 N16R8 (BIN)](ESP32Pocket_v2_5_Metro_Rev11_N16R8_merged.bin)

## Estrutura do pacote-fonte

- `src/ESP32Pocket_v2_5_Metro.ino` — sketch principal.
- `src/metro_ui.cpp` e `src/metro_ui.h` — interface Metro/LVGL.
- `include/lv_conf.h` — configuração do LVGL.
- `platformio.ini`, `partitions.csv` e `build_opt.h` — configuração do projeto.
- `MANUS_BUILD_INSTRUCTIONS.md` — instruções de compilação.
- `docs/` — integração LVGL, auditorias e histórico de revisão.
- `archive/` — código-base da v2.0 preservado como referência.

O ZIP inclui uma cópia aninhada dos arquivos do projeto; ela é redundante. Use a estrutura externa como referência principal.

## Recursos

- Launcher Metro e navegação por teclado.
- Calculadora e Bloco de Notas com armazenamento FFat.
- WebRadio.
- Alarmes com quatro horários.
- Tela de bloqueio com relógio e data via NTP.
- Music Studio com piano/chiptune, canais, sequenciador e BPM.
- Configurações de brilho, volume, som e timeout.
- Áudio compartilhado pelo MAX98357A.

## Estado

A Rev.11 foi compilada pelo Manus e testada fisicamente pelo autor na ESP32-S3 N16R8. O funcionamento foi confirmado pelo autor. Os arquivos de documentação de build/auditoria que mencionam validação pendente estão desatualizados em relação a esse teste confirmado.
