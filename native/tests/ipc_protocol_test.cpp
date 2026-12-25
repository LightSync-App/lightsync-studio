#include <cstdint>
#include <cstdlib>

constexpr uint32_t kHeaderSize = 36;
constexpr uint32_t kMaxPayload = 1024 * 1024;

int main() {
  if constexpr (kHeaderSize != 36) return 1;
  if constexpr (kMaxPayload != 1024 * 1024) return 2;
  return 0;
}
