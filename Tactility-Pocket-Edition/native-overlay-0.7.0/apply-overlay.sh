#!/usr/bin/env bash
set -euo pipefail

TARGET="${1:-}"
if [[ -z "$TARGET" || ! -f "$TARGET/Tactility/Source/Tactility.cpp" ]]; then
  echo "Uso: $0 /caminho/para/Tactility-0.7.0" >&2
  exit 2
fi

OVERLAY="$(cd "$(dirname "$0")" && pwd)/Tactility/Source/app"
python3 - "$TARGET" "$OVERLAY" <<'PY'
from pathlib import Path
import os
import sys
import tempfile

target = Path(sys.argv[1]).resolve()
overlay = Path(sys.argv[2]).resolve()
registry = target / "Tactility/Source/Tactility.cpp"
ntp = target / "Tactility/Source/network/Ntp.cpp"
time_settings = target / "Tactility/Source/settings/time.cpp"
component_manifest = target / "Firmware/idf_component.yml"
firmware_cmake = target / "Firmware/CMakeLists.txt"

apps = {
    "pocketlauncher": "PocketLauncher.cpp",
    "pocketconverter": "PocketConverter.cpp",
    "pocketgallery": "PocketGallery.cpp",
}
destinations = {name: target / "Tactility/Source/app" / name / filename
                for name, filename in apps.items()}

# Validate every input and every patch point before touching the target tree.
for name, filename in apps.items():
    source = overlay / name / filename
    if not source.is_file():
        raise SystemExit(f"Fonte ausente: {source}")
    if destinations[name].exists():
        raise SystemExit(f"Destino já existe; nada foi alterado: {destinations[name]}")

for path in (registry, ntp, time_settings, component_manifest, firmware_cmake):
    if not path.is_file():
        raise SystemExit(f"Arquivo obrigatório ausente: {path}")

registry_text = registry.read_text()
ntp_text = ntp.read_text()
time_text = time_settings.read_text()
manifest_text = component_manifest.read_text()
cmake_text = firmware_cmake.read_text()

decl_anchor = "    namespace notes { extern const AppManifest manifest; }"
reg_anchor = "    addAppManifest(app::notes::manifest);"
if registry_text.count(decl_anchor) != 1 or registry_text.count(reg_anchor) != 1:
    raise SystemExit("Âncoras do registro 0.7.0 ausentes/ambíguas; nenhum arquivo foi alterado.")

for name in apps:
    if f"namespace {name} {{ extern const AppManifest manifest; }}" in registry_text:
        raise SystemExit(f"{name} já declarado; nenhum arquivo foi alterado.")
    if f"addAppManifest(app::{name}::manifest);" in registry_text:
        raise SystemExit(f"{name} já registrado; nenhum arquivo foi alterado.")

old_ntp = 'esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG("time.cloudflare.com");'
new_ntp = 'esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.br");'
if old_ntp in ntp_text:
    patched_ntp = ntp_text.replace(old_ntp, new_ntp, 1)
elif new_ntp in ntp_text:
    patched_ntp = ntp_text
else:
    raise SystemExit("Âncora NTP desconhecida; nenhum arquivo foi alterado.")

old_name = 'return "Europe/Amsterdam";'
new_name = 'return "America/Sao_Paulo";'
old_code = 'return "CET-1CEST,M3.5.0,M10.5.0/3";  // Default: Europe/Amsterdam'
new_code = 'return "<-03>3";  // Default: America/Sao_Paulo'
if old_name in time_text and old_code in time_text:
    patched_time = time_text.replace(old_name, new_name, 1).replace(old_code, new_code, 1)
elif new_name in time_text and new_code in time_text:
    patched_time = time_text
else:
    raise SystemExit("Âncoras de timezone desconhecidas/parciais; nenhum arquivo foi alterado.")

old_epdiy = '''  epdiy:
    git: https://github.com/Shadowtrance/epdiy.git
    version: 2.0.1'''
new_epdiy = '''  epdiy:
    git: https://github.com/vroland/epdiy.git
    version: 2.1.0'''
if old_epdiy in manifest_text:
    patched_manifest = manifest_text.replace(old_epdiy, new_epdiy, 1)
elif new_epdiy in manifest_text:
    patched_manifest = manifest_text
else:
    raise SystemExit("Âncora EPDiy desconhecida/ambígua; nenhum arquivo foi alterado.")

old_cmake = '''add_custom_target(AlwaysRun
    COMMAND ${CMAKE_COMMAND} -E rm -f "${GENERATED_DIR}/devicetree.c"
)
'''
old_depends = '    DEPENDS AlwaysRun "${DEVICETREE_LOCATION}/devicetree.yaml" # AlwaysRun ensures it always gets built'
new_depends = '    DEPENDS "${DEVICETREE_LOCATION}/devicetree.yaml"'
if old_cmake in cmake_text and old_depends in cmake_text:
    patched_cmake = cmake_text.replace(old_cmake, "", 1).replace(old_depends, new_depends, 1)
elif old_cmake not in cmake_text and new_depends in cmake_text:
    patched_cmake = cmake_text
else:
    raise SystemExit("Âncoras do gerador Device Tree desconhecidas/parciais; nenhum arquivo foi alterado.")

decls = decl_anchor + "\n" + "\n".join(
    f"    namespace {name} {{ extern const AppManifest manifest; }}" for name in apps
)
regs = reg_anchor + "\n" + "\n".join(
    f"    addAppManifest(app::{name}::manifest);" for name in apps
)
patched_registry = registry_text.replace(decl_anchor, decls, 1).replace(reg_anchor, regs, 1)

writes = {
    registry: patched_registry,
    ntp: patched_ntp,
    time_settings: patched_time,
    component_manifest: patched_manifest,
    firmware_cmake: patched_cmake,
}
for name, filename in apps.items():
    writes[destinations[name]] = (overlay / name / filename).read_text()

# Stage all bytes first, then replace. Roll back every touched file if any operation fails.
backups = {path: path.read_bytes() if path.exists() else None for path in writes}
created_dirs = []
try:
    with tempfile.TemporaryDirectory(prefix=".pocket-overlay-", dir=target) as temp:
        staged = {}
        for index, (path, content) in enumerate(writes.items()):
            stage = Path(temp) / str(index)
            stage.write_text(content)
            staged[path] = stage
        for path, stage in staged.items():
            missing = []
            parent = path.parent
            while not parent.exists():
                missing.append(parent)
                parent = parent.parent
            path.parent.mkdir(parents=True, exist_ok=True)
            created_dirs.extend(reversed(missing))
            os.replace(stage, path)
except Exception:
    for path, old in backups.items():
        if old is None:
            path.unlink(missing_ok=True)
        else:
            path.write_bytes(old)
    for directory in reversed(created_dirs):
        try:
            directory.rmdir()
        except OSError:
            pass
    raise

print("Pocket Edition 0.7.0 integrada: Launcher, Conversor e Galeria.")
print("NTP nativo: pool.ntp.br; timezone padrão: America/Sao_Paulo (offset fixo UTC-03).")
print("EPDiy: repositório oficial vroland/epdiy, ref 2.1.0 (compatibilidade IDF 5.5).")
print("Device Tree: removida a regra AlwaysRun que apagava o arquivo durante builds paralelos.")
print("O overlay de hardware adiciona apenas PowerDevice e a seleção do launcher; drivers, DTS e pinagem permanecem intactos.")
print("A bateria é integrada no perfil Guition via PowerDevice; compile e teste na placa antes do uso.")
PY

python3 - "$TARGET" <<'PY'
from pathlib import Path
import sys
toolbar = Path(sys.argv[1]) / "Tactility/Source/lvgl/Toolbar.cpp"
if not toolbar.is_file():
    raise SystemExit(f"Toolbar nativo ausente: {toolbar}")
source = toolbar.read_text()
old = 'toolbar_set_nav_action(obj, LV_SYMBOL_CLOSE, &stop_app, nullptr);'
new = 'toolbar_set_nav_action(obj, LV_SYMBOL_HOME, &stop_app, nullptr);'
if source.count(old) == 1:
    toolbar.write_text(source.replace(old, new, 1))
elif source.count(new) == 1:
    pass
else:
    raise SystemExit("Âncora de navegação inesperada; toolbar não foi alterada.")
print("Navegação unificada: botão Home/Voltar usa app::stop() no toolbar nativo.")
PY

bash "$(cd "$(dirname "$0")" && pwd)/apply-hardware-overlay.sh" "$TARGET"
