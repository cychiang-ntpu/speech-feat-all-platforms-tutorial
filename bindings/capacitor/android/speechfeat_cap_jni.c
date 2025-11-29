#include <jni.h>
#include "speechfeat/speechfeat.h"

JNIEXPORT jfloat JNICALL
Java_com_example_speechfeatcap_SpeechFeatPlugin_nativeComputeRms(
        JNIEnv *env,
        jobject thiz,
        jfloatArray j_samples) {

    jsize n = (*env)->GetArrayLength(env, j_samples);
    if (n <= 0) return 0.0f;

    jfloat* samples = (*env)->GetFloatArrayElements(env, j_samples, NULL);
    if (!samples) return 0.0f;

    float energy = sf_rms_energy((const float*)samples, (size_t)n);

    (*env)->ReleaseFloatArrayElements(env, j_samples, samples, JNI_ABORT);
    return energy;
}
