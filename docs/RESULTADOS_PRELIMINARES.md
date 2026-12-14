# Comprobación preliminar de desarrollo (entorno de trabajo)

Este registro corresponde a la compilación preliminar en el espacio de trabajo, antes de recibir las salidas de aceptación macOS del investigador. Las pruebas macOS, Python instalado y RStudio ejecutadas posteriormente se registran en `RESULTADOS_H01_MACOS.md`.

**Entorno:** Linux del espacio de trabajo, GCC 14.2, Python 3.12.16. CMake y R no están instalados.

| Comprobación | Resultado | Alcance de la evidencia |
|---|---|---|
| Compilación manual de la biblioteca NumAlg 1.3.0 del ZIP adjunto | PASS | C23/GCC; no fue posible verificar commit Git de la copia ZIP. No se ejecutó la aceptación de NumAlg. |
| Compilación manual del núcleo Signal con `-Wall -Wextra -Werror -pedantic` | PASS | Enlace dinámico contra la biblioteca NumAlg compilada manualmente. |
| Contrato nativo Signal-H01 | PASS | Ejecutable C compilado directamente; no CTest/CMake. |
| ASan/UBSan del núcleo y del contrato | PASS | `ASAN_OPTIONS=detect_leaks=0`. LeakSanitizer terminó con un error del entorno (`does not work under ptrace`); no se reporta como aprobado. |
| Consumidor C enlazado e invocado directamente | PASS | Salida `installed Signal consumer PASS; convolution=[1, 1, 1, -3]`. No probó la exportación e instalación CMake. |
| Pruebas del consumidor Python vía `ctypes` | PASS, 5/5 | Usando la biblioteca compartida de la compilación manual; incluye contraste FFT/DFT directa. |
| Oráculo Python independiente | PASS | `reference/oracle_signal.py`; no carga la biblioteca nativa. |
| Oráculo R independiente | Pendiente | R no está instalado en el entorno disponible. |
| Aceptación macOS y CMake en este entorno de trabajo | No ejecutada aquí | La aceptación local posterior del investigador está documentada en `RESULTADOS_H01_MACOS.md`. |

Estos resultados solo evidencian comprobaciones preliminares de esta copia de trabajo. No equivalen a aceptación macOS, release ni verificación del pin Git de NumAlg.
