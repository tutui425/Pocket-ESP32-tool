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
for app in pocketlauncher pocketcalculator pocketconverter; do
  compgen -G "$OVERLAY/$app/*.cpp" >/dev/null || { echo "Fonte ausente para $app" >&2; exit 1; }
  grep -Fq "namespace $app { extern const AppManifest manifest; }" "$REGISTRY" && { echo "$app já registrado; integração abortada." >&2; exit 1; }
  grep -Fq "addAppManifest(app::$app::manifest);" "$REGISTRY" && { echo "$app já registrado; integração abortada." >&2; exit 1; }
done
mkdir -p "$APP_DIR/pocketlauncher" "$APP_DIR/pocketcalculator" "$APP_DIR/pocketconverter"
install -m 0644 "$OVERLAY/pocketlauncher/PocketLauncher.cpp" "$APP_DIR/pocketlauncher/"
install -m 0644 "$OVERLAY/pocketcalculator/PocketCalculator.cpp" "$APP_DIR/pocketcalculator/"
install -m 0644 "$OVERLAY/pocketconverter/PocketConverter.cpp" "$APP_DIR/pocketconverter/"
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
    namespace pocketconverter { extern const AppManifest manifest; }'''
regs = reg + '''
    addAppManifest(app::pocketlauncher::manifest);
    addAppManifest(app::pocketcalculator::manifest);
    addAppManifest(app::pocketconverter::manifest);'''
s = s.replace(decl, decls, 1)
s = s.replace(reg, regs, 1)
p.write_text(s)
PY
echo "Pocket Edition apps 0.7.0 integrados: Launcher, Calculadora e Conversor. Perfil e drivers da placa não foram alterados."
echo "Compile e teste no hardware antes de selecionar o launcher no boot."
