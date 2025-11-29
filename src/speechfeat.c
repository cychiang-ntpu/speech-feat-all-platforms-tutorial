#include "speechfeat/speechfeat.h"
#include <math.h>

float sf_rms_energy(const float* samples, size_t num_samples)
{
    if (!samples || num_samples == 0) {
        return 0.0f;
    }

    double acc = 0.0;
    for (size_t i = 0; i < num_samples; ++i) {
        double v = samples[i];
        acc += v * v;
    }

    double mean = acc / (double)num_samples;
    return (float)sqrt(mean);
}
