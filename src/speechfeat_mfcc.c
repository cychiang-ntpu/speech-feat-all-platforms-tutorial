#include "speechfeat/speechfeat.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

struct sf_fbank {
    int sample_rate;
    int fft_size;
    int num_bins;
    int num_mel_filters;
    float fmin;
    float fmax;
    float* filters; /* [num_mel_filters][num_bins] */
};

struct sf_mfcc {
    sf_fbank_t* fbank;
    int num_mfcc;
    float* dct_matrix; /* [num_mfcc][num_mel_filters] */
};

static float hz_to_mel(float hz) {
    return 2595.0f * log10f(1.0f + hz / 700.0f);
}

static float mel_to_hz(float mel) {
    return 700.0f * (powf(10.0f, mel / 2595.0f) - 1.0f);
}

static float* fb_coeff(sf_fbank_t* h, int f, int b) {
    return &h->filters[f * h->num_bins + b];
}

sf_fbank_t* sf_fbank_create(int sample_rate,
                            int fft_size,
                            int num_mel_filters,
                            float fmin,
                            float fmax)
{
    if (sample_rate <= 0 || fft_size <= 0 || num_mel_filters <= 0) {
        return NULL;
    }
    sf_fbank_t* h = (sf_fbank_t*)calloc(1, sizeof(sf_fbank_t));
    if (!h) return NULL;

    h->sample_rate = sample_rate;
    h->fft_size = fft_size;
    h->num_bins = fft_size / 2 + 1;
    h->num_mel_filters = num_mel_filters;
    h->fmin = fmin;
    h->fmax = (fmax > 0.0f) ? fmax : (sample_rate * 0.5f);

    size_t total = (size_t)num_mel_filters * (size_t)h->num_bins;
    h->filters = (float*)calloc(total, sizeof(float));
    if (!h->filters) {
        free(h);
        return NULL;
    }

    float mel_min = hz_to_mel(h->fmin);
    float mel_max = hz_to_mel(h->fmax);
    float mel_step = (mel_max - mel_min) / (num_mel_filters + 1);

    float* mel_points = (float*)malloc((size_t)(num_mel_filters + 2) * sizeof(float));
    float* hz_points  = (float*)malloc((size_t)(num_mel_filters + 2) * sizeof(float));
    int*   bin_points = (int*)   malloc((size_t)(num_mel_filters + 2) * sizeof(int));
    if (!mel_points || !hz_points || !bin_points) {
        free(mel_points);
        free(hz_points);
        free(bin_points);
        sf_fbank_destroy(h);
        return NULL;
    }

    for (int i = 0; i < num_mel_filters + 2; ++i) {
        mel_points[i] = mel_min + mel_step * i;
        hz_points[i]  = mel_to_hz(mel_points[i]);
        float bin = (hz_points[i] / (float)sample_rate) * (float)fft_size;
        bin_points[i] = (int)floorf(bin);
        if (bin_points[i] < 0) bin_points[i] = 0;
        if (bin_points[i] > h->num_bins - 1) bin_points[i] = h->num_bins - 1;
    }

    for (int m = 0; m < num_mel_filters; ++m) {
        int left   = bin_points[m];
        int center = bin_points[m + 1];
        int right  = bin_points[m + 2];

        for (int k = left; k < center; ++k) {
            if (center != left) {
                float w = (float)(k - left) / (float)(center - left);
                *fb_coeff(h, m, k) = w;
            }
        }
        for (int k = center; k <= right; ++k) {
            if (right != center) {
                float w = (float)(right - k) / (float)(right - center);
                if (w < 0.0f) w = 0.0f;
                *fb_coeff(h, m, k) = w;
            }
        }
    }

    free(mel_points);
    free(hz_points);
    free(bin_points);

    return h;
}

void sf_fbank_destroy(sf_fbank_t* h)
{
    if (!h) return;
    free(h->filters);
    free(h);
}

static void compute_power_spectrum(const float* frame,
                                   size_t frame_len,
                                   int fft_size,
                                   float* out_power)
{
    int num_bins = fft_size / 2 + 1;
    float* x = (float*)calloc((size_t)fft_size, sizeof(float));
    if (!x) return;

    size_t copy_len = frame_len < (size_t)fft_size ? frame_len : (size_t)fft_size;
    memcpy(x, frame, copy_len * sizeof(float));

    for (int n = 0; n < fft_size; ++n) {
        float w = 0.54f - 0.46f * cosf(2.0f * (float)M_PI * (float)n / (float)(fft_size - 1));
        x[n] *= w;
    }

    for (int k = 0; k < num_bins; ++k) {
        float real = 0.0f;
        float imag = 0.0f;
        for (int n = 0; n < fft_size; ++n) {
            float angle = 2.0f * (float)M_PI * (float)k * (float)n / (float)fft_size;
            float c = cosf(angle);
            float s = -sinf(angle);
            real += x[n] * c;
            imag += x[n] * s;
        }
        out_power[k] = real * real + imag * imag;
    }

    free(x);
}

void sf_fbank_compute(sf_fbank_t* h,
                      const float* frame,
                      size_t frame_len,
                      float* out_energies)
{
    if (!h || !frame || !out_energies) return;

    float* power = (float*)calloc((size_t)h->num_bins, sizeof(float));
    if (!power) return;

    compute_power_spectrum(frame, frame_len, h->fft_size, power);

    for (int m = 0; m < h->num_mel_filters; ++m) {
        double acc = 0.0;
        for (int k = 0; k < h->num_bins; ++k) {
            float w = h->filters[m * h->num_bins + k];
            if (w > 0.0f) {
                acc += (double)w * (double)power[k];
            }
        }
        float e = (float)acc;
        if (e < 1e-10f) e = 1e-10f;
        out_energies[m] = logf(e);
    }

    free(power);
}

/* ===== MFCC ===== */

sf_mfcc_t* sf_mfcc_create(int sample_rate,
                          int fft_size,
                          int num_mel_filters,
                          int num_mfcc,
                          float fmin,
                          float fmax)
{
    if (num_mfcc <= 0 || num_mfcc > num_mel_filters) {
        return NULL;
    }

    sf_mfcc_t* h = (sf_mfcc_t*)calloc(1, sizeof(sf_mfcc_t));
    if (!h) return NULL;

    h->fbank = sf_fbank_create(sample_rate, fft_size, num_mel_filters, fmin, fmax);
    if (!h->fbank) {
        free(h);
        return NULL;
    }

    h->num_mfcc = num_mfcc;
    h->dct_matrix = (float*)calloc((size_t)num_mfcc * (size_t)num_mel_filters, sizeof(float));
    if (!h->dct_matrix) {
        sf_mfcc_destroy(h);
        return NULL;
    }

    for (int m = 0; m < num_mfcc; ++m) {
        for (int k = 0; k < num_mel_filters; ++k) {
            float angle = (float)M_PI / (float)num_mel_filters * ((float)k + 0.5f) * (float)m;
            h->dct_matrix[m * num_mel_filters + k] = cosf(angle);
        }
    }

    return h;
}

void sf_mfcc_destroy(sf_mfcc_t* h)
{
    if (!h) return;
    if (h->fbank) {
        sf_fbank_destroy(h->fbank);
    }
    free(h->dct_matrix);
    free(h);
}

void sf_mfcc_compute(sf_mfcc_t* h,
                     const float* frame,
                     size_t frame_len,
                     float* out_mfcc)
{
    if (!h || !frame || !out_mfcc) return;

    int M = h->num_mfcc;
    int F = h->fbank->num_mel_filters;

    float* mel = (float*)calloc((size_t)F, sizeof(float));
    if (!mel) return;

    sf_fbank_compute(h->fbank, frame, frame_len, mel);

    for (int m = 0; m < M; ++m) {
        double acc = 0.0;
        for (int k = 0; k < F; ++k) {
            float c = h->dct_matrix[m * F + k];
            acc += (double)c * (double)mel[k];
        }
        out_mfcc[m] = (float)acc;
    }

    free(mel);
}
