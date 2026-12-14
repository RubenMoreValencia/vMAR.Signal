# Resultados de aceptación local — Signal-H01 en macOS

**Fecha reportada:** 14-12-2026  
**Estado:** puertas nativas, Python y R aprobadas localmente para Signal-H01. La carpeta que se publicará debe superar la comprobación de integridad después de aplicar el cierre documental.

## Entorno y dependencia

- macOS 15.7.9, Apple Clang 17, CMake 3.21.2, Python 3.13.0 y R 4.6.0.
- Fuente Signal: `/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.Signal`.
- NumAlg: checkout `main`, limpio, commit `3f358526315363b17569ae3a00ba37a810f92695`; prefijo instalado `Validacion_vMAR_Opt_H01/numalg-install`.
- Carpeta de evidencias nativas: `/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/Validacion_vMAR_Signal_H01`.

## Puertas nativas

| Prueba | Resultado informado |
|---|---|
| Configuración y compilación Release | PASS; biblioteca `libvmar_signal.dylib` y contrato compilados. |
| CTest Release | PASS, 1/1. |
| Configuración y compilación ASan/UBSan | PASS. |
| CTest ASan/UBSan | PASS, 1/1. |
| Instalación CMake | PASS; biblioteca, `signal.h` y archivos de configuración instalados. |
| Consumidor CMake externo | PASS; `installed Signal consumer PASS; convolution=[1, 1, 1, -3]`. |
| Símbolos públicos | PASS; se observaron 12 símbolos `_vmar_signal_*`. |
| Dependencia dinámica | PASS; `otool -L` mostró `@rpath/libvmar_numalg.dylib`; consumidor ejecutado correctamente. |

Los logs nativos están en la carpeta de validación indicada. La compilación usó NumAlg fijado; no constituye por sí sola una aceptación independiente del proveedor.

## Python

Se instaló el paquete editable `vmar-signal 0.1.0` en `Validacion_vMAR_Signal_H01/python-venv`. Resultado informado: 5 pruebas aprobadas, incluyendo convolución/FIR, FFT contra DFT directa, ida y vuelta FFT, frecuencia y buffer circular. El aviso de `pip` disponible no afectó la ejecución y no se actualizó `pip`.

## RStudio

El oráculo independiente terminó con `SIGNAL-H01 independent R oracle PASS`. La salida observada incluyó:

- Convolución `[1, 1, 1, -3]`.
- FIR `[0.5, 1.5, 2.5]`.
- FFT de bins conocidos, impulso, sinusoidal, Parseval e inversa.
- Bin de frecuencia 1 igual a `0.5` ciclos por unidad temporal declarada.

El script usa R base y no carga ni invoca la biblioteca C.

## Manifiesto

La carpeta inicial tuvo 30/30 archivos verificados antes del cierre documental. Este documento y los archivos de estado, changelog, trazabilidad, dependencia y README se actualizaron con los resultados observados; aplicar el ZIP de cierre y comprobar las 30 entradas de `SHA256SUMS` sobre la carpeta final antes de incorporarla al repositorio.
