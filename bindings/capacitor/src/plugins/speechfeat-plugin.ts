import { registerPlugin } from '@capacitor/core';

export interface ComputeRmsResult {
  value: number;
}

export interface SpeechFeatPlugin {
  computeRms(options: { samples: number[] }): Promise<ComputeRmsResult>;
}

export const SpeechFeat = registerPlugin<SpeechFeatPlugin>('SpeechFeat');
