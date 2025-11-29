import Foundation
import Capacitor

@objc(SpeechFeatPlugin)
public class SpeechFeatPlugin: CAPPlugin {

    @objc func computeRms(_ call: CAPPluginCall) {
        guard let samples = call.getArray("samples", Float.self) else {
            call.reject("samples is required")
            return
        }

        let rms = samples.withUnsafeBufferPointer { ptr -> Float in
            guard let base = ptr.baseAddress else { return 0.0 }
            return sf_rms_energy(base, ptr.count)
        }

        call.resolve([
            "value": rms
        ])
    }
}
