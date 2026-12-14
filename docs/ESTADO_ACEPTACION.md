# Estado de aceptación — Signal-H01

**Candidato:** `0.1.0`; primer identificador de Signal. **Sin release ni etiqueta.**
**Hito:** Signal-H01, aceptado localmente según las salidas de macOS y RStudio compartidas por el investigador el 14-12-2026.
**Dependencia probada:** vMAR.NumAlg 1.3.0, commit `3f358526315363b17569ae3a00ba37a810f92695`; checkout limpio y prefijo instalado confirmados.

## Puertas observadas

| Puerta | Resultado | Evidencia compartida |
|---|---|---|
| Herramientas | PASS | macOS 15.7.9, Apple Clang 17, CMake 3.21.2, Python 3.13.0 y R 4.6.0. |
| Pin NumAlg | PASS para este consumo | `main...origin/main`, commit exacto `3f358526315363b17569ae3a00ba37a810f92695`, checkout sin cambios versionados y prefijo instalado. |
| Signal Release configure/build | PASS | `Validacion_vMAR_Signal_H01/signal-configure-release.log`, `signal-build-release.log`. |
| CTest Release | PASS, 1/1 | `signal-ctest-release.log`. |
| Signal ASan/UBSan configure/build | PASS | `signal-configure-sanitize.log`, `signal-build-sanitize.log`. |
| CTest ASan/UBSan | PASS, 1/1 | `signal-ctest-sanitize.log`. |
| Instalación | PASS | `signal-install.log`; biblioteca, encabezado y paquete CMake instalados. |
| Consumidor CMake externo | PASS | `consumer-configure.log`, `consumer-build.log`, `consumer-run.log`; salida `installed Signal consumer PASS; convolution=[1, 1, 1, -3]`. |
| API y carga dinámica | PASS | Se observaron 12 símbolos `_vmar_signal_*`; `otool -L` mostró `@rpath/libvmar_numalg.dylib`. El consumidor externo se ejecutó correctamente. |
| Consumidor Python | PASS, 5/5 | Instalación editable `vmar-signal 0.1.0` en `python-venv`; salida de unittest compartida en el chat. |
| Oráculo R independiente | PASS | Salida de `reference/run_in_RStudio_SIGNAL_H01.R` compartida en el chat; FFT, Parseval, FIR, convolución y frecuencia. |
| SHA-256 del candidato inicial | PASS, 30/30 | La extracción previa al cierre documental verificó las 30 entradas del manifiesto. |
| Integridad de la carpeta de publicación | Gate final obligatorio | Aplicar el ZIP de cierre y ejecutar `shasum -a 256 -c SHA256SUMS`; el manifiesto actualizado contiene 30 entradas. |

## Límites de esta aceptación

Estas salidas respaldan la aceptación local de **Signal-H01** en macOS 15.7.9. No declaran completa toda MP-F8, no aceptan NumAlg 1.3.0 como release y no publican Signal. El consumidor prueba el uso del símbolo `vmar_na_dot` y el enlace dinámico; la aceptación de NumAlg permanece independiente.

Las salidas Python y R fueron compartidas en el chat, no guardadas como logs del directorio de validación. Las puertas nativas tienen registros en `Validacion_vMAR_Signal_H01`. La candidata permanece sin release ni etiqueta hasta decisión del investigador.
