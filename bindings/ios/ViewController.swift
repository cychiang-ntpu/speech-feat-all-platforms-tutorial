import UIKit

class ViewController: UIViewController {

    override func viewDidLoad() {
        super.viewDidLoad()

        let label = UILabel()
        label.translatesAutoresizingMaskIntoConstraints = false
        label.numberOfLines = 0
        label.textAlignment = .center
        view.addSubview(label)

        NSLayoutConstraint.activate([
            label.centerXAnchor.constraint(equalTo: view.centerXAnchor),
            label.centerYAnchor.constraint(equalTo: view.centerYAnchor),
            label.leadingAnchor.constraint(greaterThanOrEqualTo: view.leadingAnchor, constant: 16),
            label.trailingAnchor.constraint(lessThanOrEqualTo: view.trailingAnchor, constant: -16),
        ])

        let sampleRate: Float = 16000
        let freq: Float = 440
        let numSamples = 160
        var samples = [Float](repeating: 0, count: numSamples)

        for n in 0..<numSamples {
            let t = Float(n) / sampleRate
            samples[n] = 0.5 * sin(2.0 * .pi * freq * t)
        }

        let rms = samples.withUnsafeBufferPointer { ptr -> Float in
            guard let base = ptr.baseAddress else { return 0.0 }
            return sf_rms_energy(base, ptr.count)
        }

        label.text = "RMS from C library:\n\(rms)"
    }
}
