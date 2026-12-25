#include "rendering/renderer.h"

namespace lightsync {
namespace {

const D2D1_COLOR_F kCanvas = D2D1::ColorF(0x090A0D);
const D2D1_COLOR_F kRail = D2D1::ColorF(0x101217);
const D2D1_COLOR_F kSurface = D2D1::ColorF(0x171A20);
const D2D1_COLOR_F kBorder = D2D1::ColorF(0x2A2E37);
const D2D1_COLOR_F kText = D2D1::ColorF(0xF4F5F7);
const D2D1_COLOR_F kMuted = D2D1::ColorF(0x9BA2AE);
const D2D1_COLOR_F kAccent = D2D1::ColorF(0x25C3E8);
const D2D1_COLOR_F kStop = D2D1::ColorF(0xFF4D67);

}  // namespace

Renderer::~Renderer() {
  Destroy();
}

bool Renderer::Create(HWND hwnd) {
  hwnd_ = hwnd;
  HRESULT hr = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, d2dFactory_.GetAddressOf());
  if (FAILED(hr)) {
    return false;
  }

  hr = DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
      reinterpret_cast<IUnknown**>(dwriteFactory_.GetAddressOf()));
  if (FAILED(hr)) {
    return false;
  }

  hr = dwriteFactory_->CreateTextFormat(
      L"Segoe UI Variable",
      nullptr,
      DWRITE_FONT_WEIGHT_SEMI_BOLD,
      DWRITE_FONT_STYLE_NORMAL,
      DWRITE_FONT_STRETCH_NORMAL,
      26.0f,
      L"en-us",
      titleFormat_.GetAddressOf());
  if (FAILED(hr)) {
    return false;
  }

  hr = dwriteFactory_->CreateTextFormat(
      L"Segoe UI",
      nullptr,
      DWRITE_FONT_WEIGHT_NORMAL,
      DWRITE_FONT_STYLE_NORMAL,
      DWRITE_FONT_STRETCH_NORMAL,
      14.0f,
      L"en-us",
      navFormat_.GetAddressOf());
  if (FAILED(hr)) {
    return false;
  }

  hr = dwriteFactory_->CreateTextFormat(
      L"Segoe UI",
      nullptr,
      DWRITE_FONT_WEIGHT_NORMAL,
      DWRITE_FONT_STYLE_NORMAL,
      DWRITE_FONT_STRETCH_NORMAL,
      12.0f,
      L"en-us",
      statusFormat_.GetAddressOf());
  if (FAILED(hr)) {
    return false;
  }

  D3D_FEATURE_LEVEL featureLevel{};
  hr = D3D11CreateDevice(
      nullptr,
      D3D_DRIVER_TYPE_HARDWARE,
      nullptr,
      D3D11_CREATE_DEVICE_BGRA_SUPPORT,
      nullptr,
      0,
      D3D11_SDK_VERSION,
      d3dDevice_.GetAddressOf(),
      &featureLevel,
      nullptr);
  if (SUCCEEDED(hr)) {
    hr = DCompositionCreateDevice3(d3dDevice_.Get(), __uuidof(IDCompositionDevice),
        reinterpret_cast<void**>(dcompositionDevice_.GetAddressOf()));
  }
  if (SUCCEEDED(hr)) {
    hr = dcompositionDevice_->CreateTargetForHwnd(hwnd_, TRUE, dcompositionTarget_.GetAddressOf());
  }
  if (SUCCEEDED(hr)) {
    hr = dcompositionDevice_->CreateVisual(dcompositionRoot_.GetAddressOf());
  }
  if (SUCCEEDED(hr)) {
    hr = dcompositionTarget_->SetRoot(dcompositionRoot_.Get());
  }

  return CreateResources();
}

bool Renderer::CreateResources() {
  if (renderTarget_) {
    return true;
  }

  RECT rect{};
  GetClientRect(hwnd_, &rect);
  D2D1_SIZE_U size = D2D1::SizeU(
      static_cast<UINT32>(rect.right - rect.left),
      static_cast<UINT32>(rect.bottom - rect.top));

  HRESULT hr = d2dFactory_->CreateHwndRenderTarget(
      D2D1::RenderTargetProperties(),
      D2D1::HwndRenderTargetProperties(hwnd_, size),
      renderTarget_.GetAddressOf());
  return SUCCEEDED(hr);
}

void Renderer::Resize() {
  if (renderTarget_) {
    RECT rect{};
    GetClientRect(hwnd_, &rect);
    renderTarget_->Resize(D2D1::SizeU(
        static_cast<UINT32>(rect.right - rect.left),
        static_cast<UINT32>(rect.bottom - rect.top)));
  }
  if (dcompositionDevice_) {
    dcompositionDevice_->Commit();
  }
}

void Renderer::Reset() {
  renderTarget_.Reset();
  CreateResources();
}

void Renderer::SetPage(int page) {
  page_ = page < 0 ? 0 : (page > 6 ? 6 : page);
}

void Renderer::NextPage(bool backwards) {
  page_ += backwards ? -1 : 1;
  if (page_ < 0) page_ = 6;
  if (page_ > 6) page_ = 0;
}

void Renderer::Render() {
  if (!CreateResources()) {
    return;
  }

  RECT rect{};
  GetClientRect(hwnd_, &rect);
  const float width = static_cast<float>(rect.right - rect.left);
  const float height = static_cast<float>(rect.bottom - rect.top);

  renderTarget_->BeginDraw();
  renderTarget_->Clear(kCanvas);

  Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> railBrush;
  Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> surfaceBrush;
  Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> borderBrush;
  Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> textBrush;
  Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> mutedBrush;
  Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> accentBrush;
  Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> stopBrush;

  renderTarget_->CreateSolidColorBrush(kRail, railBrush.GetAddressOf());
  renderTarget_->CreateSolidColorBrush(kSurface, surfaceBrush.GetAddressOf());
  renderTarget_->CreateSolidColorBrush(kBorder, borderBrush.GetAddressOf());
  renderTarget_->CreateSolidColorBrush(kText, textBrush.GetAddressOf());
  renderTarget_->CreateSolidColorBrush(kMuted, mutedBrush.GetAddressOf());
  renderTarget_->CreateSolidColorBrush(kAccent, accentBrush.GetAddressOf());
  renderTarget_->CreateSolidColorBrush(kStop, stopBrush.GetAddressOf());

  renderTarget_->FillRectangle(D2D1::RectF(0.0f, 0.0f, 232.0f, height), railBrush.Get());
  renderTarget_->DrawLine(D2D1::Point2F(231.5f, 0.0f), D2D1::Point2F(231.5f, height), borderBrush.Get(), 1.0f);

  D2D1_RECT_F titleRect = D2D1::RectF(28.0f, 26.0f, 204.0f, 64.0f);
  renderTarget_->DrawTextW(L"LIGHTSYNC", 9, titleFormat_.Get(), titleRect, textBrush.Get());

  const wchar_t* navigation[] = {
      L"Home", L"Shows", L"Effects Studio", L"Music / Timeline",
      L"Audience", L"Diagnostics", L"Settings"
  };
  for (int index = 0; index < 7; ++index) {
    const float top = 112.0f + index * 64.0f;
    if (index == page_) {
      renderTarget_->FillRectangle(D2D1::RectF(16.0f, top - 8.0f, 216.0f, top + 40.0f), surfaceBrush.Get());
      renderTarget_->FillRectangle(D2D1::RectF(16.0f, top - 8.0f, 20.0f, top + 40.0f), accentBrush.Get());
    }
    D2D1_RECT_F navRect = D2D1::RectF(36.0f, top, 210.0f, top + 28.0f);
    renderTarget_->DrawTextW(navigation[index], static_cast<UINT32>(wcslen(navigation[index])), navFormat_.Get(), navRect, index == page_ ? textBrush.Get() : mutedBrush.Get());
  }

  D2D1_RECT_F stopRect = D2D1::RectF(24.0f, height - 76.0f, 208.0f, height - 28.0f);
  renderTarget_->FillRoundedRectangle(D2D1::RoundedRect(stopRect, 10.0f, 10.0f), stopBrush.Get());
  renderTarget_->DrawTextW(L"STOP", 4, navFormat_.Get(), D2D1::RectF(84.0f, height - 61.0f, 148.0f, height - 37.0f), textBrush.Get());

  D2D1_RECT_F workspace = D2D1::RectF(272.0f, 44.0f, width - 40.0f, height - 40.0f);
  renderTarget_->FillRoundedRectangle(D2D1::RoundedRect(workspace, 18.0f, 18.0f), surfaceBrush.Get());
  renderTarget_->DrawRectangle(workspace, borderBrush.Get(), 1.0f);
  const wchar_t* titles[] = {
      L"Home", L"Shows", L"Effects Studio", L"Music / Timeline",
      L"Audience", L"Diagnostics", L"Settings"
  };
  const wchar_t* status[] = {
      L"Local engine ready", L"No active show", L"Create and preview effects",
      L"Audio timeline and cue planning", L"Waiting for an audience room",
      L"Engine and synchronization diagnostics", L"Sharing, audio, and preferences"
  };
  renderTarget_->DrawTextW(titles[page_], static_cast<UINT32>(wcslen(titles[page_])), titleFormat_.Get(), D2D1::RectF(308.0f, 76.0f, 760.0f, 112.0f), textBrush.Get());
  renderTarget_->DrawTextW(status[page_], static_cast<UINT32>(wcslen(status[page_])), statusFormat_.Get(), D2D1::RectF(308.0f, 122.0f, 760.0f, 148.0f), mutedBrush.Get());

  const HRESULT hr = renderTarget_->EndDraw();
  if (hr == D2DERR_RECREATE_TARGET) {
    renderTarget_.Reset();
  }
  if (dcompositionDevice_) {
    dcompositionDevice_->Commit();
  }
}

void Renderer::Destroy() {
  dcompositionRoot_.Reset();
  dcompositionTarget_.Reset();
  dcompositionDevice_.Reset();
  d3dDevice_.Reset();
  statusFormat_.Reset();
  navFormat_.Reset();
  titleFormat_.Reset();
  dwriteFactory_.Reset();
  renderTarget_.Reset();
  d2dFactory_.Reset();
  hwnd_ = nullptr;
}

}  // namespace lightsync
