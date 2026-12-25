#pragma once

#include <d2d1.h>
#include <d3d11.h>
#include <dcomp.h>
#include <dwrite.h>
#include <wrl/client.h>
#include <windows.h>

#include <string>

namespace lightsync {

class Renderer {
public:
  Renderer() = default;
  ~Renderer();

  Renderer(const Renderer&) = delete;
  Renderer& operator=(const Renderer&) = delete;

  bool Create(HWND hwnd);
  void Resize();
  void Reset();
  void Render();
  void Destroy();
  void SetPage(int page);
  bool AdvanceNavigationAnimation();
  bool NavigationAnimationActive() const;
  int CurrentPage() const;
  std::wstring AccessibleSummary() const;
  int PageAtPoint(int x, int y) const;
  void NextPage(bool backwards);
  void SetFocusedNavigation(int page);
  void SetFocusedHomeAction(int action);
  void SetEngineRunning(bool running);
  bool EngineRunning() const;
  void SetKeyboardFocus(bool focused);

private:
  bool CreateResources();
  float NavigationIndicatorTop() const;

  HWND hwnd_{nullptr};
  Microsoft::WRL::ComPtr<ID2D1Factory> d2dFactory_;
  Microsoft::WRL::ComPtr<ID2D1HwndRenderTarget> renderTarget_;
  Microsoft::WRL::ComPtr<IDWriteFactory> dwriteFactory_;
  Microsoft::WRL::ComPtr<IDWriteTextFormat> titleFormat_;
  Microsoft::WRL::ComPtr<IDWriteTextFormat> navFormat_;
  Microsoft::WRL::ComPtr<IDWriteTextFormat> bodyFormat_;
  Microsoft::WRL::ComPtr<IDWriteTextFormat> labelFormat_;
  Microsoft::WRL::ComPtr<ID3D11Device> d3dDevice_;
  Microsoft::WRL::ComPtr<IDCompositionDevice> dcompositionDevice_;
  Microsoft::WRL::ComPtr<IDCompositionTarget> dcompositionTarget_;
  Microsoft::WRL::ComPtr<IDCompositionVisual> dcompositionRoot_;
  int page_{0};
  float navigationAnimationFrom_{0.0f};
  float navigationAnimationTo_{0.0f};
  ULONGLONG navigationAnimationStartedAt_{0};
  bool navigationAnimationActive_{false};
  int focusedPage_{0};
  int focusedAction_{-1};
  bool engineRunning_{false};
  bool keyboardFocus_{false};
};

}  // namespace lightsync
