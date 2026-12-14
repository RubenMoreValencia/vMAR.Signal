#!/bin/bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
if [ "$#" -ne 2 ]; then
  echo "Uso: $0 /ruta/a/vMAR.NumAlg /ruta/al/numalg-install"
  exit 2
fi
NUMALG_SOURCE="$1"
NUMALG_PREFIX="$2"
VALIDATION_DIR="${SIGNAL_VALIDATION_DIR:-$(cd "$ROOT/.." && pwd)/Validacion_vMAR_Signal_H01}"
SIGNAL_PREFIX="$VALIDATION_DIR/signal-install"
EXPECTED_NUMALG="3f358526315363b17569ae3a00ba37a810f92695"

if [ -e "$VALIDATION_DIR" ]; then
  echo "Detenido: ya existe $VALIDATION_DIR; no se modificó. Defina SIGNAL_VALIDATION_DIR con otra ruta vacía."
  exit 2
fi
test -e "$NUMALG_SOURCE/.git" || {
  echo "No se encuentran metadatos Git en $NUMALG_SOURCE"
  exit 2
}
ACTUAL_NUMALG="$(git -C "$NUMALG_SOURCE" rev-parse HEAD)"
if [ "$ACTUAL_NUMALG" != "$EXPECTED_NUMALG" ]; then
  echo "Detenido: NumAlg HEAD=$ACTUAL_NUMALG; se requiere el pin $EXPECTED_NUMALG"
  exit 2
fi
if [ -n "$(git -C "$NUMALG_SOURCE" status --porcelain --untracked-files=no)" ]; then
  echo "Detenido: NumAlg tiene archivos versionados modificados; se requiere el pin sin cambios."
  exit 2
fi
test -f "$NUMALG_PREFIX/lib/cmake/vmar_numalg/vmar_numalgConfig.cmake" || {
  echo "No se encuentra el paquete CMake de NumAlg en $NUMALG_PREFIX"
  exit 2
}
test -f "$NUMALG_PREFIX/lib/libvmar_numalg.dylib" || {
  echo "No se encuentra libvmar_numalg.dylib en $NUMALG_PREFIX/lib"
  exit 2
}

mkdir -p "$VALIDATION_DIR"
printf 'Signal source: %s\nNumAlg source: %s\nNumAlg commit: %s\nNumAlg prefix: %s\nEvidence: %s\n' \
  "$ROOT" "$NUMALG_SOURCE" "$ACTUAL_NUMALG" "$NUMALG_PREFIX" "$VALIDATION_DIR"

set -o pipefail
cmake -S "$ROOT" -B "$VALIDATION_DIR/signal-build-release" \
  -DCMAKE_PREFIX_PATH="$NUMALG_PREFIX" \
  -DCMAKE_BUILD_TYPE=Release -DSIGNAL_BUILD_TESTS=ON \
  -DCMAKE_INSTALL_PREFIX="$SIGNAL_PREFIX" \
  2>&1 | tee "$VALIDATION_DIR/signal-configure-release.log"
cmake --build "$VALIDATION_DIR/signal-build-release" --parallel 4 \
  2>&1 | tee "$VALIDATION_DIR/signal-build-release.log"
ctest --test-dir "$VALIDATION_DIR/signal-build-release" --output-on-failure \
  2>&1 | tee "$VALIDATION_DIR/signal-ctest-release.log"

cmake -S "$ROOT" -B "$VALIDATION_DIR/signal-build-sanitize" \
  -DCMAKE_PREFIX_PATH="$NUMALG_PREFIX" -DCMAKE_BUILD_TYPE=Debug \
  -DSIGNAL_ENABLE_SANITIZERS=ON -DSIGNAL_BUILD_TESTS=ON \
  2>&1 | tee "$VALIDATION_DIR/signal-configure-sanitize.log"
cmake --build "$VALIDATION_DIR/signal-build-sanitize" --parallel 4 \
  2>&1 | tee "$VALIDATION_DIR/signal-build-sanitize.log"
ctest --test-dir "$VALIDATION_DIR/signal-build-sanitize" --output-on-failure \
  2>&1 | tee "$VALIDATION_DIR/signal-ctest-sanitize.log"

cmake --install "$VALIDATION_DIR/signal-build-release" \
  2>&1 | tee "$VALIDATION_DIR/signal-install.log"
cmake -S "$ROOT/examples/installed_consumer" -B "$VALIDATION_DIR/consumer-build" \
  -DCMAKE_PREFIX_PATH="$SIGNAL_PREFIX;$NUMALG_PREFIX" -DCMAKE_BUILD_TYPE=Release \
  2>&1 | tee "$VALIDATION_DIR/consumer-configure.log"
cmake --build "$VALIDATION_DIR/consumer-build" --parallel 4 \
  2>&1 | tee "$VALIDATION_DIR/consumer-build.log"
"$VALIDATION_DIR/consumer-build/signal_external_consumer" \
  2>&1 | tee "$VALIDATION_DIR/consumer-run.log"

nm -gU "$SIGNAL_PREFIX/lib/libvmar_signal.dylib" \
  2>&1 | tee "$VALIDATION_DIR/signal-symbols.log"
grep '_vmar_signal_' "$VALIDATION_DIR/signal-symbols.log"
otool -L "$SIGNAL_PREFIX/lib/libvmar_signal.dylib" \
  2>&1 | tee "$VALIDATION_DIR/signal-otool.log"
grep 'libvmar_numalg.dylib' "$VALIDATION_DIR/signal-otool.log"

echo "Native Signal-H01 gates PASS. Python and R checks remain separate, as documented."
