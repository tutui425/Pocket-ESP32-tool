# Gravação — Guition JC3248W535C

Artefatos gerados pelo build Tactility 0.7.0 para ESP32-S3, flash 16 MB. O teste físico não foi realizado neste ambiente; valide o cabo/porta e mantenha uma cópia do firmware original antes de gravar.

```bash
python -m esptool --chip esp32s3 -b 460800 \\
  --before default_reset --after hard_reset write_flash \\
  --flash_mode dio --flash_size 16MB --flash_freq 80m \\
  0x0 bootloader.bin \\
  0x8000 partition-table.bin \\
  0x10000 firmware.bin \\
  0x410000 system.bin \\
  0x45b000 data.bin
```

Confirme os SHA256 em `SHA256SUMS` antes da gravação. O launcher stock deve permanecer como recuperação até validar tela, touch, SD, NTP, apps e estabilidade.
