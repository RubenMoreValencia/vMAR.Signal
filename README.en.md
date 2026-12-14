# vMAR.Signal

**vMAR.Signal** is the vMAR ecosystem library for operations on discrete signals. This folder contains **Signal-H01**, mapped to MP-F8 / SPEC-13 of the Master Plan. The normative native contract is C23; the package includes a Python consumer of the installed native library and independent R and Python oracles.

## Signal-H01 scope

- Fixed-capacity ring buffer and chronological reads of recent windows.
- Full linear convolution and causal FIR with zero initial history.
- Radix-2 FFT for complex input represented by separate real and imaginary arrays.
- Frequency-bin calculation in the reciprocal of the caller-declared time unit.
- Caller-owned workspace and protected outputs on errors.

Each operation processes one channel. Samples are `double`; the sample interval must be positive and finite. Signal does not convert units or assume seconds, hertz, or another physical unit. Frequency is returned in `1 / declared_time_unit`.

## Ecosystem position

```mermaid
flowchart TD
    DATA["Consumer: samples, interval and units"] --> SIGNAL["vMAR.Signal: windows, FIR, convolution and FFT"]
    NUMALG["vMAR.NumAlg: exact algebraic reductions"] --> SIGNAL
    SIGNAL --> OUT["Filtered samples, convolution or spectrum"]
    SIGNAL -. "future provider" .-> EST["EstObs: observation and estimation"]
    SIGNAL -. "future provider" .-> ID["IdentSys: identification and validation"]
```

Signal processes samples and returns results. It does not estimate states, identify parameters, control systems, or detect physical mode transitions. `vMAR.Hybrid` retains responsibility for event guards and resets; `vMAR.PlanTray` handles planning and is not a dependency here.

## Pinned dependency

This candidate uses **vMAR.NumAlg 1.3.0**, revision `3f358526315363b17569ae3a00ba37a810f92695`, through the `vmar::vmar_numalg` target. It consumes `vmar_na_dot` for the reductions used by convolution and FFT butterflies. The pin identifies one concrete candidate; it does not by itself declare NumAlg 1.3.0 a stable release.

## Status

This folder proposes `0.1.0` as the first candidate identifier because the supplied sources contain no previous Signal implementation or publication line. **Signal-H01 has reported local macOS acceptance; the candidate remains unpublished and untagged.** The final manifest check follows the documentation closure update. See [acceptance status](docs/ESTADO_ACEPTACION.md), [macOS results](docs/RESULTADOS_H01_MACOS.md), and the [macOS sequence](docs/ACEPTACION_MACOS.md).

## Build and install

From Terminal, with NumAlg 1.3.0 installed in an isolated prefix:

```sh
cmake -S . -B build \
  -DCMAKE_PREFIX_PATH="$NUMALG_PREFIX" \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
cmake --install build --prefix "$SIGNAL_PREFIX"
```

Use `scripts/validate_macos.sh` to run and log the gates in order as described in [acceptance sequence](docs/ACEPTACION_MACOS.md). The installed consumer is under `examples/installed_consumer`.

## Python

After installing the C library and NumAlg, set `VMAR_SIGNAL_LIBRARY_PATH` to the absolute path of `libvmar_signal.dylib` and add the `libvmar_numalg.dylib` directory to `DYLD_LIBRARY_PATH`. From this folder:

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

The wrapper does not duplicate numerical algorithms; it calls the installed C library. The R oracle is independent and runs in RStudio with `source("reference/run_in_RStudio_SIGNAL_H01.R", encoding = "UTF-8")`.

## H01 limits

H01 does not include arbitrary-length FFT, resampling, IIR filters, automatic filter design, stability analysis, state estimation, change detection, parameter identification, differential integration, or planning. FFT lengths must be powers of two. Trigonometric twiddle factors depend on the host math library; no symbolic-exactness or universal error bound is claimed.
