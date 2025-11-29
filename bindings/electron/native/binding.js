const ffi = require('ffi-napi');
const ref = require('ref-napi');

const float = ref.types.float;
const floatPtr = ref.refType(float);
const size_t = ref.types.size_t;

const lib = ffi.Library('speechfeat', {
  sf_rms_energy: [ 'float', [ floatPtr, size_t ] ],
});

function computeRms(samples) {
  const buf = Buffer.alloc(samples.length * 4);
  for (let i = 0; i < samples.length; i++) {
    buf.writeFloatLE(samples[i], i * 4);
  }
  return lib.sf_rms_energy(buf, samples.length);
}

module.exports = { computeRms };
