#!/usr/bin/env bash
set -euo pipefail
TARGET="${1:-}"
if [[ -z "$TARGET" || ! -f "$TARGET/Tactility/Source/Tactility.cpp" ]]; then
  echo "Uso: $0 /caminho/para/Tactility-0.7.0" >&2; exit 2
fi
REGISTRY="$TARGET/Tactility/Source/Tactility.cpp"
APP_SRC="$(cd "$(dirname "$0")" && pwd)/Tactility/Source/app/pocketlauncher/PocketLauncher.cpp"
APP_DIR="$TARGET/Tactility/Source/app/pocketlauncher"
grep -Fq 'namespace notes { extern const AppManifest manifest; }' "$REGISTRY" || { echo "Fonte incompatível: declaração Notes não encontrada." >&2; exit 1; }
grep -Fq 'addAppManifest(app::notes::manifest);' "$REGISTRY" || { echo "Fonte incompatível: registro Notes não encontrado." >&2; exit 1; }
if grep -Fq 'namespace pocketlauncher { extern const AppManifest manifest; }' "$REGISTRY" || grep -Fq 'addAppManifest(app::pocketlauncher::manifest);' "$REGISTRY"; then
  echo "PocketLauncher parece já registrado; nada foi alterado." >&2; exit 1
fi
[[ -f "$APP_SRC" ]] || { echo "Fonte PocketLauncher ausente: $APP_SRC" >&2; exit 1; }
mkdir -p "$APP_DIR"
install -m 0644 "$APP_SRC" "$APP_DIR/PocketLauncher.cpp"
python3 - "$REGISTRY" <<'PY'
from pathlib import Path
import sys
p = Path(sys.argv[1]); s = p.read_text()
decl = '    namespace notes { extern const AppManifest manifest; }'
reg = '    addAppManifest(app::notes::manifest);'
if s.count(decl) != 1 or s.count(reg) != 1:
    raise SystemExit('Registro ambíguo; integração abortada.')
s = s.replace(decl, decl + '\n    namespace pocketlauncher { extern const AppManifest manifest; }', 1)
s = s.replace(reg, reg + '\n    addAppManifest(app::pocketlauncher::manifest);', 1)
p.write_text(s)
PY
echo "PocketLauncher 0.7.0 integrado. Perfil e drivers da placa não foram alterados."
echo "Compile e teste no hardware antes de selecionar o launcher no boot."
