#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

namespace lightsync {

using EffectIdList = std::array<std::string_view, 17>;

const EffectIdList& SupportedEffectIds();

struct EffectState {
  bool running{false};
  bool torchEnabled{false};
  std::string effect{"pulse"};
  double rate{1.2};
  bool enhancedProtection{true};
  int64_t startedAtMs{0};
};

double Mod(double value, double divisor);
uint32_t Hash32(uint32_t value);
double Hash01(uint32_t value);
bool NormalizeEffectId(const std::string& effect, std::string& normalized);
bool SampleTorch(const EffectState& state, double serverTimeMs, uint32_t audienceSeed,
                 int audienceIndex, int audienceTotal, const std::string& requestedOutput = "torch");

}  // namespace lightsync
