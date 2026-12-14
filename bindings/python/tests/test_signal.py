import math
import os
import unittest

from vmar_signal import Signal, SignalError


@unittest.skipUnless(os.environ.get("VMAR_SIGNAL_LIBRARY_PATH"), "installed native library is required")
class SignalInstalledTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.api = Signal()

    def test_convolution_and_fir(self):
        self.assertEqual(self.api.convolve([1, 2, 3], [1, -1]), [1.0, 1.0, 1.0, -3.0])
        got = self.api.fir([1, 2, 3], [0.5, 0.5])
        for a, b in zip(got, [0.5, 1.5, 2.5]): self.assertAlmostEqual(a, b, places=14)

    def test_fft_round_trip_and_bin(self):
        r, i = self.api.fft([1, 0, -1, 0])
        self.assertAlmostEqual(r[1], 2.0, places=14)
        self.assertAlmostEqual(r[3], 2.0, places=14)
        rr, ii = self.api.fft(r, i, inverse=True, scaling="inverse_n")
        for a, b in zip(rr, [1, 0, -1, 0]): self.assertAlmostEqual(a, b, places=14)
        for v in ii: self.assertAlmostEqual(v, 0.0, places=14)
        self.assertEqual(self.api.frequency_bin(0.5, 4, 1), 0.5)

    def test_fft_matches_direct_dft(self):
        n = 8
        xr = [0.125 * (j - 2) for j in range(n)]
        xi = [0.0625 * (3 - j) for j in range(n)]
        got_r, got_i = self.api.fft(xr, xi)
        for k in range(n):
            ref_r = sum(xr[j] * math.cos(2 * math.pi * k * j / n) +
                        xi[j] * math.sin(2 * math.pi * k * j / n) for j in range(n))
            ref_i = sum(xi[j] * math.cos(2 * math.pi * k * j / n) -
                        xr[j] * math.sin(2 * math.pi * k * j / n) for j in range(n))
            self.assertAlmostEqual(got_r[k], ref_r, places=12)
            self.assertAlmostEqual(got_i[k], ref_i, places=12)

    def test_ring_wrap(self):
        ring = self.api.ring(3)
        for value in [1, 2, 3, 4]: ring.push(value)
        self.assertEqual(ring.latest(3), [2.0, 3.0, 4.0])

    def test_invalid_fft(self):
        with self.assertRaises(SignalError): self.api.fft([1, 2, 3])


if __name__ == "__main__":
    unittest.main()
