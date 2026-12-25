#include "platform/windows/window.h"

#include <dwmapi.h>
#include <windowsx.h>

#include <algorithm>
#include <utility>

#include "theme/design_tokens.h"

namespace lightsync {
namespace {

constexpr wchar_t kWindowClassName[] = L"LightSyncStudio.NativeWindow";
constexpr UINT_PTR kEngineStatusTimer = 1;
constexpr UINT_PTR kNavigationAnimationTimer = 2;
constexpr int kNavigationControlId = 1000;
constexpr int kShowShortcutId = 1010;
constexpr int kEffectsShortcutId = 1011;
constexpr int kAccessibilityTextId = 1012;
constexpr std::array<const wchar_t*, 7> kNavigationLabels{
    L"Home", L"Shows", L"Effects Studio", L"Music / Timeline",
    L"Audience", L"Diagnostics", L"Settings"};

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
  if (!renderer_.Create(hwnd_)) {
    return false;
  }
  if (!CreateAccessibleControls()) {
    MessageBoxW(hwnd_, L"LightSync Studio could not create its native navigation controls.",
        L"LightSync Studio", MB_OK | MB_ICONERROR);
    return false;
  }
  LayoutAccessibleControls();
  UpdateEngineStatus();
  if (engineStatusProvider_ != nullptr) {
    SetTimer(hwnd_, kEngineStatusTimer, 1000, nullptr);
  }
  return true;
}

bool Window::CreateAccessibleControls() {
  for (size_t index = 0; index < navigationButtons_.size(); ++index) {
    navigationButtons_[index] = CreateWindowExW(
        WS_EX_TRANSPARENT,
        L"BUTTON",
        kNavigationLabels[index],
        WS_CHILD | WS_TABSTOP | WS_VISIBLE | BS_OWNERDRAW | BS_NOTIFY,
        0,
        0,
        1,
        1,
        hwnd_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(kNavigationControlId + static_cast<int>(index))),
        GetModuleHandleW(nullptr),
        nullptr);
    if (navigationButtons_[index] == nullptr) {
      return false;
    }
  }
  showShortcut_ = CreateWindowExW(
      WS_EX_TRANSPARENT,
      L"BUTTON",
      L"Open Shows",
      WS_CHILD | WS_TABSTOP | WS_VISIBLE | BS_OWNERDRAW | BS_NOTIFY,
      0,
      0,
      1,
      1,
      hwnd_,
      reinterpret_cast<HMENU>(static_cast<INT_PTR>(kShowShortcutId)),
      GetModuleHandleW(nullptr),
      nullptr);
  effectsShortcut_ = CreateWindowExW(
      WS_EX_TRANSPARENT,
      L"BUTTON",
      L"Explore Effects",
      WS_CHILD | WS_TABSTOP | WS_VISIBLE | BS_OWNERDRAW | BS_NOTIFY,
      0,
      0,
      1,
      1,
      hwnd_,
      reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEffectsShortcutId)),
      GetModuleHandleW(nullptr),
      nullptr);
  accessibilityText_ = CreateWindowExW(
      WS_EX_TRANSPARENT,
      L"STATIC",
      L"Home workspace",
      WS_CHILD | WS_VISIBLE | SS_OWNERDRAW,
      0,
      0,
      1,
      1,
      hwnd_,
      reinterpret_cast<HMENU>(static_cast<INT_PTR>(kAccessibilityTextId)),
      GetModuleHandleW(nullptr),
      nullptr);
  return showShortcut_ != nullptr && effectsShortcut_ != nullptr && accessibilityText_ != nullptr;
}

void Window::LayoutAccessibleControls() {
  RECT rect{};
  GetClientRect(hwnd_, &rect);
  const float width = static_cast<float>(rect.right);
  const float height = static_cast<float>(rect.bottom);
  const bool compact = width < theme::kCompactBreakpoint;
  const float sidebarWidth = compact ? theme::kCompactSidebarWidth : theme::kSidebarWidth;
  const float navLeft = compact ? 10.0f : 16.0f;
  const float navRight = sidebarWidth - navLeft;
  for (size_t index = 0; index < navigationButtons_.size(); ++index) {
    SetWindowPos(navigationButtons_[index], nullptr,
        static_cast<int>(navLeft),
        static_cast<int>(theme::kNavigationY[index] - 7.0f),
        static_cast<int>(navRight - navLeft),
        static_cast<int>(theme::kNavigationRowHeight),
        SWP_NOACTIVATE | SWP_NOZORDER);
  }

  const bool home = renderer_.CurrentPage() == 0;
  ShowWindow(showShortcut_, home ? SW_SHOWNA : SW_HIDE);
  ShowWindow(effectsShortcut_, home ? SW_SHOWNA : SW_HIDE);
  if (home) {
    const float contentInset = compact ? theme::kCompactContentInset : theme::kContentInset;
    const float contentLeft = sidebarWidth + contentInset;
    const float contentRight = width - contentInset;
    const float contentWidth = contentRight - contentLeft;
    const float availableHeight = height - 122.0f - 30.0f;
    const float heroHeight = (std::min)(236.0f, (std::max)(184.0f, availableHeight * 0.43f));
    const float actionY = 122.0f + heroHeight - 64.0f;
    const float actionWidth = (std::min)(246.0f, (std::max)(180.0f, (contentWidth - 72.0f) * 0.34f));
    const int actionTop = static_cast<int>(actionY);
    const int actionLeft = static_cast<int>(contentLeft + 28.0f);
    SetWindowPos(showShortcut_, nullptr, actionLeft, actionTop,
        static_cast<int>(actionWidth), 46, SWP_NOACTIVATE | SWP_NOZORDER);
    SetWindowPos(effectsShortcut_, nullptr, actionLeft + static_cast<int>(actionWidth) + 12,
        actionTop, static_cast<int>(actionWidth), 46, SWP_NOACTIVATE | SWP_NOZORDER);
  }
  SetWindowPos(accessibilityText_, nullptr, 0, 0, 1, 1, SWP_NOACTIVATE | SWP_NOZORDER);
  const std::wstring summary = renderer_.AccessibleSummary();
  SetWindowTextW(accessibilityText_, summary.c_str());
  if (renderer_.NavigationAnimationActive()) {
    SetTimer(hwnd_, kNavigationAnimationTimer, 16, nullptr);
  }
}

void Window::ActivatePage(int page) {
  renderer_.SetPage(page);
  LayoutAccessibleControls();
  renderer_.SetKeyboardFocus(true);
  SetFocus(navigationButtons_[static_cast<size_t>(page)]);
  InvalidateRect(hwnd_, nullptr, FALSE);
}

void Window::Show() {
  if (hwnd_ != nullptr) {
    ShowWindow(hwnd_, SW_SHOW);
    UpdateWindow(hwnd_);
  }
}

bool Window::PreTranslateMessage(MSG& message) const {
  return hwnd_ != nullptr && IsDialogMessageW(hwnd_, &message) != FALSE;
}

void Window::SetEngineStatusProvider(std::function<bool()> provider) {
  engineStatusProvider_ = std::move(provider);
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
        if (navigationButtons_[0] != nullptr) {
          LayoutAccessibleControls();
        }
        InvalidateRect(hwnd_, nullptr, FALSE);
      }
      return 0;
    case WM_DPICHANGED:
      if (const auto* suggested = reinterpret_cast<const RECT*>(lParam); suggested != nullptr) {
        SetWindowPos(hwnd_, nullptr, suggested->left, suggested->top,
            suggested->right - suggested->left, suggested->bottom - suggested->top,
            SWP_NOACTIVATE | SWP_NOZORDER);
      }
      renderer_.Reset();
      InvalidateRect(hwnd_, nullptr, FALSE);
      return 0;
    case WM_LBUTTONUP: {
      const POINT point{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
      const int page = renderer_.PageAtPoint(point.x, point.y);
      if (page >= 0) {
        renderer_.SetPage(page);
        LayoutAccessibleControls();
        SetFocus(hwnd_);
        InvalidateRect(hwnd_, nullptr, FALSE);
      }
      return 0;
    }
    case WM_KEYDOWN:
      if (wParam == VK_TAB) {
        renderer_.NextPage((lParam & (1LL << 30)) != 0);
        LayoutAccessibleControls();
        InvalidateRect(hwnd_, nullptr, FALSE);
      } else if (wParam == VK_DOWN || wParam == VK_RIGHT) {
        renderer_.NextPage(false);
        LayoutAccessibleControls();
        InvalidateRect(hwnd_, nullptr, FALSE);
      } else if (wParam == VK_UP || wParam == VK_LEFT) {
        renderer_.NextPage(true);
        LayoutAccessibleControls();
        InvalidateRect(hwnd_, nullptr, FALSE);
      } else if (wParam == VK_HOME) {
        renderer_.SetPage(0);
        LayoutAccessibleControls();
        InvalidateRect(hwnd_, nullptr, FALSE);
      } else if (wParam == VK_END) {
        renderer_.SetPage(6);
        LayoutAccessibleControls();
        InvalidateRect(hwnd_, nullptr, FALSE);
      } else if (wParam == VK_RETURN || wParam == VK_SPACE) {
        InvalidateRect(hwnd_, nullptr, FALSE);
      }
      return 0;
    case WM_COMMAND: {
      const int controlId = LOWORD(wParam);
      const int notification = HIWORD(wParam);
      if (controlId >= kNavigationControlId && controlId < kNavigationControlId + 7) {
        const int page = controlId - kNavigationControlId;
        if (notification == BN_SETFOCUS) {
          renderer_.SetFocusedNavigation(page);
          renderer_.SetKeyboardFocus(true);
          InvalidateRect(hwnd_, nullptr, FALSE);
          return 0;
        }
        if (notification == BN_KILLFOCUS) {
          renderer_.SetKeyboardFocus(false);
          InvalidateRect(hwnd_, nullptr, FALSE);
          return 0;
        }
        if (notification == BN_CLICKED) {
          ActivatePage(page);
          return 0;
        }
      } else if (controlId == kShowShortcutId || controlId == kEffectsShortcutId) {
        if (notification == BN_SETFOCUS) {
          renderer_.SetFocusedHomeAction(controlId == kShowShortcutId ? 0 : 1);
          renderer_.SetKeyboardFocus(true);
          InvalidateRect(hwnd_, nullptr, FALSE);
          return 0;
        }
        if (notification == BN_KILLFOCUS) {
          renderer_.SetKeyboardFocus(false);
          InvalidateRect(hwnd_, nullptr, FALSE);
          return 0;
        }
        if (notification == BN_CLICKED) {
          ActivatePage(controlId == kShowShortcutId ? 1 : 2);
          return 0;
        }
      }
      return DefWindowProcW(hwnd_, message, wParam, lParam);
    }
    case WM_DRAWITEM: {
      const auto* item = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
      if (item != nullptr && (item->CtlType == ODT_BUTTON || item->CtlType == ODT_STATIC)) {
        return TRUE;
      }
      return FALSE;
    }
    case WM_SETFOCUS:
      renderer_.SetKeyboardFocus(true);
      InvalidateRect(hwnd_, nullptr, FALSE);
      return 0;
    case WM_KILLFOCUS:
      renderer_.SetKeyboardFocus(false);
      InvalidateRect(hwnd_, nullptr, FALSE);
      return 0;
    case WM_TIMER:
      if (wParam == kEngineStatusTimer) {
        UpdateEngineStatus();
      } else if (wParam == kNavigationAnimationTimer) {
        if (!renderer_.AdvanceNavigationAnimation()) {
          KillTimer(hwnd_, kNavigationAnimationTimer);
        }
        InvalidateRect(hwnd_, nullptr, FALSE);
      }
      return 0;
    case WM_GETMINMAXINFO: {
      auto* info = reinterpret_cast<MINMAXINFO*>(lParam);
      if (info != nullptr) {
        info->ptMinTrackSize.x = 860;
        info->ptMinTrackSize.y = 620;
      }
      return 0;
    }
    case WM_DESTROY:
      KillTimer(hwnd_, kEngineStatusTimer);
      KillTimer(hwnd_, kNavigationAnimationTimer);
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

void Window::UpdateEngineStatus() {
  if (!engineStatusProvider_) {
    return;
  }
  const bool running = engineStatusProvider_();
  if (running != renderer_.EngineRunning()) {
    renderer_.SetEngineRunning(running);
    LayoutAccessibleControls();
    InvalidateRect(hwnd_, nullptr, FALSE);
  }
}

}  // namespace lightsync
