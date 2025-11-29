# speechfeat

跨平台語音參數抽取函式庫骨架，目前已包含：

- RMS energy
- FBANK (Mel filterbank log energies)
- MFCC
- Pitch (autocorrelation-based F0)

並提供：

- Python C extension + `demo_features.py`（一次畫 waveform + RMS + FBANK + MFCC + pitch）
- WebAssembly / PWA 即時 RMS + pitch 曲線可視化 demo
- 其他平台（Android / iOS / Capacitor / Electron / 桌機 C）骨架程式碼

## Python demo

```bash
cd bindings/python
pip install .
python demo_features.py
```

## WebAssembly / PWA 編譯提示

```bash
cd bindings/wasm   # 或 bindings/pwa

emcc ../../src/speechfeat.c \
  ../../src/speechfeat_mfcc.c \
  ../../src/speechfeat_pitch.c \
  -I../../include \
  -O3 \
  -s WASM=1 \
  -s EXPORTED_FUNCTIONS='["_sf_rms_energy","_sf_pitch_estimate_frame","_malloc","_free"]' \
  -s EXPORTED_RUNTIME_METHODS='["cwrap","getValue","setValue"]' \
  -o speechfeat_wasm.js
```

然後啟動簡單 HTTP server：

```bash
python -m http.server 8000
# 瀏覽器開 http://localhost:8000/
```
