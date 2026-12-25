#include "platform/windows/window.h"

#include <dwmapi.h>
#include <windowsx.h>

namespace lightsync {
namespace {

constexpr wchar_t kWindowClassName[] = L"LightSyncStudio.NativeWindow";

}  // namespace

Window::Window() = default;

Window::~Window() {
  if (hwnd_ != nullptr) {
    DestroyWindow(hwnd_);
  }
}

bool Window::Create() {
  HINSTANCE instance = GetModuleHandleW(nullptr);

  WNDCLASSEXW windowClass{};
  windowClass.cbSize = sizeof(windowClass);
  windowClass.style = CS_HREDRAW | CS_VREDRAW;
  windowClass.lpfnWndProc = &Window::WndProc;
  windowClass.hInstance = instance;
  windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  windowClass.lpszClassName = kWindowClassName;
  windowClass.hIcon = LoadIconW(nullptr, IDI_APPLICATION);

  if (RegisterClassExW(&windowClass) == 0) {
    return false;
  }

  hwnd_ = CreateWindowExW(
      0,
      kWindowClassName,
      L"LightSync Studio",
      WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT,
      CW_USEDEFAULT,
      1440,
      900,
      nullptr,
      nullptr,
      instance,
      this);

  if (hwnd_ == nullptr) {
    return false;
  }

  BOOL darkTitle = TRUE;
  DwmSetWindowAttribute(hwnd_, DWMWA_USE_IMMERSIVE_DARK_MODE, &darkTitle, sizeof(darkTitle));
  return renderer_.Create(hwnd_);
}

void Window::Show() {
  if (hwnd_ != nullptr) {
    ShowWindow(hwnd_, SW_SHOW);
    UpdateWindow(hwnd_);
  }
}

LRESULT CALLBACK Window::WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
  Window* window = nullptr;

  if (message == WM_NCCREATE) {
    auto create = reinterpret_cast<CREATESTRUCTW*>(lParam);
    window = static_cast<Window*>(create->lpCreateParams);
    SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(window));
  } else {
    window = reinterpret_cast<Window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
  }

  if (window != nullptr) {
    window->hwnd_ = hwnd;
    return window->HandleMessage(message, wParam, lParam);
  }

  return DefWindowProcW(hwnd, message, wParam, lParam);
}

LRESULT Window::HandleMessage(UINT message, WPARAM wParam, LPARAM lParam) {
  switch (message) {
    case WM_PAINT:
      OnPaint();
      return 0;
    case WM_SIZE:
      if (wParam != SIZE_MINIMIZED) {
        renderer_.Resize();
      }
      return 0;
    case WM_DPICHANGED:
      renderer_.Reset();
      return 0;
    case WM_LBUTTONUP: {
      const POINT point{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
      if (point.x < 232) {
        const int page = (point.y - 104) / 64;
        if (page >= 0 && page < 7) {
          renderer_.SetPage(page);
          InvalidateRect(hwnd_, nullptr, FALSE);
        }
      }
      return 0;
    }
    case WM_KEYDOWN:
      if (wParam == VK_TAB) {
        renderer_.NextPage((lParam & (1LL << 30)) != 0);
        InvalidateRect(hwnd_, nullptr, FALSE);
      }
      return 0;
    case WM_DESTROY:
      renderer_.Destroy();
      PostQuitMessage(0);
      return 0;
    default:
      return DefWindowProcW(hwnd_, message, wParam, lParam);
  }
}

void Window::OnPaint() {
  PAINTSTRUCT paint{};
  BeginPaint(hwnd_, &paint);
  renderer_.Render();
  EndPaint(hwnd_, &paint);
  ValidateRect(hwnd_, nullptr);
}

}  // namespace lightsync
