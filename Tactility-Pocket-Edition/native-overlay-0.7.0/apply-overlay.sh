#!/usr/bin/env bash
set -euo pipefail
TARGET="${1:-}"
if [[ -z "$TARGET" || ! -f "$TARGET/Tactility/Source/Tactility.cpp" ]]; then
  echo "Uso: $0 /caminho/para/Tactility-0.7.0" >&2; exit 2
fi
REGISTRY="$TARGET/Tactility/Source/Tactility.cpp"
OVERLAY="$(cd "$(dirname "$0")" && pwd)/Tactility/Source/app"
APP_DIR="$TARGET/Tactility/Source/app"
grep -Fq 'namespace notes { extern const AppManifest manifest; }' "$REGISTRY" || { echo "Fonte incompatível: declaração Notes não encontrada." >&2; exit 1; }
grep -Fq 'addAppManifest(app::notes::manifest);' "$REGISTRY" || { echo "Fonte incompatível: registro Notes não encontrado." >&2; exit 1; }
for app in pocketlauncher pocketcalculator pocketconverter pocketgallery; do
  compgen -G "$OVERLAY/$app/*.cpp" >/dev/null || { echo "Fonte ausente para $app" >&2; exit 1; }
  grep -Fq "namespace $app { extern const AppManifest manifest; }" "$REGISTRY" && { echo "$app já registrado; integração abortada." >&2; exit 1; }
  grep -Fq "addAppManifest(app::$app::manifest);" "$REGISTRY" && { echo "$app já registrado; integração abortada." >&2; exit 1; }
done
mkdir -p "$APP_DIR/pocketlauncher" "$APP_DIR/pocketcalculator" "$APP_DIR/pocketconverter" "$APP_DIR/pocketgallery"
install -m 0644 "$OVERLAY/pocketlauncher/PocketLauncher.cpp" "$APP_DIR/pocketlauncher/"
install -m 0644 "$OVERLAY/pocketcalculator/PocketCalculator.cpp" "$APP_DIR/pocketcalculator/"
install -m 0644 "$OVERLAY/pocketconverter/PocketConverter.cpp" "$APP_DIR/pocketconverter/"
install -m 0644 "$OVERLAY/pocketgallery/PocketGallery.cpp" "$APP_DIR/pocketgallery/"

# Reuse Tactility's existing SNTP service and timezone preferences.
python3 - "$TARGET/Tactility/Source/network/Ntp.cpp" "$TARGET/Tactility/Source/settings/time.cpp" <<'PY'
from pathlib import Path
import sys
ntp = Path(sys.argv[1]); time = Path(sys.argv[2])
n = ntp.read_text()
old_ntp = 'esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG("time.cloudflare.com");'
new_ntp = 'esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.br");'
if old_ntp in n:
    n = n.replace(old_ntp, new_ntp, 1)
elif new_ntp not in n:
    raise SystemExit("NTP anchor not found; refusing to patch an unknown source revision.")
ntp.write_text(n)
t = time.read_text()
old_name = 'return "Europe/Amsterdam";'
new_name = 'return "America/Sao_Paulo";'
old_code = 'return "CET-1CEST,M3.5.0,M10.5.0/3";  // Default: Europe/Amsterdam'
new_code = 'return "<-03>3";  // Default: America/Sao_Paulo'
if old_name in t and old_code in t:
    t = t.replace(old_name, new_name, 1).replace(old_code, new_code, 1)
elif new_name not in t or new_code not in t:
    raise SystemExit("Timezone defaults not found; refusing to patch an unknown source revision.")
time.write_text(t)
PY

python3 - "$REGISTRY" <<'PY'
from pathlib import Path
import sys
p = Path(sys.argv[1]); s = p.read_text()
decl = '    namespace notes { extern const AppManifest manifest; }'
reg = '    addAppManifest(app::notes::manifest);'
if s.count(decl) != 1 or s.count(reg) != 1:
    raise SystemExit('Registro ambíguo; integração abortada.')
decls = decl + '''
    namespace pocketlauncher { extern const AppManifest manifest; }
    namespace pocketcalculator { extern const AppManifest manifest; }
    namespace pocketconverter { extern const AppManifest manifest; }
    namespace pocketgallery { extern const AppManifest manifest; }'''
regs = reg + '''
    addAppManifest(app::pocketlauncher::manifest);
    addAppManifest(app::pocketcalculator::manifest);
    addAppManifest(app::pocketconverter::manifest);
    addAppManifest(app::pocketgallery::manifest);'''
s = s.replace(decl, decls, 1)
s = s.replace(reg, regs, 1)
p.write_text(s)
PY
echo "Pocket Edition apps 0.7.0 integrados: Launcher, Calculadora, Conversor e Galeria. Perfil e drivers da placa não foram alterados."
echo "Compile e teste no hardware antes de selecionar o launcher no boot."
