"""Thin Python consumer for the installed vMAR.Signal native library."""

from __future__ import annotations

import ctypes as ct
import ctypes.util
import os
from pathlib import Path
from typing import Iterable, Sequence


class SignalError(RuntimeError):
    """Native Signal operation failed; ``code`` is the vMAR.Signal status."""

    def __init__(self, code: int, message: str):
        super().__init__(message)
        self.code = code


class _Ring(ct.Structure):
    _fields_ = [("storage", ct.POINTER(ct.c_double)),
                ("capacity", ct.c_size_t),
                ("count", ct.c_size_t),
                ("next", ct.c_size_t)]


def _double_array(values: Iterable[float]) -> ct.Array:
    return (ct.c_double * len(values))(*(float(v) for v in values))  # type: ignore[arg-type]


class Signal:
    """Python API backed by vMAR.Signal; set ``VMAR_SIGNAL_LIBRARY_PATH`` first."""

    def __init__(self, library_path: str | os.PathLike[str] | None = None):
        path = library_path or os.environ.get("VMAR_SIGNAL_LIBRARY_PATH")
        if path is None:
            found = ctypes.util.find_library("vmar_signal")
            if found is None:
                raise SignalError(1, "Set VMAR_SIGNAL_LIBRARY_PATH to the installed shared library.")
            load_path = found
        else:
            load_path = str(Path(path).expanduser())
            if os.path.sep in load_path:
                load_path = str(Path(load_path).resolve())
        try:
            self._lib = ct.CDLL(load_path)
        except OSError as exc:
            raise SignalError(1, f"Cannot load vMAR.Signal: {exc}") from exc
        self._bind()

    def _bind(self) -> None:
        lib = self._lib
        dp = ct.POINTER(ct.c_double)
        lib.vmar_signal_status_string.argtypes = [ct.c_int]
        lib.vmar_signal_status_string.restype = ct.c_char_p
        lib.vmar_signal_convolve_workspace_required.argtypes = [ct.c_size_t, ct.c_size_t]
        lib.vmar_signal_convolve_workspace_required.restype = ct.c_size_t
        lib.vmar_signal_convolve.argtypes = [dp, ct.c_size_t, dp, ct.c_size_t, dp, ct.c_size_t, dp, ct.c_size_t]
        lib.vmar_signal_convolve.restype = ct.c_int
        lib.vmar_signal_fir_workspace_required.argtypes = [ct.c_size_t, ct.c_size_t]
        lib.vmar_signal_fir_workspace_required.restype = ct.c_size_t
        lib.vmar_signal_fir.argtypes = [dp, ct.c_size_t, dp, ct.c_size_t, dp, ct.c_size_t, dp, ct.c_size_t]
        lib.vmar_signal_fir.restype = ct.c_int
        lib.vmar_signal_fft_workspace_required.argtypes = [ct.c_size_t]
        lib.vmar_signal_fft_workspace_required.restype = ct.c_size_t
        lib.vmar_signal_fft.argtypes = [dp, dp, ct.c_size_t, ct.c_int, ct.c_int,
                                        dp, dp, ct.c_size_t, dp, ct.c_size_t]
        lib.vmar_signal_fft.restype = ct.c_int
        lib.vmar_signal_frequency_bin.argtypes = [ct.c_double, ct.c_size_t, ct.c_size_t, dp]
        lib.vmar_signal_frequency_bin.restype = ct.c_int
        lib.vmar_signal_ring_init.argtypes = [ct.POINTER(_Ring), dp, ct.c_size_t]
        lib.vmar_signal_ring_init.restype = ct.c_int
        lib.vmar_signal_ring_push.argtypes = [ct.POINTER(_Ring), ct.c_double]
        lib.vmar_signal_ring_push.restype = ct.c_int
        lib.vmar_signal_ring_read_latest.argtypes = [ct.POINTER(_Ring), ct.c_size_t, dp, ct.c_size_t]
        lib.vmar_signal_ring_read_latest.restype = ct.c_int

    def _check(self, code: int) -> None:
        if code != 0:
            raw = self._lib.vmar_signal_status_string(code)
            msg = raw.decode("utf-8", "replace") if raw else "unknown Signal error"
            raise SignalError(code, msg)

    def convolve(self, signal: Sequence[float], kernel: Sequence[float]) -> list[float]:
        x, h = _double_array(signal), _double_array(kernel)
        n = len(x) + len(h) - 1
        out = (ct.c_double * n)()
        required = self._lib.vmar_signal_convolve_workspace_required(len(x), len(h))
        if required == 0:
            raise SignalError(2, "Signal and kernel must be non-empty and dimensions must fit size_t.")
        work = (ct.c_double * required)()
        code = self._lib.vmar_signal_convolve(x, len(x), h, len(h), out, n, work, required)
        self._check(code)
        return list(out)

    def fir(self, signal: Sequence[float], coefficients: Sequence[float]) -> list[float]:
        x, b = _double_array(signal), _double_array(coefficients)
        if len(x) == 0 or len(b) == 0:
            raise SignalError(2, "Signal and coefficient vectors must be non-empty.")
        out = (ct.c_double * len(x))()
        required = self._lib.vmar_signal_fir_workspace_required(len(x), len(b))
        if required == 0:
            raise SignalError(2, "Dimensions overflow the native workspace calculation.")
        work = (ct.c_double * required)()
        self._check(self._lib.vmar_signal_fir(x, len(x), b, len(b), out, len(x), work, required))
        return list(out)

    def fft(self, real: Sequence[float], imag: Sequence[float] | None = None, *,
            inverse: bool = False, scaling: str = "none") -> tuple[list[float], list[float]]:
        if len(real) == 0:
            raise SignalError(2, "FFT input must be non-empty.")
        im_values = imag if imag is not None else [0.0] * len(real)
        if len(im_values) != len(real):
            raise SignalError(2, "Real and imaginary input lengths must match.")
        scale_map = {"none": 0, "inverse_n": 1, "unitary": 2}
        if scaling not in scale_map:
            raise SignalError(7, "scaling must be 'none', 'inverse_n', or 'unitary'.")
        xr, xi = _double_array(real), _double_array(im_values)
        n = len(xr)
        yr, yi = (ct.c_double * n)(), (ct.c_double * n)()
        required = self._lib.vmar_signal_fft_workspace_required(n)
        if required == 0:
            raise SignalError(2, "FFT length must be a positive power of two.")
        work = (ct.c_double * required)()
        direction = 1 if inverse else -1
        self._check(self._lib.vmar_signal_fft(xr, xi, n, direction, scale_map[scaling],
                                              yr, yi, n, work, required))
        return list(yr), list(yi)

    def frequency_bin(self, sample_interval: float, transform_length: int, bin_index: int) -> float:
        value = ct.c_double()
        self._check(self._lib.vmar_signal_frequency_bin(sample_interval, transform_length, bin_index,
                                                        ct.byref(value)))
        return value.value

    def ring(self, capacity: int) -> "RingBuffer":
        return RingBuffer(self, capacity)


class RingBuffer:
    """Fixed-capacity real-sample ring; reads return oldest-to-newest order."""

    def __init__(self, api: Signal, capacity: int):
        if capacity <= 0:
            raise SignalError(2, "capacity must be positive.")
        self._api = api
        self._storage = (ct.c_double * capacity)()
        self._ring = _Ring()
        api._check(api._lib.vmar_signal_ring_init(ct.byref(self._ring), self._storage, capacity))

    def push(self, sample: float) -> None:
        self._api._check(self._api._lib.vmar_signal_ring_push(ct.byref(self._ring), float(sample)))

    def latest(self, count: int) -> list[float]:
        if count <= 0:
            raise SignalError(2, "count must be positive.")
        out = (ct.c_double * count)()
        self._api._check(self._api._lib.vmar_signal_ring_read_latest(ct.byref(self._ring), count,
                                                                      out, count))
        return list(out)


__all__ = ["RingBuffer", "Signal", "SignalError"]
