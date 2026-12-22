#!/usr/bin/env bash
set -euo pipefail

# Apply Pocket Edition native apps to an existing Tactility source checkout.
# This script intentionally touches only app source and the app registry.
# It never edits Devices/, display, touch, panel, QSPI, or board drivers.

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
OVERLAY_ROOT="$SCRIPT_DIR"
TACTILITY_ROOT="${1:-}"

if [[ -z "$TACTILITY_ROOT" ]]; then
  echo "Usage: $0 /path/to/Tactility"
  exit 2
fi

if [[ ! -f "$TACTILITY_ROOT/Tactility/Source/InitApps.cpp" ]]; then
  echo "Error: not a Tactility source tree (InitApps.cpp not found)." >&2
  exit 2
fi

if [[ ! -d "$TACTILITY_ROOT/Tactility/Source/app" ]]; then
  echo "Error: Tactility app source directory not found." >&2
  exit 2
fi

PATCH="$OVERLAY_ROOT/InitApps.cpp.patch"
if ! git -C "$TACTILITY_ROOT" apply --check "$PATCH"; then
  echo "Error: InitApps.cpp patch does not match this Tactility revision." >&2
  echo "No files were copied. Check out the source revision documented in README.md." >&2
  exit 1
fi

copy_app() {
  local name="$1"
  local source="$OVERLAY_ROOT/Tactility/Source/app/$name"
  local destination="$TACTILITY_ROOT/Tactility/Source/app/$name"
  if [[ ! -d "$source" ]]; then
    echo "Error: overlay app source missing: $source" >&2
    exit 1
  fi
  mkdir -p "$destination"
  cp -a "$source/." "$destination/"
}

copy_app pocketlauncher
copy_app pocketcalculator
copy_app pocketconverter

git -C "$TACTILITY_ROOT" apply "$PATCH"

echo "Pocket Edition native app sources and registry patch applied."
echo "Next: build the exact target device profile and verify it before changing launcherAppId."
echo "No display/touch drivers or device hardware descriptions were modified."
