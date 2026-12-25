#pragma once

#include "platform/windows/window.h"
#include "engine/process_supervisor.h"

namespace lightsync {

class Application {
public:
  Application();
  ~Application();

  Application(const Application&) = delete;
  Application& operator=(const Application&) = delete;

  int Run();

private:
  Window window_;
  ProcessSupervisor engine_;
};

}  // namespace lightsync
