#include "networking/named_pipe_ipc.h"

#include <aclapi.h>
#include <sddl.h>
#include <bcrypt.h>

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace {

constexpr uint32_t kHeaderSize = 36;
constexpr uint32_t kMaxPayload = 1024 * 1024;

void WriteLittleEndian16(std::vector<uint8_t>& buffer, uint16_t value) {
  buffer.push_back(static_cast<uint8_t>(value));
  buffer.push_back(static_cast<uint8_t>(value >> 8));
}

void WriteLittleEndian32(std::vector<uint8_t>& buffer, uint32_t value) {
  buffer.push_back(static_cast<uint8_t>(value));
  buffer.push_back(static_cast<uint8_t>(value >> 8));
  buffer.push_back(static_cast<uint8_t>(value >> 16));
  buffer.push_back(static_cast<uint8_t>(value >> 24));
}

void WriteLittleEndian64(std::vector<uint8_t>& buffer, uint64_t value) {
  for (int index = 0; index < 8; ++index) {
    buffer.push_back(static_cast<uint8_t>(value >> (index * 8)));
  }
}

}  // namespace

uint16_t ReadLittleEndian16(const uint8_t* data) {
  return static_cast<uint16_t>(data[0] | (static_cast<uint16_t>(data[1]) << 8));
}

uint32_t ReadLittleEndian32(const uint8_t* data) {
  return static_cast<uint32_t>(data[0])
      | (static_cast<uint32_t>(data[1]) << 8)
      | (static_cast<uint32_t>(data[2]) << 16)
      | (static_cast<uint32_t>(data[3]) << 24);
}

uint64_t ReadLittleEndian64(const uint8_t* data) {
  uint64_t value = 0;
  for (int index = 0; index < 8; ++index) {
    value |= static_cast<uint64_t>(data[index]) << (index * 8);
  }
  return value;
}

std::wstring CurrentUserSidString() {
  HANDLE token = nullptr;
  if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) {
    return L"S-1-5-18";
  }

  DWORD length = 0;
  GetTokenInformation(token, TokenUser, nullptr, 0, &length);
  std::vector<uint8_t> data(length);
  if (!GetTokenInformation(token, TokenUser, data.data(), length, &length)) {
    CloseHandle(token);
    return L"S-1-5-18";
  }
  const auto* user = reinterpret_cast<TOKEN_USER*>(data.data());
  wchar_t* sidString = nullptr;
  if (!ConvertSidToStringSidW(user->User.Sid, &sidString)) {
    CloseHandle(token);
    return L"S-1-5-18";
  }
  std::wstring result(sidString);
  LocalFree(sidString);
  CloseHandle(token);
  return result;
}

namespace lightsync {

NamedPipeIpc::~NamedPipeIpc() {
  Stop();
}

bool NamedPipeIpc::BuildSecurityAttributes(SECURITY_ATTRIBUTES& attributes) {
  const std::wstring userSid = CurrentUserSidString();
  const std::wstring sddl = L"D:P(A;;GA;;;SY)(A;;GA;;;"+ userSid + L")";
  PSECURITY_DESCRIPTOR descriptor = nullptr;
  if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(
          sddl.c_str(), SDDL_REVISION_1, &descriptor, nullptr)) {
    return false;
  }

  attributes.nLength = sizeof(attributes);
  attributes.lpSecurityDescriptor = descriptor;
  attributes.bInheritHandle = FALSE;
  return true;
}

void NamedPipeIpc::SetFrameHandler(FrameHandler handler) {
  frameHandler_ = std::move(handler);
}

bool NamedPipeIpc::Start(const std::wstring& pipeName, DWORD supervisedProcessId) {
  if (running_) {
    return false;
  }

  pipeName_ = pipeName;
  supervisedProcessId_ = supervisedProcessId;
  SECURITY_ATTRIBUTES attributes{};
  PSECURITY_DESCRIPTOR descriptor = nullptr;
  if (!BuildSecurityAttributes(attributes)) {
    return false;
  }
  descriptor = static_cast<PSECURITY_DESCRIPTOR>(attributes.lpSecurityDescriptor);

  pipeHandle_ = CreateNamedPipeW(
      pipeName_.c_str(),
      PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED | FILE_FLAG_FIRST_PIPE_INSTANCE,
      PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS,
      1,
      256 * 1024,
      256 * 1024,
      5000,
      &attributes);
  LocalFree(descriptor);

  if (pipeHandle_ == INVALID_HANDLE_VALUE) {
    return false;
  }

  connectEvent_ = CreateEventW(nullptr, TRUE, FALSE, nullptr);
  if (connectEvent_ == nullptr) {
    CloseHandle(pipeHandle_);
    pipeHandle_ = INVALID_HANDLE_VALUE;
    return false;
  }

  running_ = true;
  worker_ = std::thread([this]() { Worker(); });
  return true;
}

void NamedPipeIpc::Stop() {
  if (!running_.exchange(false)) {
    if (pipeHandle_ != INVALID_HANDLE_VALUE) {
      CloseHandle(pipeHandle_);
      pipeHandle_ = INVALID_HANDLE_VALUE;
    }
    return;
  }

  if (pipeHandle_ != INVALID_HANDLE_VALUE) {
    CloseHandle(pipeHandle_);
    pipeHandle_ = INVALID_HANDLE_VALUE;
  }
  if (connectEvent_ != INVALID_HANDLE_VALUE) {
    SetEvent(connectEvent_);
  }
  if (worker_.joinable()) {
    worker_.join();
  }
  if (connectEvent_ != INVALID_HANDLE_VALUE) {
    CloseHandle(connectEvent_);
    connectEvent_ = INVALID_HANDLE_VALUE;
  }
}

bool NamedPipeIpc::WriteFrame(uint32_t type, uint64_t requestId, const std::vector<uint8_t>& payload) {
  if (pipeHandle_ == INVALID_HANDLE_VALUE || payload.size() > kMaxPayload) {
    return false;
  }

  std::vector<uint8_t> frame;
  frame.reserve(kHeaderSize + payload.size());
  frame.insert(frame.end(), {'L', 'S', 'N', 'P'});
  WriteLittleEndian16(frame, 1);
  WriteLittleEndian16(frame, 0);
  WriteLittleEndian32(frame, type);
  WriteLittleEndian64(frame, requestId);
  WriteLittleEndian64(frame, 0);
  WriteLittleEndian32(frame, static_cast<uint32_t>(payload.size()));
  WriteLittleEndian32(frame, 0);
  frame.insert(frame.end(), payload.begin(), payload.end());

  OVERLAPPED overlapped{};
  overlapped.hEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
  if (overlapped.hEvent == nullptr) {
    return false;
  }

  DWORD written = 0;
  BOOL success = WriteFile(pipeHandle_, frame.data(), static_cast<DWORD>(frame.size()), &written, &overlapped);
  if (!success && GetLastError() != ERROR_IO_PENDING) {
    CloseHandle(overlapped.hEvent);
    return false;
  }
  if (!success) {
    success = GetOverlappedResult(pipeHandle_, &overlapped, &written, TRUE);
  }
  CloseHandle(overlapped.hEvent);
  return success && written == frame.size();
}

bool NamedPipeIpc::Send(uint32_t type, uint64_t requestId, const std::vector<uint8_t>& payload) {
  std::lock_guard<std::mutex> lock(writeMutex_);
  return WriteFrame(type, requestId, payload);
}

bool NamedPipeIpc::SendPriority(uint32_t type, uint64_t requestId, const std::vector<uint8_t>& payload) {
  std::lock_guard<std::mutex> lock(writeMutex_);
  return WriteFrame(type, requestId, payload);
}

void NamedPipeIpc::Worker() {
  OVERLAPPED connect{};
  connect.hEvent = connectEvent_;
  BOOL connected = ConnectNamedPipe(pipeHandle_, &connect);
  DWORD error = connected ? 0 : GetLastError();
  if (!connected && error != ERROR_PIPE_CONNECTED && error != ERROR_IO_PENDING) {
    return;
  }
  if (!connected && error == ERROR_IO_PENDING) {
    if (!running_) return;
    DWORD bytes = 0;
    if (!GetOverlappedResult(pipeHandle_, &connect, &bytes, TRUE)) {
      return;
    }
  }

  DWORD clientProcessId = 0;
  if (!GetNamedPipeClientProcessId(pipeHandle_, &clientProcessId)
      || clientProcessId != supervisedProcessId_) {
    FlushFileBuffers(pipeHandle_);
    DisconnectNamedPipe(pipeHandle_);
    return;
  }

  uint8_t challenge[16]{};
  if (BCryptGenRandom(nullptr, challenge, sizeof(challenge), BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0) {
    return;
  }
  char hex[33]{};
  for (size_t index = 0; index < sizeof(challenge); ++index) {
    std::snprintf(hex + index * 2, 3, "%02x", challenge[index]);
  }
  challengeNonce_ = hex;
  std::vector<uint8_t> challengePayload;
  const char prefix[] = R"({"type":"challenge","nonce":")";
  challengePayload.insert(challengePayload.end(), prefix, prefix + sizeof(prefix) - 1);
  challengePayload.insert(challengePayload.end(), hex, hex + 32);
  challengePayload.push_back('"');
  challengePayload.push_back('}');

  if (!SendPriority(0x0002, 0, challengePayload)) {
    return;
  }

  readBuffer_.clear();
  while (running_) {
    uint8_t chunk[4096]{};
    OVERLAPPED read{};
    read.hEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (read.hEvent == nullptr) {
      return;
    }

    DWORD bytesRead = 0;
    BOOL success = ReadFile(pipeHandle_, chunk, sizeof(chunk), &bytesRead, &read);
    if (!success && GetLastError() != ERROR_IO_PENDING) {
      CloseHandle(read.hEvent);
      return;
    }
    if (!success) {
      success = GetOverlappedResult(pipeHandle_, &read, &bytesRead, TRUE);
    }
    CloseHandle(read.hEvent);
    if (!success || bytesRead == 0) {
      return;
    }

    readBuffer_.insert(readBuffer_.end(), chunk, chunk + bytesRead);
    while (readBuffer_.size() >= kHeaderSize) {
      if (std::memcmp(readBuffer_.data(), "LSNP", 4) != 0) {
        return;
      }
      const uint16_t version = ReadLittleEndian16(readBuffer_.data() + 4);
      const uint16_t flags = ReadLittleEndian16(readBuffer_.data() + 6);
      const uint32_t type = ReadLittleEndian32(readBuffer_.data() + 8);
      const uint64_t requestId = ReadLittleEndian64(readBuffer_.data() + 12);
      const uint32_t payloadLength = ReadLittleEndian32(readBuffer_.data() + 28);
      const uint32_t reserved = ReadLittleEndian32(readBuffer_.data() + 32);
      if (version != 1 || flags != 0 || reserved != 0 || payloadLength > kMaxPayload) {
        return;
      }
      const uint64_t total = kHeaderSize + static_cast<uint64_t>(payloadLength);
      if (readBuffer_.size() < total) {
        break;
      }
      std::vector<uint8_t> payload(readBuffer_.begin() + kHeaderSize, readBuffer_.begin() + total);
      readBuffer_.erase(readBuffer_.begin(), readBuffer_.begin() + total);
      if (type == 0x0003) {
        std::string text(payload.begin(), payload.end());
        if (text.find("\"nonce\":\"" + challengeNonce_ + "\"") != std::string::npos) {
          authenticated_ = true;
        }
        continue;
      }
      if (!authenticated_) {
        continue;
      }
      if (frameHandler_) {
        frameHandler_(type, requestId, payload);
      }
    }
  }
}

}  // namespace lightsync
