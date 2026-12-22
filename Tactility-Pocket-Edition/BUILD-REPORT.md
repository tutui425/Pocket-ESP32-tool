# Relatório de build — Pocket Edition 0.7.0

Data da execução: 22/12/2026. Branch: `tactility-pocket-edition`.

## Resultado observado

Build realizado em uma cópia limpa da fonte Tactility 0.7.0:

```text
Perfil: guition-jc3248w535c
ESP-IDF: 5.5.2
Target: esp32s3
Flash: 16 MB
PSRAM: OPI 8 MB
Apps próprios: Pocket Launcher, Pocket Converter e Pocket Gallery
Pocket Calculator: não registrado; removido intencionalmente
BUILD_EXIT=0
```

Comandos executados:

```bash
python device.py guition-jc3248w535c
rm -rf build
idf.py reconfigure
idf.py build
```

O build limpo chegou ao link de `Tactility.elf` e gerou `Tactility.bin`. O tamanho do firmware foi `0x2b11d0` bytes; a partição de aplicação manteve 33% livres.

## Correção encontrada durante esta execução

A primeira compilação parou em `Devices/guition-jc3248w535c/Source/devices/Power.cpp` porque `tt::Logger` não é tipo literal na Tactility 0.7.0 e havia sido declarado como `constexpr`. A correção efetivamente compilada foi:

```cpp
static const auto LOGGER = tt::Logger("GuitionPower");
```

Após essa correção, o build incremental terminou com `BUILD_EXIT=0`.

## Integrações verificadas

- Pocket Launcher, Pocket Converter e Pocket Gallery registrados no `Tactility.cpp`.
- Não há namespace nem registro `pocketcalculator` no overlay 0.7.0.
- Galeria inicia em `/sdcard/pic`, navega subpastas e usa o Image Viewer nativo.
- `PowerDevice` no perfil Guition usando GPIO5 / ADC1_CH4.
- Divisor nominal 1,33.
- Calibração ADC do ESP-IDF quando disponível.
- Métricas fornecidas: `BatteryVoltage` e `ChargeLevel`.
- Dependências do perfil: `esp_adc` e `EstimatedPower`.
- Launcher stock preservado como fallback; após `setup::isCompleted()`, o Pocket Launcher é selecionado quando não há override explícito.
- Tela visual de bloqueio permanece sem autenticação por PIN; não é um bloqueio seguro.
- NTP nativo: `pool.ntp.br`.
- Timezone padrão: `America/Sao_Paulo`, offset fixo `"<-03>3"`.
- EPDiy: repositório oficial `https://github.com/vroland/epdiy.git`, referência 2.1.0, commit `3e678e90fb2312b26d3760022af1643c58f750e1`.
- Regra CMake `AlwaysRun` removida para evitar corrida que apagava `devicetree.c` durante builds paralelos.

## Proteções de hardware

A comparação com a fonte limpa confirmou que o overlay não altera o driver AXS15231B, touchscreen, transporte QSPI, inicialização de display/painel, DTS, pinagem, reset/IRQ, buffers ou partial updates. As únicas alterações de perfil são a inclusão do `PowerDevice`, suas dependências e a lógica de seleção do launcher após o setup.

## Artefatos e logs

Os artefatos finais estão em `release/`, com hashes em `release/SHA256SUMS`, pacote ZIP e `Merged.bin`.

Logs desta execução:

- `/tmp/pocket-final-overlay.log`
- `/tmp/pocket-final-device.log`
- `/tmp/pocket-final-reconfigure.log`
- `/tmp/pocket-final-build.log` — primeira tentativa, falhou pela declaração `constexpr` do Logger.
- `/tmp/pocket-final-build-retry.log` — build após a correção, `BUILD_EXIT=0`.

## Limitações

O teste físico na placa não foi realizado. Não há declaração de funcionamento físico, precisão da bateria, comportamento do touch, SD, NTP, ausência de crash ou segurança da tela de bloqueio. Preserve o firmware original antes de gravar e mantenha o launcher stock como recuperação.
