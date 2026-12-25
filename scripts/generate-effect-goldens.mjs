import { mkdir, writeFile } from 'node:fs/promises';
import { TORCH_EFFECTS, sampleTorch } from '../public/safety.js';

const audienceTotal = 96;
const audienceSeed = 0x5eed1234;
const times = [0, 100, 250, 500, 750, 1000, 1250, 2000];
const fixtures = [];

for (const [effectId] of Object.entries(TORCH_EFFECTS)) {
  const state = {
    status: 'running',
    effect: effectId,
    rate: 1.2,
    enhancedProtection: true,
    torchEnabled: true,
    startedAt: 1000,
  };
  for (let audienceIndex = 0; audienceIndex < audienceTotal; ++audienceIndex) {
    for (const elapsed of times) {
      fixtures.push({
        effectId,
        audienceSeed,
        audienceIndex,
        audienceTotal,
        primaryColor: '#25c3e8',
        accentColor: '#a855f7',
        rate: state.rate,
        elapsedMs: elapsed,
        serverTimeMs: state.startedAt + elapsed,
        state: { ...state },
        torchOutput: sampleTorch(state, state.startedAt + elapsed, audienceSeed, audienceIndex, audienceTotal, 'torch'),
        screenOutput: sampleTorch(state, state.startedAt + elapsed, audienceSeed, audienceIndex, audienceTotal, 'screen'),
      });
    }
  }
}

await mkdir('native/tests/effect-goldens', { recursive: true });
await writeFile(
  'native/tests/effect-goldens/effects.json',
  JSON.stringify({ schemaVersion: 1, audienceSeed, audienceTotal, fixtures }, null, 2),
);

