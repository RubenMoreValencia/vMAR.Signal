#include "vmar_signal/signal.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static int failures = 0;

static void require_true(int condition, const char *name)
{
    if (!condition) { fprintf(stderr, "FAIL: %s\n", name); ++failures; }
}

static int near(double a, double b, double tol)
{
    return fabs(a - b) <= tol * (1.0 + fabs(b));
}

static void test_ring(void)
{
    double storage[3] = {0.0, 0.0, 0.0}, out[3] = {-9.0, -9.0, -9.0};
    vmar_signal_ring ring;
    require_true(vmar_signal_ring_init(&ring, storage, 3U) == VMAR_SIGNAL_OK, "ring init");
    for (size_t i = 1U; i <= 4U; ++i)
        require_true(vmar_signal_ring_push(&ring, (double)i) == VMAR_SIGNAL_OK, "ring push");
    require_true(vmar_signal_ring_read_latest(&ring, 3U, out, 3U) == VMAR_SIGNAL_OK, "ring read latest");
    require_true(out[0] == 2.0 && out[1] == 3.0 && out[2] == 4.0, "ring chronological wrap");
    require_true(vmar_signal_ring_push(&ring, NAN) == VMAR_SIGNAL_ERR_NONFINITE, "ring rejects NaN");
}

static void test_convolution_and_fir(void)
{
    const double x[3] = {1.0, 2.0, 3.0}, h[2] = {1.0, -1.0};
    double conv[4] = {-7.0, -7.0, -7.0, -7.0};
    size_t wn = vmar_signal_convolve_workspace_required(3U, 2U);
    double *work = calloc(wn, sizeof(double));
    require_true(work != NULL, "test workspace allocation");
    if (work != NULL) {
        require_true(vmar_signal_convolve(x, 3U, h, 2U, conv, 4U, work, wn) == VMAR_SIGNAL_OK,
                     "convolution status");
        require_true(near(conv[0], 1.0, 1e-14) && near(conv[1], 1.0, 1e-14) &&
                     near(conv[2], 1.0, 1e-14) && near(conv[3], -3.0, 1e-14), "full convolution oracle");
        conv[0] = 42.0;
        require_true(vmar_signal_convolve(x, 3U, h, 2U, conv, 4U, work, wn - 1U) ==
                     VMAR_SIGNAL_ERR_WORKSPACE, "convolution workspace error");
        require_true(conv[0] == 42.0, "convolution output atomic on error");
        free(work);
    }

    const double b[2] = {0.5, 0.5};
    double filtered[3] = {-1.0, -1.0, -1.0};
    wn = vmar_signal_fir_workspace_required(3U, 2U);
    work = calloc(wn, sizeof(double));
    require_true(work != NULL, "FIR test workspace allocation");
    if (work != NULL) {
        require_true(vmar_signal_fir(x, 3U, b, 2U, filtered, 3U, work, wn) == VMAR_SIGNAL_OK,
                     "FIR status");
        require_true(near(filtered[0], 0.5, 1e-14) && near(filtered[1], 1.5, 1e-14) &&
                     near(filtered[2], 2.5, 1e-14), "FIR zero-history oracle");
        free(work);
    }
}

static void test_fft_and_bins(void)
{
    const double xr[4] = {1.0, 0.0, -1.0, 0.0};
    const double xi[4] = {0.0, 0.0, 0.0, 0.0};
    double fr[4] = {-3.0, -3.0, -3.0, -3.0}, fi[4] = {-3.0, -3.0, -3.0, -3.0};
    size_t wn = vmar_signal_fft_workspace_required(4U);
    double work[8] = {0.0};
    require_true(vmar_signal_fft(xr, xi, 4U, VMAR_SIGNAL_FFT_FORWARD,
                                 VMAR_SIGNAL_FFT_SCALE_NONE, fr, fi, 4U, work, wn) == VMAR_SIGNAL_OK,
                 "forward FFT status");
    require_true(near(fr[1], 2.0, 1e-14) && near(fr[3], 2.0, 1e-14) &&
                 near(fr[0], 0.0, 1e-14) && near(fr[2], 0.0, 1e-14), "FFT known bins");
    require_true(near(fi[1], 0.0, 1e-14) && near(fi[3], 0.0, 1e-14), "FFT imaginary bins");
    double input_energy = 0.0, spectrum_energy = 0.0;
    for (size_t i = 0U; i < 4U; ++i) {
        input_energy += xr[i] * xr[i];
        spectrum_energy += fr[i] * fr[i] + fi[i] * fi[i];
    }
    require_true(near(input_energy, spectrum_energy / 4.0, 1e-14), "Parseval identity for unscaled forward FFT");

    const double impulse[4] = {1.0, 0.0, 0.0, 0.0};
    const double zeros[4] = {0.0, 0.0, 0.0, 0.0};
    require_true(vmar_signal_fft(impulse, zeros, 4U, VMAR_SIGNAL_FFT_FORWARD,
                                 VMAR_SIGNAL_FFT_SCALE_NONE, fr, fi, 4U, work, wn) == VMAR_SIGNAL_OK,
                 "impulse FFT status");
    for (size_t i = 0U; i < 4U; ++i) require_true(near(fr[i], 1.0, 1e-14) && near(fi[i], 0.0, 1e-14),
                                                   "impulse has flat spectrum");

    const double sinusoid[4] = {0.0, 1.0, 0.0, -1.0};
    require_true(vmar_signal_fft(sinusoid, zeros, 4U, VMAR_SIGNAL_FFT_FORWARD,
                                 VMAR_SIGNAL_FFT_SCALE_NONE, fr, fi, 4U, work, wn) == VMAR_SIGNAL_OK,
                 "sinusoid FFT status");
    require_true(near(fr[1], 0.0, 1e-14) && near(fi[1], -2.0, 1e-14) &&
                 near(fr[3], 0.0, 1e-14) && near(fi[3], 2.0, 1e-14), "sinusoid spectral bins");

    require_true(vmar_signal_fft(xr, xi, 4U, VMAR_SIGNAL_FFT_FORWARD,
                                 VMAR_SIGNAL_FFT_SCALE_NONE, fr, fi, 4U, work, wn) == VMAR_SIGNAL_OK,
                 "restore FFT input for roundtrip");
    require_true(vmar_signal_fft(fr, fi, 4U, VMAR_SIGNAL_FFT_INVERSE,
                                 VMAR_SIGNAL_FFT_SCALE_INVERSE_N, fr, fi, 4U, work, wn) == VMAR_SIGNAL_OK,
                 "in-place inverse FFT status");
    for (size_t i = 0U; i < 4U; ++i) require_true(near(fr[i], xr[i], 1e-14) && near(fi[i], 0.0, 1e-14),
                                                   "FFT round trip");
    double freq = -1.0;
    require_true(vmar_signal_frequency_bin(0.5, 4U, 1U, &freq) == VMAR_SIGNAL_OK &&
                 near(freq, 0.5, 1e-15), "frequency bin units");
    fr[0] = 77.0;
    require_true(vmar_signal_fft(xr, xi, 3U, VMAR_SIGNAL_FFT_FORWARD,
                                 VMAR_SIGNAL_FFT_SCALE_NONE, fr, fi, 4U, work, wn) ==
                 VMAR_SIGNAL_ERR_ARGUMENT, "FFT rejects non power-of-two length");
    require_true(fr[0] == 77.0, "FFT output atomic on invalid length");
}

int main(void)
{
    test_ring();
    test_convolution_and_fir();
    test_fft_and_bins();
    if (failures != 0) return EXIT_FAILURE;
    puts("Signal-H01 native contract PASS");
    return EXIT_SUCCESS;
}
