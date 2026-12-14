# Oráculo R independiente: usa R base y no carga ni invoca vMAR.Signal.
cat("SIGNAL-H01 independent R oracle\n")

x <- c(1, 2, 3)
h <- c(1, -1)
conv <- numeric(length(x) + length(h) - 1L)
for (k in seq_along(conv)) {
  for (j in seq_along(h)) {
    ix <- k - j + 1L
    if (ix >= 1L && ix <= length(x)) conv[k] <- conv[k] + x[ix] * h[j]
  }
}
stopifnot(isTRUE(all.equal(conv, c(1, 1, 1, -3), tolerance = 1e-14)))

b <- c(0.5, 0.5)
fir <- numeric(length(x))
for (k in seq_along(x)) {
  for (j in seq_along(b)) {
    ix <- k - j + 1L
    if (ix >= 1L) fir[k] <- fir[k] + b[j] * x[ix]
  }
}
stopifnot(isTRUE(all.equal(fir, c(0.5, 1.5, 2.5), tolerance = 1e-14)))

fft_reference <- fft(c(1, 0, -1, 0))
stopifnot(max(Mod(fft_reference - c(0, 2, 0, 2))) < 1e-14)
inverse_reference <- fft(fft_reference, inverse = TRUE) / 4
stopifnot(max(Mod(inverse_reference - c(1, 0, -1, 0))) < 1e-14)
impulse_spectrum <- fft(c(1, 0, 0, 0))
stopifnot(max(Mod(impulse_spectrum - c(1, 1, 1, 1))) < 1e-14)
sinusoid_spectrum <- fft(c(0, 1, 0, -1))
stopifnot(max(Mod(sinusoid_spectrum - c(0, -2i, 0, 2i))) < 1e-14)
stopifnot(abs(sum(Mod(c(1, 0, -1, 0))^2) - sum(Mod(fft_reference)^2) / 4) < 1e-14)

sample_interval <- 0.5
frequency_bin_1 <- 1 / (4 * sample_interval)
stopifnot(identical(frequency_bin_1, 0.5))
cat("convolution=[1, 1, 1, -3], FIR=[0.5, 1.5, 2.5]\n")
cat("FFT known bins, impulse, sinusoid, Parseval and inverse round trip PASS\n")
cat("frequency bin 1=0.5 cycles per declared time unit\n")
cat("SIGNAL-H01 independent R oracle PASS\n")
