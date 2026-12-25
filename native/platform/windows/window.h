#pragma once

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

private:
  static LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
  LRESULT HandleMessage(UINT message, WPARAM wParam, LPARAM lParam);
  void OnPaint();

  HWND hwnd_{nullptr};
  Renderer renderer_;
};

}  // namespace lightsync
