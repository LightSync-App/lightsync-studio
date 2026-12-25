#include "app/application.h"

namespace lightsync {

Application::Application() {
}

Application::~Application() = default;

int Application::Run() {
  engine_.Start();
  window_.SetEngineStatusProvider([this]() {
    return engine_.Running();
  });

  if (!window_.Create()) {
    return 1;
  }

  window_.Show();

  MSG message{};
  while (GetMessageW(&message, nullptr, 0, 0) > 0) {
    if (!window_.PreTranslateMessage(message)) {
      TranslateMessage(&message);
      DispatchMessageW(&message);
    }
  }

  return static_cast<int>(message.wParam);
}

}  // namespace lightsync
