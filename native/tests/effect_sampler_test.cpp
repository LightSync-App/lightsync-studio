#include "models/effect_sampler.h"

int main() {
  lightsync::EffectState state;
  state.running = true;
  state.torchEnabled = true;
  state.effect = "pulse";
  state.rate = 1.0;
  state.startedAtMs = 1000;

  if (!lightsync::SampleTorch(state, 1000, 1234, 0, 96)) return 1;
  if (lightsync::SampleTorch(state, 1500, 1234, 0, 96)) return 2;
  if (lightsync::SampleTorch(state, 1499, 1234, 95, 96, "screen")) return 3;

  state.effect = "solid";
  if (!lightsync::SampleTorch(state, 5000, 1234, 47, 96)) return 4;

  for (int index = 0; index < 96; ++index) {
    const bool first = lightsync::SampleTorch(state, 2000, 424242, index, 96);
    const bool repeat = lightsync::SampleTorch(state, 2000, 424242, index, 96);
    if (first != repeat) return 5;
  }

  return 0;
}
