let audioCtx = null;
let micStream = null;
let processor = null;

let wasmPtr = 0;
let wasmBuffer = null;
const FRAME_SIZE = 1024;

const HISTORY_LENGTH = 200;
const rmsHistory = new Array(HISTORY_LENGTH).fill(0);
const pitchHistory = new Array(HISTORY_LENGTH).fill(0);

const canvas = document.getElementById('canvas');
const ctx2d = canvas.getContext('2d');
const statusEl = document.getElementById('status');
const rmsEl = document.getElementById('rmsValue');
const pitchEl = document.getElementById('pitchValue');
const startBtn = document.getElementById('startBtn');

let audioSampleRate = 16000;
const PITCH_FMIN = 60.0;
const PITCH_FMAX = 400.0;

function logStatus(msg) {
  statusEl.textContent = 'Status: ' + msg;
}

function draw() {
  const w = canvas.width;
  const h = canvas.height;

  ctx2d.fillStyle = '#000';
  ctx2d.fillRect(0, 0, w, h);

  ctx2d.strokeStyle = '#222';
  ctx2d.lineWidth = 1;
  ctx2d.beginPath();
  for (let i = 0; i <= 10; i++) {
    const y = (h / 10) * i;
    ctx2d.moveTo(0, y);
    ctx2d.lineTo(w, y);
  }
  ctx2d.stroke();

  const barWidth = w / HISTORY_LENGTH;

  ctx2d.fillStyle = '#4caf50';
  for (let i = 0; i < HISTORY_LENGTH; i++) {
    const rms = rmsHistory[i];
    const barHeight = rms * h;
    const x = i * barWidth;
    const y = h - barHeight;
    ctx2d.fillRect(x, y, barWidth - 1, barHeight);
  }

  ctx2d.strokeStyle = '#ff9800';
  ctx2d.lineWidth = 2;
  ctx2d.beginPath();
  for (let i = 0; i < HISTORY_LENGTH; i++) {
    const v = pitchHistory[i];
    const x = i * barWidth + barWidth * 0.5;
    const y = h - v * h;
    if (i === 0) ctx2d.moveTo(x, y);
    else ctx2d.lineTo(x, y);
  }
  ctx2d.stroke();

  requestAnimationFrame(draw);
}

function normalizeRms(rms) {
  const scaled = rms * 3.0;
  if (scaled > 1.0) return 1.0;
  if (scaled < 0.0) return 0.0;
  return scaled;
}

function normalizePitch(f0) {
  if (f0 <= 0.0) return 0.0;
  const clamped = Math.max(PITCH_FMIN, Math.min(PITCH_FMAX, f0));
  return (clamped - PITCH_FMIN) / (PITCH_FMAX - PITCH_FMIN);
}

async function startAudio() {
  if (!navigator.mediaDevices || !navigator.mediaDevices.getUserMedia) {
    logStatus('getUserMedia not supported');
    return;
  }

  try {
    micStream = await navigator.mediaDevices.getUserMedia({ audio: true, video: false });
  } catch (e) {
    console.error(e);
    logStatus('microphone permission denied');
    return;
  }

  audioCtx = new (window.AudioContext || window.webkitAudioContext)();
  audioSampleRate = audioCtx.sampleRate || 16000;

  const source = audioCtx.createMediaStreamSource(micStream);
  const bufferSize = FRAME_SIZE;
  processor = audioCtx.createScriptProcessor(bufferSize, 1, 1);

  processor.onaudioprocess = function (event) {
    const input = event.inputBuffer.getChannelData(0);

    for (let i = 0; i < bufferSize; i++) {
      wasmBuffer[i] = input[i];
    }

    const energy = Module._sf_rms_energy(wasmPtr, bufferSize);
    const normRms = normalizeRms(energy);

    const f0 = Module._sf_pitch_estimate_frame(
      wasmPtr,
      bufferSize,
      audioSampleRate,
      PITCH_FMIN,
      PITCH_FMAX
    );
    const normPitch = normalizePitch(f0);

    rmsHistory.shift();
    rmsHistory.push(normRms);

    pitchHistory.shift();
    pitchHistory.push(normPitch);

    rmsEl.textContent = 'RMS: ' + energy.toFixed(4);
    if (f0 > 0.0) {
      pitchEl.textContent = 'Pitch: ' + f0.toFixed(1) + ' Hz';
    } else {
      pitchEl.textContent = 'Pitch: (unvoiced)';
    }
  };

  source.connect(processor);
  processor.connect(audioCtx.destination);

  logStatus('microphone streaming');
}

startBtn.addEventListener('click', () => {
  if (typeof Module === 'undefined' || typeof Module._sf_rms_energy !== 'function') {
    logStatus('WASM module not ready');
    return;
  }
  if (wasmPtr === 0) {
    const bytes = FRAME_SIZE * 4;
    wasmPtr = Module._malloc(bytes);
    wasmBuffer = new Float32Array(Module.HEAPF32.buffer, wasmPtr, FRAME_SIZE);
  }
  startAudio();
});

if (typeof Module !== 'undefined') {
  Module.onRuntimeInitialized = function () {
    logStatus('WASM ready, click button to start microphone');
    requestAnimationFrame(draw);
  };
} else {
  window.Module = {
    onRuntimeInitialized: function () {
      logStatus('WASM ready, click button to start microphone');
      requestAnimationFrame(draw);
    }
  };
}
