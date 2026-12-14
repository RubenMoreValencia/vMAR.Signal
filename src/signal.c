#include "vmar_signal/signal.h"

#include <math.h>
#include <stdint.h>
#include <vmar_numalg/numalg.h>

static int add_overflow(size_t a, size_t b, size_t *out)
{
    if (a > SIZE_MAX - b) return 1;
    *out = a + b;
    return 0;
}

static int mul_overflow(size_t a, size_t b, size_t *out)
{
    if (a != 0U && b > SIZE_MAX / a) return 1;
    *out = a * b;
    return 0;
}

static int finite_array(const double *x, size_t n)
{
    if (x == NULL) return 0;
    for (size_t i = 0U; i < n; ++i) if (!isfinite(x[i])) return 0;
    return 1;
}

static int byte_range(const void *p, size_t count, size_t elem, uintptr_t *lo, uintptr_t *hi)
{
    size_t bytes;
    if (p == NULL || mul_overflow(count, elem, &bytes)) return 0;
    uintptr_t start = (uintptr_t)p;
    if (bytes > UINTPTR_MAX - start) return 0;
    *lo = start;
    *hi = start + bytes;
    return 1;
}

static int ranges_overlap(const void *a, size_t an, const void *b, size_t bn)
{
    uintptr_t alo, ahi, blo, bhi;
    if (an == 0U || bn == 0U) return 0;
    if (!byte_range(a, an, sizeof(double), &alo, &ahi) ||
        !byte_range(b, bn, sizeof(double), &blo, &bhi)) return 1;
    return alo < bhi && blo < ahi;
}

static vmar_signal_status exact_dot(const double *x, const double *y, size_t n, double *out)
{
    if (n > SIZE_MAX / sizeof(double)) return VMAR_SIGNAL_ERR_DIMENSION;
    vmar_na_vec vx = {x, n, 1U, n};
    vmar_na_vec vy = {y, n, 1U, n};
    vmar_na_status status = vmar_na_dot(vx, vy, out);
    return vmar_signal_error_map((int)status);
}

const char *vmar_signal_status_string(vmar_signal_status status)
{
    switch (status) {
    case VMAR_SIGNAL_OK: return "success";
    case VMAR_SIGNAL_ERR_ARGUMENT: return "invalid argument";
    case VMAR_SIGNAL_ERR_DIMENSION: return "invalid or overflowing dimension";
    case VMAR_SIGNAL_ERR_CAPACITY: return "insufficient output capacity";
    case VMAR_SIGNAL_ERR_WORKSPACE: return "insufficient or overlapping workspace";
    case VMAR_SIGNAL_ERR_NONFINITE: return "non-finite input or result";
    case VMAR_SIGNAL_ERR_NUMALG: return "NumAlg operation failed";
    case VMAR_SIGNAL_ERR_UNSUPPORTED: return "unsupported transform or option";
    default: return "unknown signal status";
    }
}

vmar_signal_status vmar_signal_error_map(int numalg_status)
{
    if (numalg_status == (int)VMAR_NA_OK) return VMAR_SIGNAL_OK;
    if (numalg_status == (int)VMAR_NA_ERR_NONFINITE) return VMAR_SIGNAL_ERR_NONFINITE;
    if (numalg_status == (int)VMAR_NA_ERR_DIMENSION) return VMAR_SIGNAL_ERR_DIMENSION;
    if (numalg_status == (int)VMAR_NA_ERR_CAPACITY || numalg_status == (int)VMAR_NA_ERR_WORKSPACE)
        return VMAR_SIGNAL_ERR_WORKSPACE;
    if (numalg_status == (int)VMAR_NA_ERR_ARGUMENT) return VMAR_SIGNAL_ERR_ARGUMENT;
    return VMAR_SIGNAL_ERR_NUMALG;
}

vmar_signal_status vmar_signal_ring_init(vmar_signal_ring *ring, double *storage, size_t capacity)
{
    if (ring == NULL || storage == NULL) return VMAR_SIGNAL_ERR_ARGUMENT;
    if (capacity == 0U || capacity > SIZE_MAX / sizeof(double)) return VMAR_SIGNAL_ERR_DIMENSION;
    ring->storage = storage;
    ring->capacity = capacity;
    ring->count = 0U;
    ring->next = 0U;
    return VMAR_SIGNAL_OK;
}

vmar_signal_status vmar_signal_ring_push(vmar_signal_ring *ring, double sample)
{
    if (ring == NULL || ring->storage == NULL || ring->capacity == 0U || ring->next >= ring->capacity ||
        ring->count > ring->capacity) return VMAR_SIGNAL_ERR_ARGUMENT;
    if (!isfinite(sample)) return VMAR_SIGNAL_ERR_NONFINITE;
    ring->storage[ring->next] = sample;
    ring->next = (ring->next + 1U) % ring->capacity;
    if (ring->count < ring->capacity) ++ring->count;
    return VMAR_SIGNAL_OK;
}

vmar_signal_status vmar_signal_ring_read_latest(const vmar_signal_ring *ring, size_t count,
                                                double *output, size_t output_capacity)
{
    if (ring == NULL || ring->storage == NULL || output == NULL || ring->capacity == 0U ||
        ring->count > ring->capacity || ring->next >= ring->capacity) return VMAR_SIGNAL_ERR_ARGUMENT;
    if (count > ring->count || count == 0U) return VMAR_SIGNAL_ERR_DIMENSION;
    if (output_capacity < count) return VMAR_SIGNAL_ERR_CAPACITY;
    if (ranges_overlap(ring->storage, ring->capacity, output, count)) return VMAR_SIGNAL_ERR_ARGUMENT;
    const size_t start = (ring->next + ring->capacity - count) % ring->capacity;
    for (size_t i = 0U; i < count; ++i) output[i] = ring->storage[(start + i) % ring->capacity];
    return VMAR_SIGNAL_OK;
}

size_t vmar_signal_convolve_workspace_required(size_t signal_length, size_t kernel_length)
{
    if (signal_length == 0U || kernel_length == 0U) return 0U;
    size_t out, scratch, total;
    if (add_overflow(signal_length, kernel_length, &out) || out == 0U) return 0U;
    --out;
    if (mul_overflow(2U, signal_length < kernel_length ? signal_length : kernel_length, &scratch) ||
        add_overflow(out, scratch, &total) || total > SIZE_MAX / sizeof(double)) return 0U;
    return total;
}

vmar_signal_status vmar_signal_convolve(const double *signal, size_t signal_length,
                                        const double *kernel, size_t kernel_length,
                                        double *output, size_t output_capacity,
                                        double *workspace, size_t workspace_doubles)
{
    const size_t required = vmar_signal_convolve_workspace_required(signal_length, kernel_length);
    if (required == 0U || signal == NULL || kernel == NULL || output == NULL || workspace == NULL)
        return VMAR_SIGNAL_ERR_ARGUMENT;
    const size_t output_length = signal_length + kernel_length - 1U;
    const size_t overlap = signal_length < kernel_length ? signal_length : kernel_length;
    if (output_capacity < output_length) return VMAR_SIGNAL_ERR_CAPACITY;
    if (workspace_doubles < required) return VMAR_SIGNAL_ERR_WORKSPACE;
    if (!finite_array(signal, signal_length) || !finite_array(kernel, kernel_length))
        return VMAR_SIGNAL_ERR_NONFINITE;
    if (ranges_overlap(workspace, required, signal, signal_length) ||
        ranges_overlap(workspace, required, kernel, kernel_length) ||
        ranges_overlap(workspace, required, output, output_length)) return VMAR_SIGNAL_ERR_WORKSPACE;
    double *staged = workspace;
    double *left = staged + output_length;
    double *right = left + overlap;
    for (size_t k = 0U; k < output_length; ++k) {
        const size_t begin = k >= kernel_length ? k - kernel_length + 1U : 0U;
        const size_t end = k < signal_length ? k : signal_length - 1U;
        const size_t n = end - begin + 1U;
        for (size_t j = 0U; j < n; ++j) {
            left[j] = signal[begin + j];
            right[j] = kernel[k - begin - j];
        }
        vmar_signal_status st = exact_dot(left, right, n, &staged[k]);
        if (st != VMAR_SIGNAL_OK) return st;
        if (!isfinite(staged[k])) return VMAR_SIGNAL_ERR_NONFINITE;
    }
    for (size_t k = 0U; k < output_length; ++k) output[k] = staged[k];
    return VMAR_SIGNAL_OK;
}

size_t vmar_signal_fir_workspace_required(size_t signal_length, size_t coefficient_count)
{
    if (signal_length == 0U || coefficient_count == 0U) return 0U;
    size_t twice, total;
    if (mul_overflow(2U, coefficient_count, &twice) || add_overflow(signal_length, twice, &total) ||
        total > SIZE_MAX / sizeof(double)) return 0U;
    return total;
}

vmar_signal_status vmar_signal_fir(const double *signal, size_t signal_length,
                                   const double *coefficients, size_t coefficient_count,
                                   double *output, size_t output_capacity,
                                   double *workspace, size_t workspace_doubles)
{
    const size_t required = vmar_signal_fir_workspace_required(signal_length, coefficient_count);
    if (required == 0U || signal == NULL || coefficients == NULL || output == NULL || workspace == NULL)
        return VMAR_SIGNAL_ERR_ARGUMENT;
    if (output_capacity < signal_length) return VMAR_SIGNAL_ERR_CAPACITY;
    if (workspace_doubles < required) return VMAR_SIGNAL_ERR_WORKSPACE;
    if (!finite_array(signal, signal_length) || !finite_array(coefficients, coefficient_count))
        return VMAR_SIGNAL_ERR_NONFINITE;
    if (ranges_overlap(workspace, required, signal, signal_length) ||
        ranges_overlap(workspace, required, coefficients, coefficient_count) ||
        ranges_overlap(workspace, required, output, signal_length)) return VMAR_SIGNAL_ERR_WORKSPACE;
    double *staged = workspace;
    double *xv = staged + signal_length;
    double *bv = xv + coefficient_count;
    for (size_t k = 0U; k < signal_length; ++k) {
        for (size_t j = 0U; j < coefficient_count; ++j) {
            bv[j] = coefficients[j];
            xv[j] = k >= j ? signal[k - j] : 0.0;
        }
        vmar_signal_status st = exact_dot(xv, bv, coefficient_count, &staged[k]);
        if (st != VMAR_SIGNAL_OK) return st;
        if (!isfinite(staged[k])) return VMAR_SIGNAL_ERR_NONFINITE;
    }
    for (size_t k = 0U; k < signal_length; ++k) output[k] = staged[k];
    return VMAR_SIGNAL_OK;
}

static int power_of_two(size_t n)
{
    return n != 0U && (n & (n - 1U)) == 0U;
}

size_t vmar_signal_fft_workspace_required(size_t n)
{
    size_t total;
    if (!power_of_two(n) || mul_overflow(2U, n, &total) || total > SIZE_MAX / sizeof(double)) return 0U;
    return total;
}

static vmar_signal_status complex_product(double ar, double ai, double br, double bi,
                                         double *real, double *imag)
{
    const double x[2] = {ar, ai};
    const double yr[2] = {br, -bi};
    const double yi[2] = {bi, br};
    vmar_signal_status st = exact_dot(x, yr, 2U, real);
    if (st != VMAR_SIGNAL_OK) return st;
    st = exact_dot(x, yi, 2U, imag);
    if (st != VMAR_SIGNAL_OK) return st;
    if (!isfinite(*real) || !isfinite(*imag)) return VMAR_SIGNAL_ERR_NONFINITE;
    return VMAR_SIGNAL_OK;
}

vmar_signal_status vmar_signal_fft(const double *input_real, const double *input_imag, size_t n,
                                   vmar_signal_fft_direction direction, vmar_signal_fft_scaling scaling,
                                   double *output_real, double *output_imag, size_t output_capacity,
                                   double *workspace, size_t workspace_doubles)
{
    const size_t required = vmar_signal_fft_workspace_required(n);
    if (required == 0U || input_real == NULL || input_imag == NULL || output_real == NULL ||
        output_imag == NULL || workspace == NULL) return VMAR_SIGNAL_ERR_ARGUMENT;
    if (direction != VMAR_SIGNAL_FFT_FORWARD && direction != VMAR_SIGNAL_FFT_INVERSE)
        return VMAR_SIGNAL_ERR_UNSUPPORTED;
    if (scaling != VMAR_SIGNAL_FFT_SCALE_NONE && scaling != VMAR_SIGNAL_FFT_SCALE_INVERSE_N &&
        scaling != VMAR_SIGNAL_FFT_SCALE_UNITARY) return VMAR_SIGNAL_ERR_UNSUPPORTED;
    if (output_capacity < n) return VMAR_SIGNAL_ERR_CAPACITY;
    if (workspace_doubles < required) return VMAR_SIGNAL_ERR_WORKSPACE;
    if (!finite_array(input_real, n) || !finite_array(input_imag, n)) return VMAR_SIGNAL_ERR_NONFINITE;
    if (ranges_overlap(output_real, n, output_imag, n)) return VMAR_SIGNAL_ERR_ARGUMENT;
    if (ranges_overlap(workspace, required, input_real, n) ||
        ranges_overlap(workspace, required, input_imag, n) ||
        ranges_overlap(workspace, required, output_real, n) ||
        ranges_overlap(workspace, required, output_imag, n)) return VMAR_SIGNAL_ERR_WORKSPACE;
    double *re = workspace;
    double *im = workspace + n;
    for (size_t i = 0U; i < n; ++i) { re[i] = input_real[i]; im[i] = input_imag[i]; }

    for (size_t i = 1U, j = 0U; i < n; ++i) {
        size_t bit = n >> 1U;
        while ((j & bit) != 0U) { j ^= bit; bit >>= 1U; }
        j ^= bit;
        if (i < j) {
            const double tr = re[i]; re[i] = re[j]; re[j] = tr;
            const double ti = im[i]; im[i] = im[j]; im[j] = ti;
        }
    }

    const double sign = (double)direction;
    for (size_t len = 2U; len <= n;) {
        const double angle = sign * (2.0 * acos(-1.0) / (double)len);
        const double root_re = cos(angle), root_im = sin(angle);
        const size_t half = len / 2U;
        for (size_t base = 0U; base < n; base += len) {
            double wr = 1.0, wi = 0.0;
            for (size_t j = 0U; j < half; ++j) {
                const size_t a = base + j, b = a + half;
                double tr, ti;
                vmar_signal_status st = complex_product(re[b], im[b], wr, wi, &tr, &ti);
                if (st != VMAR_SIGNAL_OK) return st;
                const double ar = re[a], ai = im[a];
                re[a] = ar + tr; im[a] = ai + ti;
                re[b] = ar - tr; im[b] = ai - ti;
                if (!isfinite(re[a]) || !isfinite(im[a]) || !isfinite(re[b]) || !isfinite(im[b]))
                    return VMAR_SIGNAL_ERR_NONFINITE;
                if (j + 1U < half) {
                    double next_wr, next_wi;
                    st = complex_product(wr, wi, root_re, root_im, &next_wr, &next_wi);
                    if (st != VMAR_SIGNAL_OK) return st;
                    wr = next_wr; wi = next_wi;
                }
            }
        }
        if (len == n) break;
        if (len > SIZE_MAX / 2U) return VMAR_SIGNAL_ERR_DIMENSION;
        len *= 2U;
    }

    double factor = 1.0;
    if (scaling == VMAR_SIGNAL_FFT_SCALE_UNITARY) factor = 1.0 / sqrt((double)n);
    else if (scaling == VMAR_SIGNAL_FFT_SCALE_INVERSE_N && direction == VMAR_SIGNAL_FFT_INVERSE)
        factor = 1.0 / (double)n;
    for (size_t i = 0U; i < n; ++i) {
        re[i] *= factor; im[i] *= factor;
        if (!isfinite(re[i]) || !isfinite(im[i])) return VMAR_SIGNAL_ERR_NONFINITE;
    }
    for (size_t i = 0U; i < n; ++i) { output_real[i] = re[i]; output_imag[i] = im[i]; }
    return VMAR_SIGNAL_OK;
}

vmar_signal_status vmar_signal_frequency_bin(double sample_interval, size_t transform_length,
                                             size_t bin, double *frequency)
{
    if (frequency == NULL || !isfinite(sample_interval) || sample_interval <= 0.0)
        return VMAR_SIGNAL_ERR_ARGUMENT;
    if (transform_length == 0U || bin >= transform_length) return VMAR_SIGNAL_ERR_DIMENSION;
    const double denominator = (double)transform_length * sample_interval;
    if (!isfinite(denominator) || denominator <= 0.0) return VMAR_SIGNAL_ERR_NONFINITE;
    const double value = (double)bin / denominator;
    if (!isfinite(value)) return VMAR_SIGNAL_ERR_NONFINITE;
    *frequency = value;
    return VMAR_SIGNAL_OK;
}
