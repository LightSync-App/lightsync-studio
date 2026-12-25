#include "engine/process_supervisor.h"

#include <bcrypt.h>
#include <processthreadsapi.h>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace lightsync {
namespace {

std::filesystem::path ExecutableDirectory() {
  wchar_t path[MAX_PATH]{};
  DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
  if (length == 0 || length >= MAX_PATH) {
    return std::filesystem::current_path();
  }
  return std::filesystem::path(path).parent_path();
}

std::wstring GeneratePipeName() {
  GUID guid{};
  if (CoCreateGuid(&guid) != S_OK) {
    guid.Data1 = GetTickCount();
  }
  wchar_t text[128]{};
  swprintf_s(
      text,
      L"\\\\.\\pipe\\LightSyncStudio-%08X-%04X-%04X-%02X%02X%02X%02X%02X%02X%02X%02X",
      guid.Data1,
      guid.Data2,
      guid.Data3,
      guid.Data4[0],
      guid.Data4[1],
      guid.Data4[2],
      guid.Data4[3],
      guid.Data4[4],
      guid.Data4[5],
      guid.Data4[6],
      guid.Data4[7]);
  return text;
}

std::wstring QuoteArgument(const std::wstring& value) {
  if (value.find_first_of(L" \t\"") == std::wstring::npos) {
    return value;
  }
  std::wstring result(L"\"");
  for (size_t index = 0; index < value.size();) {
    size_t backslashes = 0;
    while (index < value.size() && value[index] == L'\\') {
      ++backslashes;
      ++index;
    }
    if (index == value.size()) {
      result.append(backslashes * 2, L'\\');
      break;
    }
    if (value[index] == L'"') {
      result.append(backslashes * 2 + 1, L'\\');
      result.push_back(L'"');
      ++index;
    } else {
      result.append(backslashes, L'\\');
      result.push_back(value[index]);
      ++index;
    }
  }
  result.push_back(L'"');
  return result;
}

std::string ToUtf8(const std::wstring& value) {
  if (value.empty()) {
    return {};
  }
  const int size = WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1, nullptr, 0, nullptr, nullptr);
  if (size <= 0) {
    return {};
  }
  std::string result(static_cast<size_t>(size), '\0');
  if (WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1, result.data(), size, nullptr, nullptr) <= 0) {
    return {};
  }
  result.pop_back();
  return result;
}

std::string EscapeJsonString(const std::string& value) {
  std::string result;
  result.reserve(value.size());
  for (char character : value) {
    if (character == '\\' || character == '"') {
      result.push_back('\\');
    }
    result.push_back(character);
  }
  return result;
}

}  // namespace

ProcessSupervisor::~ProcessSupervisor() {
  Stop();
}

void ProcessSupervisor::WriteStatus(const wchar_t* status) {
  wchar_t tempPath[MAX_PATH]{};
  if (GetTempPathW(MAX_PATH, tempPath) == 0) {
    return;
  }
  std::wstring logPath = std::wstring(tempPath) + L"lightsync-studio-supervisor.log";
  HANDLE handle = CreateFileW(logPath.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (handle == INVALID_HANDLE_VALUE) {
    return;
  }
  char utf8[512]{};
  const int length = WideCharToMultiByte(CP_UTF8, 0, status, -1, utf8, sizeof(utf8), nullptr, nullptr);
  if (length > 1) {
    DWORD written = 0;
    WriteFile(handle, utf8, static_cast<DWORD>(length - 1), &written, nullptr);
  }
  WriteFile(handle, "\r\n", 2, nullptr, nullptr);
  CloseHandle(handle);
}

bool ProcessSupervisor::CreateJob() {
  job_ = CreateJobObjectW(nullptr, nullptr);
  if (job_ == nullptr) {
    return false;
  }
  JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
  limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
  if (!SetInformationJobObject(job_, JobObjectExtendedLimitInformation, &limits, sizeof(limits))) {
    CloseHandle(job_);
    job_ = nullptr;
    return false;
  }
  return true;
}

bool ProcessSupervisor::WriteBootstrap(HANDLE writeHandle) {
  uint8_t nonce[16]{};
  if (BCryptGenRandom(nullptr, nonce, sizeof(nonce), BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0) {
    return false;
  }
  char hex[33]{};
  for (size_t index = 0; index < sizeof(nonce); ++index) {
    std::snprintf(hex + index * 2, 3, "%02x", nonce[index]);
  }

  const std::string pipeUtf8 = EscapeJsonString(ToUtf8(pipeName_));
  std::string capability = "{\"protocol\":1,\"pipe\":\"";
  capability += pipeUtf8;
  capability += "\",\"nonce\":\"";
  capability += hex;
  capability += "\"}";

  OVERLAPPED overlapped{};
  overlapped.hEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
  if (overlapped.hEvent == nullptr) {
    return false;
  }
  DWORD written = 0;
  BOOL success = WriteFile(writeHandle, capability.data(), static_cast<DWORD>(capability.size()), &written, &overlapped);
  if (!success && GetLastError() != ERROR_IO_PENDING) {
    CloseHandle(overlapped.hEvent);
    return false;
  }
  if (!success) {
    success = GetOverlappedResult(writeHandle, &overlapped, &written, TRUE);
  }
  CloseHandle(overlapped.hEvent);
  return success && written == capability.size();
}

bool ProcessSupervisor::Start() {
  WriteStatus(L"Start");
  const std::filesystem::path executableDirectory = ExecutableDirectory();
  nodeExe_ = executableDirectory / L"runtime" / L"node.exe";
  engineDirectory_ = executableDirectory / L"engine";
  if (!std::filesystem::exists(nodeExe_) || !std::filesystem::exists(engineDirectory_ / L"src" / L"server.js")) {
    nodeExe_ = executableDirectory.parent_path() / L"runtime" / L"node.exe";
    engineDirectory_ = executableDirectory.parent_path() / L"engine";
  }
  if (!std::filesystem::exists(nodeExe_) || !std::filesystem::exists(engineDirectory_ / L"src" / L"server.js")) {
    WriteStatus(L"Missing runtime or engine");
    return false;
  }
  if (!CreateJob()) {
    WriteStatus(L"CreateJob failed");
    return false;
  }

  pipeName_ = GeneratePipeName();
  if (!CreatePipe(&bootstrapRead_, &bootstrapWrite_, nullptr, 65536)) {
    WriteStatus(L"CreatePipe failed");
    CloseHandle(job_);
    job_ = nullptr;
    return false;
  }
  SetHandleInformation(bootstrapRead_, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
  SetHandleInformation(bootstrapWrite_, HANDLE_FLAG_INHERIT, 0);

  wchar_t tempPath[MAX_PATH]{};
  const DWORD tempLength = GetTempPathW(MAX_PATH, tempPath);
  if (tempLength == 0 || tempLength >= MAX_PATH) {
    WriteStatus(L"GetTempPath failed");
    CloseHandle(bootstrapRead_);
    CloseHandle(bootstrapWrite_);
    bootstrapRead_ = nullptr;
    bootstrapWrite_ = nullptr;
    CloseHandle(job_);
    job_ = nullptr;
    return false;
  }
  logPath_ = std::filesystem::path(tempPath) / L"lightsync-studio-node.log";
  logHandle_ = CreateFileW(
      logPath_.c_str(),
      GENERIC_READ | GENERIC_WRITE,
      FILE_SHARE_READ,
      nullptr,
      CREATE_ALWAYS,
      FILE_ATTRIBUTE_NORMAL,
      nullptr);
  if (logHandle_ == INVALID_HANDLE_VALUE) {
    WriteStatus(L"Create log handle failed");
    logHandle_ = nullptr;
    CloseHandle(bootstrapRead_);
    CloseHandle(bootstrapWrite_);
    bootstrapRead_ = nullptr;
    bootstrapWrite_ = nullptr;
    CloseHandle(job_);
    job_ = nullptr;
    return false;
  }

  SIZE_T attributeSize = 0;
  InitializeProcThreadAttributeList(nullptr, 1, 0, &attributeSize);
  std::vector<uint8_t> attributeMemory(attributeSize);

  STARTUPINFOEXW startupInfo{};
  startupInfo.StartupInfo.cb = sizeof(STARTUPINFOEXW);
  startupInfo.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
  startupInfo.StartupInfo.hStdInput = bootstrapRead_;
  startupInfo.StartupInfo.hStdOutput = logHandle_;
  startupInfo.StartupInfo.hStdError = logHandle_;
  startupInfo.lpAttributeList = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attributeMemory.data());

  if (!InitializeProcThreadAttributeList(startupInfo.lpAttributeList, 1, 0, &attributeSize)) {
    WriteStatus(L"InitializeProcThreadAttributeList failed");
    CloseHandle(logHandle_);
    CloseHandle(bootstrapRead_);
    CloseHandle(bootstrapWrite_);
    logHandle_ = nullptr;
    bootstrapRead_ = nullptr;
    bootstrapWrite_ = nullptr;
    CloseHandle(job_);
    job_ = nullptr;
    return false;
  }

  HANDLE inheritedHandles[] = { bootstrapRead_, logHandle_, logHandle_ };
  if (!UpdateProcThreadAttribute(
          startupInfo.lpAttributeList,
          0,
          PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
          inheritedHandles,
          sizeof(inheritedHandles),
          nullptr,
          nullptr)) {
    WriteStatus(L"UpdateProcThreadAttribute failed");
    DeleteProcThreadAttributeList(startupInfo.lpAttributeList);
    CloseHandle(logHandle_);
    CloseHandle(bootstrapRead_);
    CloseHandle(bootstrapWrite_);
    logHandle_ = nullptr;
    bootstrapRead_ = nullptr;
    bootstrapWrite_ = nullptr;
    CloseHandle(job_);
    job_ = nullptr;
    return false;
  }

  SetEnvironmentVariableW(L"LIGHTSYNC_NAMED_PIPE_NAME", pipeName_.c_str());
  SetEnvironmentVariableW(L"LIGHTSYNC_MODE", L"studio");

  std::wstring commandLine = QuoteArgument(nodeExe_.wstring()) + L" src/server.js";
  std::vector<wchar_t> commandLineBuffer(commandLine.begin(), commandLine.end());
  commandLineBuffer.push_back(L'\0');

  PROCESS_INFORMATION processInfo{};
  const BOOL created = CreateProcessW(
      nodeExe_.c_str(),
      commandLineBuffer.data(),
      nullptr,
      nullptr,
      TRUE,
      CREATE_SUSPENDED | CREATE_UNICODE_ENVIRONMENT,
      nullptr,
      engineDirectory_.c_str(),
      &startupInfo.StartupInfo,
      &processInfo);

  SetEnvironmentVariableW(L"LIGHTSYNC_NAMED_PIPE_NAME", nullptr);
  SetEnvironmentVariableW(L"LIGHTSYNC_MODE", nullptr);
  DeleteProcThreadAttributeList(startupInfo.lpAttributeList);

  if (!created) {
    wchar_t status[128]{};
    swprintf_s(status, L"CreateProcess failed: %lu", GetLastError());
    WriteStatus(status);
    CloseHandle(logHandle_);
    CloseHandle(bootstrapRead_);
    CloseHandle(bootstrapWrite_);
    logHandle_ = nullptr;
    bootstrapRead_ = nullptr;
    bootstrapWrite_ = nullptr;
    CloseHandle(job_);
    job_ = nullptr;
    return false;
  }

  process_ = processInfo.hProcess;
  thread_ = processInfo.hThread;
  WriteStatus(L"CreateProcess succeeded");

  if (!AssignProcessToJobObject(job_, process_)) {
    WriteStatus(L"AssignProcessToJobObject failed");
    TerminateProcess(process_, 1);
    CloseHandle(thread_);
    CloseHandle(process_);
    thread_ = nullptr;
    process_ = nullptr;
    CloseHandle(logHandle_);
    CloseHandle(bootstrapRead_);
    CloseHandle(bootstrapWrite_);
    logHandle_ = nullptr;
    bootstrapRead_ = nullptr;
    bootstrapWrite_ = nullptr;
    CloseHandle(job_);
    job_ = nullptr;
    return false;
  }
  WriteStatus(L"Job assignment succeeded");

  CloseHandle(bootstrapRead_);
  bootstrapRead_ = nullptr;
  if (!ipc_.Start(pipeName_, GetProcessId(process_))) {
    WriteStatus(L"Named pipe server failed");
    TerminateProcess(process_, 1);
    CloseHandle(thread_);
    CloseHandle(process_);
    thread_ = nullptr;
    process_ = nullptr;
    CloseHandle(bootstrapWrite_);
    bootstrapWrite_ = nullptr;
    CloseHandle(logHandle_);
    logHandle_ = nullptr;
    CloseHandle(job_);
    job_ = nullptr;
    return false;
  }
  WriteStatus(L"Named pipe server started");

  if (ResumeThread(thread_) == static_cast<DWORD>(-1)) {
    WriteStatus(L"ResumeThread failed");
    Stop();
    return false;
  }
  WriteStatus(L"Node thread resumed");
  if (!WriteBootstrap(bootstrapWrite_)) {
    WriteStatus(L"WriteBootstrap failed");
    Stop();
    return false;
  }
  WriteStatus(L"Bootstrap written");
  CloseHandle(bootstrapWrite_);
  bootstrapWrite_ = nullptr;
  const DWORD startupWait = WaitForSingleObject(process_, 3000);
  if (startupWait == WAIT_OBJECT_0) {
    DWORD exitCode = 0;
    GetExitCodeProcess(process_, &exitCode);
    wchar_t status[128]{};
    swprintf_s(status, L"Node exited during startup: %lu", exitCode);
    WriteStatus(status);
    running_ = false;
    return false;
  }
  if (startupWait == WAIT_TIMEOUT) {
    WriteStatus(L"Node remained running after bootstrap");
  }
  running_ = true;
  return true;
}

bool ProcessSupervisor::Running() const {
  if (!running_.load() || process_ == nullptr) {
    return false;
  }
  return WaitForSingleObject(process_, 0) == WAIT_TIMEOUT;
}

std::wstring ProcessSupervisor::PipeName() const {
  return pipeName_;
}

bool ProcessSupervisor::SendStop() {
  if (!Running()) return false;
  return ipc_.SendPriority(0x0003, 0, {});
}

bool ProcessSupervisor::SendRoomCommand(const std::wstring& roomId, const std::string& commandJson) {
  if (!Running()) return false;
  std::wstring unused = roomId;
  return ipc_.Send(0x1003, 0, std::vector<uint8_t>(commandJson.begin(), commandJson.end()));
}

void ProcessSupervisor::Stop() {
  ipc_.Stop();
  if (thread_) {
    CloseHandle(thread_);
    thread_ = nullptr;
  }
  if (process_) {
    TerminateProcess(process_, 1);
    WaitForSingleObject(process_, 500);
    CloseHandle(process_);
    process_ = nullptr;
  }
  if (bootstrapRead_) {
    CloseHandle(bootstrapRead_);
    bootstrapRead_ = nullptr;
  }
  if (bootstrapWrite_) {
    CloseHandle(bootstrapWrite_);
    bootstrapWrite_ = nullptr;
  }
  if (logHandle_) {
    CloseHandle(logHandle_);
    logHandle_ = nullptr;
  }
  if (job_) {
    CloseHandle(job_);
    job_ = nullptr;
  }
  running_ = false;
}

}  // namespace lightsync
