# Oráculos independientes y contraste

| Oráculo | Fuente | Implementación independiente | Uso |
|---|---|---|---|
| R base | `reference/run_in_RStudio_SIGNAL_H01.R` | Bucles explícitos para convolución/FIR; `fft()` de R base para espectro y round-trip. | Contrastar C desde RStudio; no carga la biblioteca nativa. |
| Python estándar | `reference/oracle_signal.py` | Sumas directas y DFT O(N²) con `cmath`; no importa `vmar_signal`. | Oráculo independiente; sin NumPy ni SciPy. |
| Python consumidor | `bindings/python/tests/test_signal.py` | Llama al C instalado vía `ctypes`; no es oráculo independiente. | Verificar interfaz Python y biblioteca instalada después de puertas C nativas. |

Casos base: `x=[1,2,3]`, `h=[1,-1]`, convolución `[1,1,1,-3]`; coeficientes FIR `[0.5,0.5]`, salida `[0.5,1.5,2.5]`; FFT forward de `[1,0,-1,0]` igual a `[0,2,0,2]`; impulso con espectro unitario; seno `[0,1,0,-1]` con bins imaginarios `-2i` y `+2i`; identidad de Parseval para FFT sin escala; inverse round-trip con escala `1/N`; `Δt=0.5`, `N=4`, bin 1 equivale a `0.5` en unidades recíprocas declaradas. Tolerancia de contraste `1e-14` en estos casos.

Los oráculos ejecutados en R/Python no certifican compilación C, ABI ni instalación. La suite Python de binding requiere cargar la biblioteca y su dependencia NumAlg instaladas.
