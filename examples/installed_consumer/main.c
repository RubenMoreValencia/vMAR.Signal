#include <vmar_signal/signal.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const double x[3] = {1.0, 2.0, 3.0};
    const double h[2] = {1.0, -1.0};
    double y[4] = {0.0, 0.0, 0.0, 0.0};
    const size_t needed = vmar_signal_convolve_workspace_required(3U, 2U);
    double *workspace = calloc(needed, sizeof(double));
    if (workspace == NULL) return EXIT_FAILURE;
    const vmar_signal_status status = vmar_signal_convolve(x, 3U, h, 2U, y, 4U, workspace, needed);
    free(workspace);
    if (status != VMAR_SIGNAL_OK || fabs(y[0] - 1.0) > 1e-14 || fabs(y[3] + 3.0) > 1e-14)
        return EXIT_FAILURE;
    puts("installed Signal consumer PASS; convolution=[1, 1, 1, -3]");
    return EXIT_SUCCESS;
}
