# vMAR.Signal

**vMAR.Signal** es la biblioteca del ecosistema vMAR para operaciones sobre señales discretas. Esta carpeta contiene el candidato **Signal-H01**, correspondiente a MP-F8 / SPEC-13 del Plan Maestro. El contrato nativo es C23; se incluyen un consumidor Python del núcleo instalado y oráculos independientes en R y Python.

## Alcance de Signal-H01

- Búfer circular de capacidad fija y lectura cronológica de ventanas recientes.
- Convolución lineal completa y filtro FIR causal con historia inicial cero.
- FFT radix-2 de datos complejos en representación separada real/imaginaria.
- Frecuencia de un bin expresada como recíproco de la unidad temporal declarada por quien llama.
- Espacio de trabajo suministrado por el consumidor y resultados protegidos ante errores.

Las operaciones trabajan con un canal por llamada. Las series se representan como muestras `double`; el intervalo de muestreo debe ser positivo y finito. Signal no convierte unidades ni supone segundos, hercios u otra unidad física. La salida de frecuencia usa `1 / unidad_de_tiempo`.

## Posición en el ecosistema

```mermaid
flowchart TD
    DATA["Consumidor: muestras, intervalo y unidades"] --> SIGNAL["vMAR.Signal: ventanas, FIR, convolución y FFT"]
    NUMALG["vMAR.NumAlg: reducciones algebraicas exactas"] --> SIGNAL
    SIGNAL --> OUT["Muestras filtradas, convolución o espectro"]
    SIGNAL -. "proveedor posterior" .-> EST["EstObs: observación y estimación"]
    SIGNAL -. "proveedor posterior" .-> ID["IdentSys: identificación y validación"]
```

Signal procesa señales y entrega resultados. No estima estados, no identifica parámetros, no regula sistemas ni detecta transiciones físicas de modos. `vMAR.Hybrid` conserva la responsabilidad de guardas y reinicios de eventos; `vMAR.PlanTray` planifica referencias y no forma parte de esta dependencia.

## Dependencia fijada

El candidato usa **vMAR.NumAlg 1.3.0**, revisión `3f358526315363b17569ae3a00ba37a810f92695`, mediante el target `vmar::vmar_numalg`. Se consume `vmar_na_dot` para las reducciones de los productos internos usados por convolución y mariposas de la FFT. El pin identifica una candidata concreta; no declara por sí solo que NumAlg 1.3.0 sea una publicación estable.

## Estado

La carpeta propone `0.1.0` como primer identificador candidato, porque las fuentes adjuntas no contienen una implementación ni una línea de publicación previa de Signal. **Signal-H01 tiene aceptación local reportada en macOS; la candidata sigue sin publicación ni etiqueta.** La comprobación final del manifiesto se realiza tras aplicar el cierre documental. Consulte [estado de aceptación](docs/ESTADO_ACEPTACION.md), [resultados macOS](docs/RESULTADOS_H01_MACOS.md) y [secuencia macOS](docs/ACEPTACION_MACOS.md).

## Compilar e instalar

Desde Terminal, con NumAlg 1.3.0 instalado en un prefijo aislado:

```sh
cmake -S . -B build \
  -DCMAKE_PREFIX_PATH="$NUMALG_PREFIX" \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
cmake --install build --prefix "$SIGNAL_PREFIX"
```

Para ejecutar las puertas en orden y registrar sus salidas, use `scripts/validate_macos.sh` como indica [la secuencia de aceptación](docs/ACEPTACION_MACOS.md). El consumidor instalado está en `examples/installed_consumer`.

## Python

Después de instalar la biblioteca C y NumAlg, configure `VMAR_SIGNAL_LIBRARY_PATH` con la ruta absoluta a `libvmar_signal.dylib` y ajuste `DYLD_LIBRARY_PATH` para incluir el directorio de `libvmar_numalg.dylib`. Desde la raíz de esta carpeta:

```sh
python3 -m pip install -e bindings/python
python3 -m unittest discover -s bindings/python/tests -v
```

```python
from vmar_signal import Signal

signal = Signal()
print(signal.convolve([1, 2, 3], [1, -1]))
print(signal.fft([1, 0, -1, 0])[0])
```

La envoltura no implementa algoritmos numéricos por separado: llama a la biblioteca C instalada. El oráculo R sí es independiente y se ejecuta desde RStudio con `source("reference/run_in_RStudio_SIGNAL_H01.R", encoding = "UTF-8")`.

## Límites H01

H01 no incluye FFT de longitudes arbitrarias, remuestreo, filtrado IIR, diseño automático de filtros, análisis de estabilidad, estimación de estado, detección de quiebres, identificación paramétrica, integración diferencial ni planificación. La FFT requiere longitud potencia de dos. La precisión de las funciones trigonométricas de los factores de giro depende de la biblioteca matemática del sistema; no se promete exactitud simbólica ni un límite universal de error.
