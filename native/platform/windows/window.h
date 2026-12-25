#pragma once

#include <array>
#include <functional>
#include <windows.h>

#include "rendering/renderer.h"

namespace lightsync {

class Window {
public:
  Window();
  ~Window();

  Window(const Window&) = delete;
  Window& operator=(const Window&) = delete;

  bool Create();
  void Show();
  bool PreTranslateMessage(MSG& message) const;
  void SetEngineStatusProvider(std::function<bool()> provider);

private:
  static LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
  LRESULT HandleMessage(UINT message, WPARAM wParam, LPARAM lParam);
  void OnPaint();
  bool CreateAccessibleControls();
  void LayoutAccessibleControls();
  void ActivatePage(int page);
  void UpdateEngineStatus();

  HWND hwnd_{nullptr};
  Renderer renderer_;
  std::function<bool()> engineStatusProvider_;
  std::array<HWND, 7> navigationButtons_{};
  HWND showShortcut_{nullptr};
  HWND effectsShortcut_{nullptr};
  HWND accessibilityText_{nullptr};
};

}  // namespace lightsync
