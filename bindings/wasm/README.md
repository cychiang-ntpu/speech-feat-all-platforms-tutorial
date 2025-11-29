# WebAssembly real-time RMS + Pitch demo

這個範例示範如何使用 Emscripten 將 `speechfeat` 編譯成 WebAssembly，
並在瀏覽器中使用麥克風輸入，以 canvas 即時顯示 RMS power 與 pitch 曲線。

範例編譯命令（可依需求調整路徑）：

```bash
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

啟動方式：

```bash
python -m http.server 8000
# 瀏覽器開 http://localhost:8000/index.html
```
