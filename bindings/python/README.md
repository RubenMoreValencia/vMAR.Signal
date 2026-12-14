# Consumidor Python de vMAR.Signal

Este paquete ofrece una interfaz Python fina mediante `ctypes`; las operaciones numéricas se ejecutan en la biblioteca C23 instalada. Requiere Python 3.10 o posterior y no requiere NumPy ni SciPy.

## Instalación

Primero compile e instale Signal-H01 y su dependencia NumAlg siguiendo [`docs/ACEPTACION_MACOS.md`](../../docs/ACEPTACION_MACOS.md). Luego, desde la raíz del repositorio:

```sh
python3 -m pip install -e bindings/python
export VMAR_SIGNAL_LIBRARY_PATH="/ruta/absoluta/signal-install/lib/libvmar_signal.dylib"
export DYLD_LIBRARY_PATH="/ruta/absoluta/numalg-install/lib${DYLD_LIBRARY_PATH:+:$DYLD_LIBRARY_PATH}"
python3 -m unittest discover -s bindings/python/tests -v
```

En Linux, ajuste la extensión de la biblioteca y use `LD_LIBRARY_PATH`.

## Ejemplo

```python
from vmar_signal import Signal

api = Signal()
conv = api.convolve([1, 2, 3], [1, -1])
filtered = api.fir([1, 2, 3], [0.5, 0.5])
real, imag = api.fft([1, 0, -1, 0])
real_back, imag_back = api.fft(real, imag, inverse=True, scaling="inverse_n")
print(conv, filtered, real, real_back)
```

Los errores C se convierten en `SignalError`, que conserva el código nativo en `.code`. El wrapper asigna arreglos temporales Python para construir las llamadas; la garantía de workspace sin heap aplica al núcleo C, no a esta capa de conveniencia.
