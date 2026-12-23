#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
COMP_DIR="$HOME/Library/Audio/Plug-Ins/Components"
VST3_DIR="$HOME/Library/Audio/Plug-Ins/VST3"

echo "=== Instalador Sayr Body (macOS Apple Silicon) ==="

killall "Sayr Body" 2>/dev/null || true

mkdir -p "$COMP_DIR" "$VST3_DIR"

if [ -d "$SCRIPT_DIR/Sayr Body.component" ]; then
  rm -rf "$COMP_DIR/Sayr Body.component"
  cp -R "$SCRIPT_DIR/Sayr Body.component" "$COMP_DIR/"
  xattr -dr com.apple.quarantine "$COMP_DIR/Sayr Body.component" 2>/dev/null || true
  echo "[OK] Audio Unit instalado em $COMP_DIR/Sayr Body.component"
fi

if [ -d "$SCRIPT_DIR/Sayr Body.vst3" ]; then
  rm -rf "$VST3_DIR/Sayr Body.vst3"
  cp -R "$SCRIPT_DIR/Sayr Body.vst3" "$VST3_DIR/"
  xattr -dr com.apple.quarantine "$VST3_DIR/Sayr Body.vst3" 2>/dev/null || true
  echo "[OK] VST3 instalado em $VST3_DIR/Sayr Body.vst3"
fi

if [ -d "$SCRIPT_DIR/Sayr Body.app" ]; then
  xattr -dr com.apple.quarantine "$SCRIPT_DIR/Sayr Body.app" 2>/dev/null || true
  echo "[OK] Abrindo Sayr Body Standalone..."
  open "$SCRIPT_DIR/Sayr Body.app"
fi

echo "Instalacao concluida. Reinicie sua DAW para listar o Sayr Body."
