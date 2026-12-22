# Gravação — Guition JC3248W535C

Build Tactility 0.7.0 para ESP32-S3, flash 16 MB, PSRAM OPI 8 MB. O teste físico não foi realizado neste ambiente. Preserve o firmware original antes de gravar.

Para o arquivo único `Merged.bin`, grave no offset `0x0`:

```bash
python -m esptool --chip esp32s3 -b 460800 \\
  --before default_reset --after hard_reset write_flash \\
  --flash_mode dio --flash_size 16MB --flash_freq 80m \\
  0x0 Merged.bin
```

Alternativamente, use os arquivos separados:

```text
0x000000 bootloader.bin
0x008000 partition-table.bin
0x010000 firmware.bin
0x410000 system.bin
0x45b000 data.bin
```

Confira `SHA256SUMS` antes da gravação. Mantenha o launcher stock como recuperação até validar hardware, bateria, SD, touch, NTP e estabilidade.
