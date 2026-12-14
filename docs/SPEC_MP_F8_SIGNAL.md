# Especificación de Signal-H01 — MP-F8 / SPEC-13

## Propósito

Proveer contratos deterministas para procesar señales discretas y ventanas de muestras, reutilizando las reducciones algebraicas disponibles en NumAlg. La biblioteca no formaliza modelos diferenciales ni asigna significado físico a canales, unidades o eventos.

## Requisitos funcionales

| ID | Requisito verificable | Operación H01 |
|---|---|---|
| SIG-H01-01 | Mantener una ventana de longitud fija sin asignación del heap en el núcleo C; sobrescribir la muestra más antigua al llenarse. | `ring_init`, `ring_push`, `ring_read_latest` |
| SIG-H01-02 | Copiar una ventana reciente en orden cronológico; rechazar capacidad insuficiente sin tocar la salida. | `ring_read_latest` |
| SIG-H01-03 | Calcular convolución lineal completa entre dos vectores finitos y no vacíos. | `convolve` |
| SIG-H01-04 | Aplicar un FIR causal con historia inicial cero y coeficientes en orden directo. | `fir` |
| SIG-H01-05 | Calcular FFT radix-2 sobre componentes reales e imaginarias separadas, con dirección y normalización explícitas. | `fft` |
| SIG-H01-06 | Calcular la frecuencia del bin k usando el intervalo de muestreo y el periodo de la transformada. | `frequency_bin` |
| SIG-H01-07 | Exponer estados de error distintos y conservar las salidas ante fallas de entrada, capacidad, workspace o aritmética. | Funciones públicas |
| SIG-H01-08 | Entregar workspace requerido por dimensión, sin asignación dinámica ni estado global dentro de la biblioteca C. | Funciones `*_workspace_required` |

## Exclusiones

H01 no incluye remuestreo, FFT arbitraria, STFT/espectrograma, diseño de filtros, IIR, filtrado multicanal en una sola llamada, detección de cambios, estimación de estados, identificación paramétrica, control, integración, planificación ni manejo de eventos físicos. Un consumidor puede procesar canales independientes mediante llamadas separadas.

## Contrato matemático

Para `x` de longitud n y `h` de longitud m, la convolución completa devuelve n+m−1 muestras:

`y[k] = sum_i x[i] h[k-i]`, tomando cero fuera de los dominios de los vectores.

El FIR H01 supone historia previa nula:

`y[k] = sum_(j=0..m-1) b[j] x[k-j]`.

La transformada forward usa `X[k] = sum_(j=0..N-1) x[j] exp(-2πi jk/N)`. La inversa cambia el signo del exponente. La opción `INVERSE_N` divide por N solo en la inversa; `UNITARY` multiplica ambas direcciones por 1/sqrt(N). La salida sigue el orden natural de índices.

La frecuencia del bin es `k / (N * Δt)`. La API acepta `Δt` en cualquier unidad temporal declarada por el consumidor y devuelve la unidad recíproca correspondiente. No hace conversión dimensional.

## Supuestos y límites numéricos

- Los datos activos, coeficientes, intervalo temporal y resultados deben ser finitos.
- El FFT requiere N potencia de dos. La convolución y FIR aceptan longitudes positivas no restringidas hasta el límite de `size_t` y del workspace disponible.
- NumAlg realiza las reducciones dot de forma exacta conforme a su contrato; senos y cosenos de los factores de giro provienen de `libm` del anfitrión. La acumulación global de FFT no se afirma exacta ni se ofrece una cota universal de error.
- El anillo es estado mutable propiedad del llamador; el llamador sincroniza escrituras concurrentes.
- Los búferes de workspace deben ser disjuntos de entradas y salidas. Convolución, FIR y FFT calculan en workspace y copian los resultados al final; entradas y salidas pueden compartir almacenamiento cuando el workspace siga siendo disjunto.

## Criterios de aceptación H01

1. C23 Release: configuración, compilación, CTest y consumidor CMake instalado.
2. C23 Debug con ASan/UBSan: configuración, compilación y CTest.
3. Oráculos independientes R base y Python estándar para convolución, FIR, FFT e índice de frecuencia; casos impulso, sinusoidal y Parseval.
4. Consumidor Python de la biblioteca instalada, con casos correctos, errores y FFT round-trip.
5. Inspección de símbolos y dependencias dinámicas en macOS; verificación SHA-256 completa.
6. Evidencia de máquina, versión exacta de NumAlg y revisión consumida. No inferir aceptación macOS desde pruebas de otro anfitrión.
