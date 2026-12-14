"""Independent pure-Python numerical reference; never loads the C library."""
from cmath import exp, pi


def dft(values):
    n = len(values)
    return [sum(values[j] * exp(-2j * pi * k * j / n) for j in range(n)) for k in range(n)]


def convolution(x, h):
    return [sum(x[j] * h[k - j] for j in range(len(x)) if 0 <= k - j < len(h))
            for k in range(len(x) + len(h) - 1)]


def fir(x, b):
    return [sum(b[j] * x[k - j] for j in range(len(b)) if 0 <= k - j < len(x))
            for k in range(len(x))]


if __name__ == "__main__":
    assert convolution([1, 2, 3], [1, -1]) == [1, 1, 1, -3]
    assert fir([1, 2, 3], [0.5, 0.5]) == [0.5, 1.5, 2.5]
    spectrum = dft([1, 0, -1, 0])
    assert max(abs(a - b) for a, b in zip(spectrum, [0, 2, 0, 2])) < 1e-14
    impulse = dft([1, 0, 0, 0])
    assert max(abs(a - b) for a, b in zip(impulse, [1, 1, 1, 1])) < 1e-14
    sinusoid = dft([0, 1, 0, -1])
    assert max(abs(a - b) for a, b in zip(sinusoid, [0, -2j, 0, 2j])) < 1e-14
    assert abs(sum(v * v for v in [1, 0, -1, 0]) - sum(abs(v) ** 2 for v in spectrum) / 4) < 1e-14
    print("SIGNAL-H01 independent Python oracle PASS")
