#include <stdio.h>
#include <math.h>
#include "speechfeat/speechfeat.h"

int main(void)
{
    const int sample_rate = 16000;
    const float freq = 440.0f;
    const int num_samples = 160;
    float samples[num_samples];

    for (int n = 0; n < num_samples; ++n) {
        float t = (float)n / (float)sample_rate;
        samples[n] = 0.5f * sinf(2.0f * (float)M_PI * freq * t);
    }

    float energy = sf_rms_energy(samples, num_samples);
    printf("RMS energy = %f\n", energy);

    /* 簡單示範 pitch handle (autocorrelation-based) */
    sf_pitch_t* pitch = sf_pitch_create(sample_rate, 60.0f, 400.0f);
    if (pitch) {
        float f0 = sf_pitch_compute(pitch, samples, num_samples);
        printf("Estimated F0 = %f Hz\n", f0);
        sf_pitch_destroy(pitch);
    }

    return 0;
}
