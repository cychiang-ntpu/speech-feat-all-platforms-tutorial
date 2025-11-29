const { contextBridge } = require('electron');
const { computeRms } = require('./native/binding');

contextBridge.exposeInMainWorld('speechfeat', {
  computeRms: samples => computeRms(samples),
});
