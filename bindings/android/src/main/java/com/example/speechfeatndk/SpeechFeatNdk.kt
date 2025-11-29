package com.example.speechfeatndk

object SpeechFeatNdk {
    init {
        System.loadLibrary("speechfeat_jni")
    }

    external fun computeRms(samples: FloatArray): Float
}
