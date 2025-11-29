#ifndef SPEECHFEAT_H
#define SPEECHFEAT_H

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32) || defined(_WIN64)
  #if defined(SPEECHFEAT_BUILD)
    #define SPEECHFEAT_API __declspec(dllexport)
  #else
    #define SPEECHFEAT_API __declspec(dllimport)
  #endif
#else
  #define SPEECHFEAT_API
#endif

#include <stddef.h>

/* ========= 基本 RMS energy ========= */

SPEECHFEAT_API
float sf_rms_energy(const float* samples, size_t num_samples);

/* ========= FBANK / MFCC ========= */

typedef struct sf_fbank sf_fbank_t;
typedef struct sf_mfcc  sf_mfcc_t;

SPEECHFEAT_API
sf_fbank_t* sf_fbank_create(int sample_rate,
                            int fft_size,
                            int num_mel_filters,
                            float fmin,
                            float fmax);

SPEECHFEAT_API
void sf_fbank_destroy(sf_fbank_t* h);

SPEECHFEAT_API
void sf_fbank_compute(sf_fbank_t* h,
                      const float* frame,
                      size_t frame_len,
                      float* out_energies);

SPEECHFEAT_API
sf_mfcc_t* sf_mfcc_create(int sample_rate,
                          int fft_size,
                          int num_mel_filters,
                          int num_mfcc,
                          float fmin,
                          float fmax);

SPEECHFEAT_API
void sf_mfcc_destroy(sf_mfcc_t* h);

SPEECHFEAT_API
void sf_mfcc_compute(sf_mfcc_t* h,
                     const float* frame,
                     size_t frame_len,
                     float* out_mfcc);

/* ========= Pitch ========= */

typedef struct sf_pitch sf_pitch_t;

SPEECHFEAT_API
sf_pitch_t* sf_pitch_create(int sample_rate,
                            float fmin,
                            float fmax);

SPEECHFEAT_API
void sf_pitch_destroy(sf_pitch_t* h);

SPEECHFEAT_API
float sf_pitch_compute(sf_pitch_t* h,
                       const float* frame,
                       size_t frame_len);

/* 方便給 Python / WASM 使用的一次性 pitch wrapper */
SPEECHFEAT_API
float sf_pitch_estimate_frame(const float* frame,
                              size_t frame_len,
                              int sample_rate,
                              float fmin,
                              float fmax);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* SPEECHFEAT_H */
