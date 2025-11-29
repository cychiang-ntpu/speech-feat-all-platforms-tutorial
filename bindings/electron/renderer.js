window.addEventListener('DOMContentLoaded', () => {
  const btn = document.getElementById('btn');
  const out = document.getElementById('out');

  btn.addEventListener('click', () => {
    const sr = 16000;
    const freq = 440;
    const N = 160;
    const samples = [];
    for (let n = 0; n < N; n++) {
      const t = n / sr;
      samples.push(0.5 * Math.sin(2 * Math.PI * freq * t));
    }
    const rms = window.speechfeat.computeRms(samples);
    out.textContent = `RMS from C library: ${rms}`;
  });
});
