#ifndef VMAR_SIGNAL_H
#define VMAR_SIGNAL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define VMAR_SIGNAL_API_VERSION_MAJOR 0
#define VMAR_SIGNAL_API_VERSION_MINOR 1
#define VMAR_SIGNAL_API_VERSION_PATCH 0

typedef enum vmar_signal_status {
    VMAR_SIGNAL_OK = 0,
    VMAR_SIGNAL_ERR_ARGUMENT = 1,
    VMAR_SIGNAL_ERR_DIMENSION = 2,
    VMAR_SIGNAL_ERR_CAPACITY = 3,
    VMAR_SIGNAL_ERR_WORKSPACE = 4,
    VMAR_SIGNAL_ERR_NONFINITE = 5,
    VMAR_SIGNAL_ERR_NUMALG = 6,
    VMAR_SIGNAL_ERR_UNSUPPORTED = 7
} vmar_signal_status;

typedef struct vmar_signal_ring {
    double *storage;
    size_t capacity;
    size_t count;
    size_t next;
} vmar_signal_ring;

typedef enum vmar_signal_fft_direction {
    VMAR_SIGNAL_FFT_FORWARD = -1,
    VMAR_SIGNAL_FFT_INVERSE = 1
} vmar_signal_fft_direction;

typedef enum vmar_signal_fft_scaling {
    VMAR_SIGNAL_FFT_SCALE_NONE = 0,
    VMAR_SIGNAL_FFT_SCALE_INVERSE_N = 1,
    VMAR_SIGNAL_FFT_SCALE_UNITARY = 2
} vmar_signal_fft_scaling;

const char *vmar_signal_status_string(vmar_signal_status status);
vmar_signal_status vmar_signal_error_map(int numalg_status);

/* Ring storage is supplied by the caller. Push overwrites the oldest item
 * when full. read_latest copies count points in chronological order. */
vmar_signal_status vmar_signal_ring_init(vmar_signal_ring *ring,
                                          double *storage,
                                          size_t capacity);
vmar_signal_status vmar_signal_ring_push(vmar_signal_ring *ring, double sample);
vmar_signal_status vmar_signal_ring_read_latest(const vmar_signal_ring *ring,
                                                 size_t count,
                                                 double *output,
                                                 size_t output_capacity);

/* Full linear convolution: output length is signal_length + kernel_length - 1.
 * Workspace requirement is reported in doubles. Uses NumAlg's exact dot
 * reduction for each output sample. Output is committed only on success. */
size_t vmar_signal_convolve_workspace_required(size_t signal_length,
                                               size_t kernel_length);
vmar_signal_status vmar_signal_convolve(const double *signal,
                                         size_t signal_length,
                                         const double *kernel,
                                         size_t kernel_length,
                                         double *output,
                                         size_t output_capacity,
                                         double *workspace,
                                         size_t workspace_doubles);

/* Causal FIR with zero initial history. Coefficients are ordered b[0..m-1],
 * y[k] = sum_j b[j] x[k-j]. Output length equals signal_length. */
size_t vmar_signal_fir_workspace_required(size_t signal_length,
                                           size_t coefficient_count);
vmar_signal_status vmar_signal_fir(const double *signal,
                                    size_t signal_length,
                                    const double *coefficients,
                                    size_t coefficient_count,
                                    double *output,
                                    size_t output_capacity,
                                    double *workspace,
                                    size_t workspace_doubles);

/* Split-complex radix-2 FFT. n must be a power of two. Forward uses exp(-i2πkn/N);
 * inverse uses exp(+i2πkn/N). Scaling is explicit. For inverse_n, inverse
 * results are divided by n; for unitary, both directions use 1/sqrt(n).
 * Real and imaginary output arrays are unchanged on failure. */
size_t vmar_signal_fft_workspace_required(size_t n);
vmar_signal_status vmar_signal_fft(const double *input_real,
                                    const double *input_imag,
                                    size_t n,
                                    vmar_signal_fft_direction direction,
                                    vmar_signal_fft_scaling scaling,
                                    double *output_real,
                                    double *output_imag,
                                    size_t output_capacity,
                                    double *workspace,
                                    size_t workspace_doubles);

/* Frequency of bin k, in reciprocal units of the caller's sample_interval. */
vmar_signal_status vmar_signal_frequency_bin(double sample_interval,
                                              size_t transform_length,
                                              size_t bin,
                                              double *frequency);

#ifdef __cplusplus
}
#endif
#endif
