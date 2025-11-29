package com.example.speechfeatcap

import com.getcapacitor.Plugin
import com.getcapacitor.annotation.CapacitorPlugin
import com.getcapacitor.PluginCall
import com.getcapacitor.annotation.PluginMethod
import com.getcapacitor.JSObject

@CapacitorPlugin(name = "SpeechFeat")
class SpeechFeatPlugin : Plugin() {

    init {
        System.loadLibrary("speechfeat_cap_jni")
    }

    external fun nativeComputeRms(samples: FloatArray): Float

    @PluginMethod
    fun computeRms(call: PluginCall) {
        val arr = call.getArray("samples")
        if (arr == null) {
            call.reject("samples is required")
            return;
        }

        val list = mutableListOf<Float>()
        for (i in 0 until arr.length()) {
            list.add(arr.getDouble(i).toFloat())
        }

        val rms = nativeComputeRms(list.toFloatArray())

        val ret = JSObject()
        ret.put("value", rms.toDouble())
        call.resolve(ret)
    }
}
