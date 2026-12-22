#!/usr/bin/env bash
set -euo pipefail
TARGET="${1:-}"
ROOT="$(cd "$(dirname "$0")" && pwd)"
BOARD="$TARGET/Devices/guition-jc3248w535c"
if [[ -z "$TARGET" || ! -f "$BOARD/Source/Configuration.cpp" ]]; then
  echo "Uso: $0 /caminho/para/Tactility-0.7.0" >&2
  exit 2
fi

python3 - "$TARGET" "$ROOT" <<'PY'
from pathlib import Path
import sys

target = Path(sys.argv[1]).resolve()
root = Path(sys.argv[2]).resolve()
board = target / "Devices/guition-jc3248w535c"
config = board / "Source/Configuration.cpp"
cmake = board / "CMakeLists.txt"
boot = target / "Tactility/Source/app/boot/Boot.cpp"
power_h = root / "Devices/guition-jc3248w535c/Source/devices/Power.h"
power_cpp = root / "Devices/guition-jc3248w535c/Source/devices/Power.cpp"
power_button_h = root / "Devices/guition-jc3248w535c/Source/devices/PowerButton.h"
power_button_cpp = root / "Devices/guition-jc3248w535c/Source/devices/PowerButton.cpp"

for path in (config, cmake, boot, power_h, power_cpp, power_button_h, power_button_cpp):
    if not path.is_file():
        raise SystemExit(f"Arquivo obrigatório ausente: {path}")

config_text = config.read_text()
cmake_text = cmake.read_text()
boot_text = boot.read_text()

old_include = '#include "devices/Display.h"'
new_include = old_include + '\n#include "devices/Power.h"\n#include "devices/PowerButton.h"'
old_device = '        createDisplay(),'
new_device = old_device + '\n        createPower(),'
if old_include in config_text and old_device in config_text:
    config_text = config_text.replace(old_include, new_include, 1).replace(old_device, new_device, 1)
elif '#include "devices/Power.h"' in config_text and 'createPower()' in config_text:
    pass
else:
    raise SystemExit("Âncora de Configuration.cpp inesperada; nenhum arquivo alterado.")

old_cmake = '    REQUIRES Tactility EspLcdCompat esp_lcd_axs15231b PwmBacklight driver vfs fatfs\n)'
new_cmake = '    REQUIRES Tactility EspLcdCompat esp_lcd_axs15231b PwmBacklight driver vfs fatfs\n    PRIV_REQUIRES esp_adc EstimatedPower\n)'
if old_cmake in cmake_text:
    cmake_text = cmake_text.replace(old_cmake, new_cmake, 1)
elif 'PRIV_REQUIRES esp_adc EstimatedPower' not in cmake_text:
    raise SystemExit("Âncora CMake da Guition inesperada; nenhum arquivo alterado.")

old_boot = '''        if (!settings::loadBootSettings(boot_properties)) {
            return CONFIG_TT_LAUNCHER_APP_ID;
        }

        // When boot properties didn't specify an override, return default
        if (boot_properties.launcherAppId.empty()) {
            LOGGER.error("Failed to load launcher configuration, or launcher not configured");
            return CONFIG_TT_LAUNCHER_APP_ID;
        }'''
new_boot = '''        if (!settings::loadBootSettings(boot_properties) || boot_properties.launcherAppId.empty()) {
            // Keep stock launcher for first-run setup; use Pocket home afterwards.
            if (setup::isCompleted() && findAppManifestById("PocketLauncher") != nullptr) {
                return "PocketLauncher";
            }
            return CONFIG_TT_LAUNCHER_APP_ID;
        }'''
if old_boot in boot_text:
    boot_text = boot_text.replace(old_boot, new_boot, 1)
elif 'setup::isCompleted() && findAppManifestById("PocketLauncher")' not in boot_text:
    raise SystemExit("Âncora de Boot.cpp inesperada; nenhum arquivo alterado.")

include_anchor = '#include <Tactility/app/AppPaths.h>'
include_new = include_anchor + '\n#include <Tactility/app/setup/Setup.h>'
if include_anchor in boot_text and '#include <Tactility/app/setup/Setup.h>' not in boot_text:
    boot_text = boot_text.replace(include_anchor, include_new, 1)

# Write only after every anchor has been validated.
old_init = 'static bool initBoot() {\n    return driver::pwmbacklight::init(GPIO_NUM_1);\n}'
new_init = '''static bool initBoot() {
    if (!driver::pwmbacklight::init(GPIO_NUM_1)) return false;
    return initPocketPowerButton();
}'''
if old_init in config_text:
    config_text = config_text.replace(old_init, new_init, 1)
elif 'return initPocketPowerButton();' not in config_text:
    raise SystemExit("Âncora initBoot inesperada; nenhum arquivo alterado.")

(config).write_text(config_text)
(cmake).write_text(cmake_text)
(boot).write_text(boot_text)
dest = board / "Source/devices"
dest.mkdir(parents=True, exist_ok=True)
(dest / "Power.h").write_text(power_h.read_text())
(dest / "Power.cpp").write_text(power_cpp.read_text())
(dest / "PowerButton.h").write_text(power_button_h.read_text())
(dest / "PowerButton.cpp").write_text(power_button_cpp.read_text())
print("Guition PowerDevice registrado em GPIO5/ADC1_CH4.")
print("Pocket Launcher selecionado como home após a configuração inicial.")
print("Statusbar e app Power nativos passam a receber métricas de bateria.")
print("Nenhum driver de display, touch, QSPI, DTS ou pinagem foi alterado.")
PY
