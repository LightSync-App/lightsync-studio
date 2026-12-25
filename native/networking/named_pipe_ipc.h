#pragma once

#include <atomic>
#include <cstdint>
#include <deque>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include <windows.h>

namespace lightsync {

class NamedPipeIpc {
public:
  using FrameHandler = std::function<void(uint32_t type, uint64_t requestId, const std::vector<uint8_t>& payload)>;

  NamedPipeIpc() = default;
  ~NamedPipeIpc();

  bool Start(const std::wstring& pipeName, DWORD supervisedProcessId);
  void Stop();
  bool Send(uint32_t type, uint64_t requestId, const std::vector<uint8_t>& payload);
  bool SendPriority(uint32_t type, uint64_t requestId, const std::vector<uint8_t>& payload);
  void SetFrameHandler(FrameHandler handler);

private:
  void Worker();
  bool WriteFrame(uint32_t type, uint64_t requestId, const std::vector<uint8_t>& payload);
  static bool BuildSecurityAttributes(SECURITY_ATTRIBUTES& attributes);

  std::wstring pipeName_;
  DWORD supervisedProcessId_{0};
  HANDLE pipeHandle_{INVALID_HANDLE_VALUE};
  HANDLE connectEvent_{INVALID_HANDLE_VALUE};
  std::atomic_bool running_{false};
  std::thread worker_;
  std::vector<uint8_t> readBuffer_;
  std::mutex writeMutex_;
  FrameHandler frameHandler_;
  std::atomic_bool authenticated_{false};
  std::string challengeNonce_;
};

}  // namespace lightsync
