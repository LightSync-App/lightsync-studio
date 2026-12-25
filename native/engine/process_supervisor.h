#pragma once

#include <atomic>
#include <filesystem>
#include <string>
#include <windows.h>

#include "networking/named_pipe_ipc.h"

namespace lightsync {

class ProcessSupervisor {
public:
  ProcessSupervisor() = default;
  ~ProcessSupervisor();

  bool Start();
  void Stop();
  bool SendStop();
  bool SendRoomCommand(const std::wstring& roomId, const std::string& commandJson);

  bool Running() const;
  std::wstring PipeName() const;

private:
  bool CreateJob();
  bool WriteBootstrap(HANDLE writeHandle);
  void WriteStatus(const wchar_t* status);

  NamedPipeIpc ipc_;
  HANDLE job_{nullptr};
  HANDLE process_{nullptr};
  HANDLE thread_{nullptr};
  HANDLE bootstrapRead_{nullptr};
  HANDLE bootstrapWrite_{nullptr};
  HANDLE logHandle_{nullptr};
  std::filesystem::path nodeExe_;
  std::filesystem::path engineDirectory_;
  std::filesystem::path logPath_;
  std::wstring pipeName_;
  std::atomic_bool running_{false};
};

}  // namespace lightsync
