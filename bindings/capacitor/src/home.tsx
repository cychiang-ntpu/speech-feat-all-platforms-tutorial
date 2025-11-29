import React, { useState } from 'react';
import { SpeechFeat } from './plugins/speechfeat-plugin';

export const Home: React.FC = () => {
  const [rms, setRms] = useState<number | null>(null);

  const handleClick = async () => {
    const sr = 16000;
    const freq = 440;
    const N = 160;
    const samples = Array.from({ length: N }, (_, n) => {
      const t = n / sr;
      return 0.5 * Math.sin(2 * Math.PI * freq * t);
    });

    const result = await SpeechFeat.computeRms({ samples });
    setRms(result.value);
  };

  return (
    <div style={{ padding: 16 }}>
      <button onClick={handleClick}>Compute RMS via native C lib</button>
      {rms !== null && <p>RMS: {rms}</p>}
    </div>
  );
};
