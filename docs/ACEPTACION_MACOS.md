# Secuencia de aceptación local — macOS

Ejecutar desde Terminal, en la carpeta raíz `vMAR.Signal`, con Xcode Command Line Tools, CMake 3.21 o posterior, Python 3 y NumAlg 1.3.0 candidato instalado desde el commit fijado en `dependencies.lock`.

## Comprobación inicial

Confirme que `NUMALG_PREFIX` apunta al prefijo aislado que contiene `lib/cmake/vmar_numalg/vmar_numalgConfig.cmake` y `lib/libvmar_numalg.dylib`. Si el prefijo de Opt sigue disponible, puede reutilizarse, pero primero verifique sus archivos y el commit de origen. No sustituya el pin por HEAD.

```sh
set -euo pipefail
ROOT="/Users/rubenmorevalencia/Desktop/vMAR_Proyecto"
SIGNAL="$ROOT/vMAR.Signal"
NUMALG="$ROOT/vMAR.NumAlg"
NUMALG_PREFIX="$ROOT/Validacion_vMAR_Opt_H01/numalg-install"

sw_vers -productVersion
clang --version | head -n 1
cmake --version | head -n 1
python3 --version
Rscript --version 2>&1
test -f "$SIGNAL/CMakeLists.txt" && echo "Signal encontrado: $SIGNAL"
test -f "$NUMALG_PREFIX/lib/cmake/vmar_numalg/vmar_numalgConfig.cmake"
test -f "$NUMALG_PREFIX/lib/libvmar_numalg.dylib"
git -C "$NUMALG" status --short --branch
git -C "$NUMALG" rev-parse HEAD
```

El commit debe ser `3f358526315363b17569ae3a00ba37a810f92695` y no debe haber cambios en archivos versionados. Si la ruta del prefijo no existe, detenerse y verificar el prefijo real antes de continuar.

## Puertas nativas agrupadas

El script configura, construye y ejecuta CTest Release; luego hace lo mismo con ASan/UBSan; instala Release; compila y ejecuta un consumidor externo; e inspecciona símbolos y dependencias. Se detiene en el primer fallo. El directorio de evidencia no debe existir antes de la ejecución.

```sh
"$ROOT/scripts/validate_macos.sh" "$NUMALG" "$NUMALG_PREFIX"
```

Resultado esperado al completar las puertas nativas: CTest `1/1` PASS en Release y Sanitizers; consumidor `installed Signal consumer PASS`; símbolos `_vmar_signal_*`; dependencia visible a NumAlg. La salida real, no este resultado esperado, determina el estado.

## Pruebas Python — solo tras aprobar puertas nativas

Desde la raíz del repositorio, usar el prefijo `signal-install` creado por el script:

```sh
export VMAR_SIGNAL_LIBRARY_PATH="$ROOT/Validacion_vMAR_Signal_H01/signal-install/lib/libvmar_signal.dylib"
export DYLD_LIBRARY_PATH="$NUMALG_PREFIX/lib${DYLD_LIBRARY_PATH:+:$DYLD_LIBRARY_PATH}"
python3 -m pip install -e bindings/python
python3 -m unittest discover -s bindings/python/tests -v
```

Resultado esperado: cinco pruebas Python PASS, incluida una comparación de FFT compleja con DFT directa. No ejecutarlas si las puertas C fallaron.

## Oráculos R — ejecutar después en RStudio

Establecer el directorio de trabajo en la raíz `vMAR.Signal` y ejecutar:

```r
source("reference/run_in_RStudio_SIGNAL_H01.R", encoding = "UTF-8")
```

Resultado esperado: `SIGNAL-H01 independent R oracle PASS`. Este script no carga ni invoca la biblioteca C.

## Cierre de evidencia

Tras aceptar todas las puertas: revisar logs en `Validacion_vMAR_Signal_H01`, completar `ESTADO_ACEPTACION.md` y `RESULTADOS_H01_MACOS.md` con salidas observadas, verificar el ZIP/manifiesto SHA-256 y confirmar que la documentación de publicación mantiene el estado candidato. No crear tags ni publicar desde este flujo.
