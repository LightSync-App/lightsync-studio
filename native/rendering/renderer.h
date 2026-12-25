#pragma once

#include <d2d1.h>
#include <d3d11.h>
#include <dcomp.h>
#include <dwrite.h>
#include <wrl/client.h>
#include <windows.h>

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
  void NextPage(bool backwards);

private:
  bool CreateResources();

  HWND hwnd_{nullptr};
  Microsoft::WRL::ComPtr<ID2D1Factory> d2dFactory_;
  Microsoft::WRL::ComPtr<ID2D1HwndRenderTarget> renderTarget_;
  Microsoft::WRL::ComPtr<IDWriteFactory> dwriteFactory_;
  Microsoft::WRL::ComPtr<IDWriteTextFormat> titleFormat_;
  Microsoft::WRL::ComPtr<IDWriteTextFormat> navFormat_;
  Microsoft::WRL::ComPtr<IDWriteTextFormat> statusFormat_;
  Microsoft::WRL::ComPtr<ID3D11Device> d3dDevice_;
  Microsoft::WRL::ComPtr<IDCompositionDevice> dcompositionDevice_;
  Microsoft::WRL::ComPtr<IDCompositionTarget> dcompositionTarget_;
  Microsoft::WRL::ComPtr<IDCompositionVisual> dcompositionRoot_;
  int page_{0};
};

}  // namespace lightsync
