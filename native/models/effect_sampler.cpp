#include "models/effect_sampler.h"

#include <algorithm>
#include <cmath>

namespace lightsync {
namespace {

constexpr EffectIdList kSupportedEffectIds{
    "pulse", "doubleBeat", "heartbeat", "beacon", "siren", "wave", "ripple",
    "sparkle", "twinkle", "comet", "morse", "chase", "march", "stutter",
    "crescendo", "solid", "rapidSparkle"};

}  // namespace

const EffectIdList& SupportedEffectIds() {
  return kSupportedEffectIds;
}

double Mod(double value, double divisor) {
  if (divisor <= 0.0) return 0.0;
  double result = std::fmod(value, divisor);
  if (result < 0.0) result += divisor;
  return result;
}

uint32_t Hash32(uint32_t value) {
  uint32_t x = value ^ 0x9e3779b9u;
  x = (x ^ (x >> 16)) * 0x7feb352du;
  x = (x ^ (x >> 15)) * 0x846ca68bu;
  x ^= x >> 16;
  return x;
}

double Hash01(uint32_t value) {
  return static_cast<double>(Hash32(value)) / 4294967296.0;
}

bool NormalizeEffectId(const std::string& effect, std::string& normalized) {
  const auto found = std::find(kSupportedEffectIds.begin(), kSupportedEffectIds.end(), effect);
  const bool supported = found != kSupportedEffectIds.end();
  normalized = supported ? effect : "pulse";
  return supported;
}

bool Split(double basePhase, const double windows[][2], size_t count) {
  for (size_t index = 0; index < count; ++index) {
    if (basePhase >= windows[index][0] && basePhase < windows[index][1]) return true;
  }
  return false;
}

bool SampleTorch(const EffectState& state, double serverTimeMs, uint32_t audienceSeed,
                 int audienceIndex, int audienceTotal, const std::string& requestedOutput) {
  if (!state.running || !state.torchEnabled || requestedOutput != "torch") return false;
  if (serverTimeMs < state.startedAtMs) return false;

  std::string effect;
  NormalizeEffectId(state.effect, effect);
  if (effect == "solid") return true;

  double rate = state.rate;
  if (!std::isfinite(rate) || rate < 0.25) return false;
  if (state.enhancedProtection) rate = std::min(rate, 1.5);
  else rate = std::min(rate, 3.0);

  const double period = 1000.0 / rate;
  const double elapsed = std::max(0.0, serverTimeMs - state.startedAtMs);
  const double basePhase = Mod(elapsed, period) / period;

  if (effect == "pulse") return basePhase < 0.22;
  if (effect == "doubleBeat") {
    const double windows[][2] = {{0.04, 0.16}, {0.36, 0.48}};
    return Split(basePhase, windows, 2);
  }
  if (effect == "heartbeat") {
    const double windows[][2] = {{0.04, 0.13}, {0.22, 0.31}};
    return Split(basePhase, windows, 2);
  }
  if (effect == "beacon") return basePhase < 0.12;
  if (effect == "siren") {
    const double windows[][2] = {{0.02, 0.27}, {0.52, 0.62}};
    return Split(basePhase, windows, 2);
  }
  if (effect == "wave" || effect == "ripple") {
    const uint32_t seed = static_cast<uint32_t>(audienceSeed) ^ 0x51ed270bu;
    const double shift = Hash01(seed) * period * 0.8;
    const double phase = Mod(elapsed - shift, period) / period;
    if (effect == "wave") return phase < 0.16;
    return phase < 0.1 || (phase >= 0.4 && phase < 0.5);
  }
  if (effect == "sparkle") {
    const double cycle = std::floor(elapsed / period);
    const double offset = 0.1 + Hash01(static_cast<uint32_t>(audienceSeed) ^ static_cast<uint32_t>(cycle)) * 0.72;
    return basePhase >= offset && basePhase < offset + 0.08;
  }
  if (effect == "rapidSparkle") {
    const double cycle = std::floor(elapsed / period);
    const double lane = static_cast<double>((audienceIndex % std::max(1, audienceTotal) + std::max(1, audienceTotal)) % std::max(1, audienceTotal));
    const double offset = 0.04 + Hash01(static_cast<uint32_t>(audienceSeed) ^ static_cast<uint32_t>(cycle) ^ static_cast<uint32_t>((static_cast<int>(lane) + 1) * 0x45d9f3b)) * 0.78;
    const double skips = Hash01(static_cast<uint32_t>(audienceSeed) ^ static_cast<uint32_t>(cycle) ^ static_cast<uint32_t>((static_cast<int>(lane) + 3) * 0x27d4eb2d));
    return skips > 0.14 && basePhase >= offset && basePhase < offset + 0.09;
  }
  if (effect == "twinkle") {
    const double cycle = std::floor(elapsed / (period * 3.0));
    const double phase = Mod(elapsed, period * 3.0) / (period * 3.0);
    const double pick = Hash01(static_cast<uint32_t>(audienceSeed) ^ static_cast<uint32_t>(cycle));
    const double at = 0.08 + pick * 0.72;
    return phase >= at && phase < at + 0.035;
  }
  if (effect == "comet" || effect == "chase") {
    const double normalized = Mod(elapsed / period - Hash01(static_cast<uint32_t>(audienceSeed) ^ 0x2c1b3c6d) * 0.8, 1.0);
    return effect == "comet" ? normalized < 0.12 : normalized < 0.18;
  }
  if (effect == "morse") {
    const double windows[][2] = {{0.02, 0.08}, {0.20, 0.26}, {0.38, 0.44}};
    return Split(basePhase, windows, 3);
  }
  if (effect == "march") {
    const double windows[][2] = {{0.03, 0.15}, {0.28, 0.40}};
    return Split(basePhase, windows, 2);
  }
  if (effect == "stutter") {
    const double windows[][2] = {{0.02, 0.09}, {0.20, 0.27}, {0.38, 0.45}};
    return Split(basePhase, windows, 3);
  }
  if (effect == "crescendo") return basePhase < 0.58;
  return false;
}

}  // namespace lightsync
