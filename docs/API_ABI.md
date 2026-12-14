# API / ABI de Signal-H01

## API pública

El encabezado público es `include/vmar_signal/signal.h`. CMake instala el target `vmar::signal`. La biblioteca mantiene memoria propia en la estructura de anillo solo cuando el consumidor proporciona el arreglo de muestras. Las demás operaciones reciben todos sus búferes y workspaces desde el consumidor.

| Función | Resultado | Workspace |
|---|---|---|
| `vmar_signal_ring_init/push/read_latest` | Estado `vmar_signal_status` | Ninguno adicional; almacenamiento aportado por el llamador. |
| `vmar_signal_convolve` | n+m−1 muestras | Salida staged + 2·min(n,m) doubles. |
| `vmar_signal_fir` | n muestras | Salida staged + 2·m doubles. |
| `vmar_signal_fft` | N valores complejos split | 2·N doubles. |
| `vmar_signal_frequency_bin` | Un escalar | Ninguno. |

Las funciones `*_workspace_required` devuelven cero si la forma no es positiva, no es admitida o el cálculo desborda. El llamador reserva ese número de doubles y comunica su capacidad real.

## Convenciones

- Muestras y coeficientes: `double`, vector contiguo, stride uno.
- Convolución: lineal completa; salida de tamaño `n + m - 1`.
- FIR: causal y con historia inicial cero; `b[0]` multiplica la muestra actual.
- FFT: radix-2, orden natural a la salida, componentes real/imaginaria separadas.
- Forward: exponente negativo, sin escala si `FFT_SCALE_NONE`.
- Inverse: exponente positivo; `FFT_SCALE_INVERSE_N` divide por N. `FFT_SCALE_UNITARY` escala ambas direcciones por `1/sqrt(N)`.
- Unidades: opacas para la biblioteca. `frequency_bin` devuelve `1 / unidad_de_Δt`.

## Estados

`OK`, argumento inválido, dimensión/overflow, capacidad insuficiente, workspace insuficiente o solapado, dato/resultado no finito, operación NumAlg fallida y opción no soportada. `vmar_signal_error_map` conserva errores comunes de NumAlg y agrupa los restantes como `ERR_NUMALG`.

## Atomicidad y aliasing

Convolución, FIR y FFT validan entradas antes de comprometer resultados. Si hay un error después del cálculo parcial, las salidas siguen sin cambios; el workspace puede quedar modificado. El workspace debe ser disjunto de todos los datos activos y salidas. Las salidas reales e imaginarias del FFT no pueden solaparse. Los métodos del anillo cambian el anillo solo tras aceptar una muestra finita.

## Dependencia y compatibilidad

La configuración requiere `vmar_numalg` con el target `vmar::vmar_numalg`, fijado por `docs/dependencies.lock`. No hay ABI histórica de Signal que preservar: el API/ABI `0.1` se identifica como primera candidata. Cambios de structs, enums o semántica que alteren la interpretación requieren revisión incompatible antes de una publicación.

El encabezado C de NumAlg 1.3.0 no declara un vector complejo C de alto nivel. Por eso Signal almacena complejos como dos arreglos reales y compone el producto de dos componentes con `vmar_na_dot`, que sí forma parte del contrato C fijado. Esta operación auxiliar es privada a la FFT; Signal no publica una segunda API general de álgebra compleja. Si una siguiente tarea necesitara operaciones complejas reutilizables fuera de FFT, se registraría primero la brecha en NumAlg.

## Python

`bindings/python` es un consumidor mediante `ctypes` de la biblioteca compartida instalada. La API C sigue siendo normativa. El módulo no incluye un backend Python alternativo ni carga R. El consumidor necesita resolver también la dependencia dinámica NumAlg al cargar Signal.
