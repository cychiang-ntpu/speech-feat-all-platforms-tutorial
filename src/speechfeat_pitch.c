#include "speechfeat/speechfeat.h"
#include <stdlib.h>
#include <math.h>

struct sf_pitch {
    int   sample_rate;
    float fmin;
    float fmax;
    int   min_lag;
    int   max_lag;
};

sf_pitch_t* sf_pitch_create(int sample_rate,
                            float fmin,
                            float fmax)
{
    if (sample_rate <= 0 || fmin <= 0.0f || fmax <= fmin) {
        return NULL;
    }

    sf_pitch_t* h = (sf_pitch_t*)calloc(1, sizeof(sf_pitch_t));
    if (!h) return NULL;

    h->sample_rate = sample_rate;
    h->fmin = fmin;
    h->fmax = fmax;

    h->min_lag = (int)floorf((float)sample_rate / fmax);
    h->max_lag = (int)floorf((float)sample_rate / fmin);
    if (h->min_lag < 1) h->min_lag = 1;

    return h;
}

void sf_pitch_destroy(sf_pitch_t* h)
{
    if (!h) return;
    free(h);
}

float sf_pitch_compute(sf_pitch_t* h,
                       const float* frame,
                       size_t frame_len)
{
    if (!h || !frame || frame_len == 0) return 0.0f;

    int N = (int)frame_len;
    if (h->max_lag >= N) {
        h->max_lag = N - 1;
        if (h->max_lag <= h->min_lag) return 0.0f;
    }

    double energy = 0.0;
    for (int n = 0; n < N; ++n) {
        double v = frame[n];
        energy += v * v;
    }
    if (energy < 1e-6) {
        return 0.0f;
    }

    double best_r = 0.0;
    int best_lag = 0;

    for (int lag = h->min_lag; lag <= h->max_lag; ++lag) {
        double r = 0.0;
        int max_n = N - lag;
        for (int n = 0; n < max_n; ++n) {
            r += (double)frame[n] * (double)frame[n + lag];
        }
        if (r > best_r) {
            best_r = r;
            best_lag = lag;
        }
    }

    if (best_lag == 0 || best_r <= 0.0) {
        return 0.0f;
    }

    float f0 = (float)h->sample_rate / (float)best_lag;

    double r0 = energy;
    if (r0 <= 0.0) return 0.0f;
    double norm = best_r / r0;
    if (norm < 0.2) {
        return 0.0f;
    }

    return f0;
}

float sf_pitch_estimate_frame(const float* frame,
                              size_t frame_len,
                              int sample_rate,
                              float fmin,
                              float fmax)
{
    sf_pitch_t* h = sf_pitch_create(sample_rate, fmin, fmax);
    if (!h) return 0.0f;
    float f0 = sf_pitch_compute(h, frame, frame_len);
    sf_pitch_destroy(h);
    return f0;
}
