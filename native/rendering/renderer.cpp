/*
THESIS: Keep show intent and engine readiness legible before entering a workspace; refuse invented live metrics.
OWN-WORLD: Matte graphite layers, quiet instrument borders, Segoe UI Variable, amber for navigation and cyan only for a running process.
STORY: Operators see the local process state, choose a workspace, and can distinguish unavailable room controls from live state.
FIRST VIEWPORT: Grouped left rail; a large home action surface; two operational status panels; compact engine state in the rail.
FORM: A native stage-operator console with a compact-rail breakpoint and distinct, evidence-led workspace states.
*/

#include "rendering/renderer.h"

#include <algorithm>
#include <array>
#include <iterator>

#include "models/effect_sampler.h"
#include "theme/design_tokens.h"

namespace lightsync {
namespace {

constexpr std::array<const wchar_t*, 7> kNavigation{
    L"Home", L"Shows", L"Effects Studio", L"Music / Timeline",
    L"Audience", L"Diagnostics", L"Settings"};

D2D1_RECT_F Rect(float left, float top, float right, float bottom) {
  return D2D1::RectF(left, top, right, bottom);
}

void DrawText(
    ID2D1RenderTarget* target,
    const wchar_t* text,
    IDWriteTextFormat* format,
    const D2D1_RECT_F& bounds,
    ID2D1Brush* brush) {
  if (target == nullptr || text == nullptr || format == nullptr || brush == nullptr) {
    return;
  }
  target->DrawTextW(
      text,
      static_cast<UINT32>(wcslen(text)),
      format,
      bounds,
      brush,
      D2D1_DRAW_TEXT_OPTIONS_CLIP);
}

void DrawLine(
    ID2D1RenderTarget* target,
    ID2D1Brush* brush,
    float x1,
    float y1,
    float x2,
    float y2,
    float width = 1.0f) {
  target->DrawLine(D2D1::Point2F(x1, y1), D2D1::Point2F(x2, y2), brush, width);
}

void DrawPanel(ID2D1RenderTarget* target, ID2D1Brush* fill, ID2D1Brush* border,
               const D2D1_RECT_F& bounds, float radius = theme::kPanelRadius) {
  target->FillRoundedRectangle(D2D1::RoundedRect(bounds, radius, radius), fill);
  target->DrawRoundedRectangle(D2D1::RoundedRect(bounds, radius, radius), border, 1.0f);
}

void DrawDot(ID2D1RenderTarget* target, ID2D1Brush* brush, float x, float y, float radius = 4.0f) {
  target->FillEllipse(D2D1::Ellipse(D2D1::Point2F(x, y), radius, radius), brush);
}

void DrawNavigationGlyph(ID2D1RenderTarget* target, int page, float x, float y, ID2D1Brush* brush) {
  const float cx = x + 9.0f;
  const float cy = y + 10.0f;
  switch (page) {
    case 0:
      DrawLine(target, brush, cx - 7.0f, cy, cx, cy - 6.0f, 1.7f);
      DrawLine(target, brush, cx, cy - 6.0f, cx + 7.0f, cy, 1.7f);
      DrawLine(target, brush, cx - 5.0f, cy - 1.0f, cx - 5.0f, cy + 7.0f, 1.7f);
      DrawLine(target, brush, cx + 5.0f, cy - 1.0f, cx + 5.0f, cy + 7.0f, 1.7f);
      DrawLine(target, brush, cx - 5.0f, cy + 7.0f, cx + 5.0f, cy + 7.0f, 1.7f);
      break;
    case 1:
      target->DrawRoundedRectangle(D2D1::RoundedRect(Rect(cx - 6.0f, cy - 7.0f, cx + 6.0f, cy + 7.0f), 1.5f, 1.5f), brush, 1.5f);
      DrawLine(target, brush, cx - 3.5f, cy - 3.0f, cx + 3.5f, cy - 3.0f);
      DrawLine(target, brush, cx - 3.5f, cy, cx + 3.5f, cy);
      DrawLine(target, brush, cx - 3.5f, cy + 3.0f, cx + 1.0f, cy + 3.0f);
      break;
    case 2:
      target->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx - 4.0f, cy - 3.0f), 2.5f, 2.5f), brush, 1.7f);
      target->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx + 4.0f, cy - 3.0f), 2.5f, 2.5f), brush, 1.7f);
      target->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy + 4.0f), 2.5f, 2.5f), brush, 1.7f);
      DrawLine(target, brush, cx - 1.5f, cy - 1.5f, cx - 0.5f, cy + 1.5f);
      DrawLine(target, brush, cx + 1.5f, cy - 1.5f, cx + 0.5f, cy + 1.5f);
      break;
    case 3:
      DrawLine(target, brush, cx - 7.0f, cy + 1.0f, cx - 4.0f, cy + 1.0f, 1.7f);
      DrawLine(target, brush, cx - 4.0f, cy + 1.0f, cx - 1.0f, cy - 5.0f, 1.7f);
      DrawLine(target, brush, cx - 1.0f, cy - 5.0f, cx + 2.0f, cy + 5.0f, 1.7f);
      DrawLine(target, brush, cx + 2.0f, cy + 5.0f, cx + 5.0f, cy - 1.0f, 1.7f);
      DrawLine(target, brush, cx + 5.0f, cy - 1.0f, cx + 7.0f, cy - 1.0f, 1.7f);
      break;
    case 4:
      target->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy - 4.0f), 3.0f, 3.0f), brush, 1.7f);
      target->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx - 5.0f, cy + 5.0f), 2.5f, 2.5f), brush, 1.7f);
      target->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx + 5.0f, cy + 5.0f), 2.5f, 2.5f), brush, 1.7f);
      DrawLine(target, brush, cx - 2.0f, cy - 1.0f, cx - 4.0f, cy + 2.0f);
      DrawLine(target, brush, cx + 2.0f, cy - 1.0f, cx + 4.0f, cy + 2.0f);
      break;
    case 5:
      target->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), 6.0f, 6.0f), brush, 1.7f);
      DrawLine(target, brush, cx, cy, cx + 3.5f, cy - 3.0f, 1.7f);
      DrawLine(target, brush, cx, cy - 8.0f, cx, cy - 6.0f);
      DrawLine(target, brush, cx, cy + 6.0f, cx, cy + 8.0f);
      break;
    default:
      target->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), 5.0f, 5.0f), brush, 1.7f);
      target->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), 1.8f, 1.8f), brush, 1.7f);
      break;
  }
}

void DrawStatusPanel(
    ID2D1RenderTarget* target,
    ID2D1Brush* surface,
    ID2D1Brush* border,
    ID2D1Brush* text,
    ID2D1Brush* muted,
    IDWriteTextFormat* labelFormat,
    IDWriteTextFormat* headingFormat,
    IDWriteTextFormat* bodyFormat,
    const D2D1_RECT_F& panel,
    const wchar_t* label,
    const wchar_t* state,
    const wchar_t* details,
    ID2D1Brush* stateBrush) {
  DrawPanel(target, surface, border, panel, theme::kPanelRadius);
  DrawText(target, label, labelFormat, Rect(panel.left + 20.0f, panel.top + 16.0f,
      panel.right - 18.0f, panel.top + 35.0f), muted);
  DrawDot(target, stateBrush, panel.left + 24.0f, panel.top + 61.0f, 3.5f);
  DrawText(target, state, headingFormat, Rect(panel.left + 38.0f, panel.top + 45.0f,
      panel.right - 16.0f, panel.top + 77.0f), text);
  DrawLine(target, border, panel.left + 20.0f, panel.top + 91.0f,
      panel.right - 20.0f, panel.top + 91.0f);
  DrawText(target, details, bodyFormat, Rect(panel.left + 20.0f, panel.top + 104.0f,
      panel.right - 20.0f, panel.bottom - 16.0f), muted);
}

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

  hr = DWriteCreateFactory(
      DWRITE_FACTORY_TYPE_SHARED,
      __uuidof(IDWriteFactory),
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
      theme::kTitleFontSize,
      L"en-us",
      titleFormat_.GetAddressOf());
  if (FAILED(hr)) {
    return false;
  }
  titleFormat_->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);

  hr = dwriteFactory_->CreateTextFormat(
      L"Segoe UI Variable",
      nullptr,
      DWRITE_FONT_WEIGHT_SEMI_BOLD,
      DWRITE_FONT_STYLE_NORMAL,
      DWRITE_FONT_STRETCH_NORMAL,
      theme::kNavigationFontSize,
      L"en-us",
      navFormat_.GetAddressOf());
  if (FAILED(hr)) {
    return false;
  }
  navFormat_->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);

  hr = dwriteFactory_->CreateTextFormat(
      L"Segoe UI",
      nullptr,
      DWRITE_FONT_WEIGHT_NORMAL,
      DWRITE_FONT_STYLE_NORMAL,
      DWRITE_FONT_STRETCH_NORMAL,
      theme::kBodyFontSize,
      L"en-us",
      bodyFormat_.GetAddressOf());
  if (FAILED(hr)) {
    return false;
  }
  bodyFormat_->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP);

  hr = dwriteFactory_->CreateTextFormat(
      L"Segoe UI",
      nullptr,
      DWRITE_FONT_WEIGHT_SEMI_BOLD,
      DWRITE_FONT_STYLE_NORMAL,
      DWRITE_FONT_STRETCH_NORMAL,
      theme::kLabelFontSize,
      L"en-us",
      labelFormat_.GetAddressOf());
  if (FAILED(hr)) {
    return false;
  }
  labelFormat_->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);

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
    hr = DCompositionCreateDevice3(
        d3dDevice_.Get(),
        __uuidof(IDCompositionDevice),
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
  const UINT32 width = static_cast<UINT32>(rect.right - rect.left);
  const UINT32 height = static_cast<UINT32>(rect.bottom - rect.top);
  if (width == 0 || height == 0) {
    return false;
  }

  const HRESULT hr = d2dFactory_->CreateHwndRenderTarget(
      D2D1::RenderTargetProperties(),
      D2D1::HwndRenderTargetProperties(hwnd_, D2D1::SizeU(width, height)),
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
  const int nextPage = page < 0 ? 0 : (page > 6 ? 6 : page);
  if (nextPage != page_) {
    BOOL animationsEnabled = FALSE;
    const bool supportsAnimation = SystemParametersInfoW(
        SPI_GETCLIENTAREAANIMATION, 0, &animationsEnabled, 0) != FALSE;
    if (supportsAnimation && animationsEnabled != FALSE) {
      navigationAnimationFrom_ = NavigationIndicatorTop();
      navigationAnimationTo_ = theme::kNavigationY[static_cast<size_t>(nextPage)];
      navigationAnimationStartedAt_ = GetTickCount64();
      navigationAnimationActive_ = true;
    } else {
      navigationAnimationActive_ = false;
    }
  }
  page_ = nextPage;
  focusedPage_ = page_;
  focusedAction_ = -1;
}

bool Renderer::AdvanceNavigationAnimation() {
  if (!navigationAnimationActive_) {
    return false;
  }
  if (GetTickCount64() - navigationAnimationStartedAt_ >= theme::kNavigationAnimationDurationMs) {
    navigationAnimationActive_ = false;
    return false;
  }
  return true;
}

bool Renderer::NavigationAnimationActive() const {
  return navigationAnimationActive_;
}

float Renderer::NavigationIndicatorTop() const {
  if (!navigationAnimationActive_) {
    return theme::kNavigationY[static_cast<size_t>(page_)];
  }
  const ULONGLONG elapsed = GetTickCount64() - navigationAnimationStartedAt_;
  const float progress = (std::min)(
      1.0f, static_cast<float>(elapsed) / static_cast<float>(theme::kNavigationAnimationDurationMs));
  const float eased = 1.0f - (1.0f - progress) * (1.0f - progress);
  return navigationAnimationFrom_ + (navigationAnimationTo_ - navigationAnimationFrom_) * eased;
}

int Renderer::CurrentPage() const {
  return page_;
}

std::wstring Renderer::AccessibleSummary() const {
  switch (page_) {
    case 0:
      return engineRunning_
          ? L"Home. The local Node engine process is running. Audience room state is not exposed to this window. Emergency stop is not routed from the native UI. Open Shows or Explore Effects."
          : L"Home. The local Node engine process is not running. Audience room state is not exposed to this window. Emergency stop is not routed from the native UI. Open Shows or Explore Effects.";
    case 1:
      return L"Shows. The local show repository is not connected to this native view. No show records, counts, or sample shows are displayed.";
    case 2: {
      std::wstring summary = L"Effects Studio. Native sampler supports: ";
      const auto& effects = SupportedEffectIds();
      for (size_t index = 0; index < effects.size(); ++index) {
        if (index > 0) {
          summary += L", ";
        }
        summary.append(effects[index].begin(), effects[index].end());
      }
      summary += L". Editing, preview, and live control are not connected to this page.";
      return summary;
    }
    case 3:
      return L"Music and Timeline. No native audio capture device state or cue timeline data is available.";
    case 4:
      return L"Audience. Room creation, join address, participant count, and torch state are not connected to this native view.";
    case 5:
      return engineRunning_
          ? L"Diagnostics. The supervised Node process is running. Pipe authentication and room health are not reported to the UI."
          : L"Diagnostics. The supervised Node process is not running. Pipe authentication and room health are not reported to the UI.";
    default:
      return L"Settings. The Node engine is supervised locally. Live rooms remain in memory and end when the desktop application closes. Editable native preferences are not available.";
  }
}

void Renderer::SetEngineRunning(bool running) {
  engineRunning_ = running;
}

bool Renderer::EngineRunning() const {
  return engineRunning_;
}

void Renderer::SetKeyboardFocus(bool focused) {
  keyboardFocus_ = focused;
}

void Renderer::SetFocusedNavigation(int page) {
  focusedPage_ = page < 0 ? 0 : (page > 6 ? 6 : page);
  focusedAction_ = -1;
}

void Renderer::SetFocusedHomeAction(int action) {
  focusedAction_ = action < 0 ? -1 : (action > 1 ? 1 : action);
  if (focusedAction_ == 0) {
    focusedPage_ = 1;
  } else if (focusedAction_ == 1) {
    focusedPage_ = 2;
  }
}

int Renderer::PageAtPoint(int x, int y) const {
  RECT rect{};
  GetClientRect(hwnd_, &rect);
  const bool compact = static_cast<float>(rect.right) < theme::kCompactBreakpoint;
  const float sidebarWidth = compact ? theme::kCompactSidebarWidth : theme::kSidebarWidth;
  if (static_cast<float>(x) >= sidebarWidth) {
    if (page_ == 0) {
      const float width = static_cast<float>(rect.right);
      const float height = static_cast<float>(rect.bottom);
      const float contentInset = compact ? theme::kCompactContentInset : theme::kContentInset;
      const float contentLeft = sidebarWidth + contentInset;
      const float contentRight = width - contentInset;
      const float contentWidth = contentRight - contentLeft;
      const float availableHeight = height - 122.0f - 30.0f;
      const float heroHeight = (std::min)(236.0f, (std::max)(184.0f, availableHeight * 0.43f));
      const float actionTop = 122.0f + heroHeight - 64.0f;
      if (static_cast<float>(y) >= actionTop && static_cast<float>(y) < actionTop + 46.0f
          && static_cast<float>(x) >= contentLeft + 28.0f && contentWidth > 520.0f) {
        const float columnWidth = (contentWidth - theme::kSpacingSm) / 2.0f;
        const float relativeX = static_cast<float>(x) - contentLeft - 28.0f;
        if (relativeX < columnWidth) {
          return 1;
        }
        if (relativeX < columnWidth * 2.0f + theme::kSpacingSm) {
          return 2;
        }
      }
    }
    return -1;
  }

  for (size_t index = 0; index < theme::kNavigationY.size(); ++index) {
    if (static_cast<float>(y) >= theme::kNavigationY[index] - 7.0f
        && static_cast<float>(y) < theme::kNavigationY[index] + theme::kNavigationRowHeight - 7.0f) {
      return static_cast<int>(index);
    }
  }
  return -1;
}

void Renderer::NextPage(bool backwards) {
  int nextPage = page_ + (backwards ? -1 : 1);
  if (nextPage < 0) nextPage = 6;
  if (nextPage > 6) nextPage = 0;
  SetPage(nextPage);
}

void Renderer::Render() {
  if (!CreateResources()) {
    return;
  }

  RECT rect{};
  GetClientRect(hwnd_, &rect);
  const float width = static_cast<float>(rect.right - rect.left);
  const float height = static_cast<float>(rect.bottom - rect.top);
  if (width <= 0.0f || height <= 0.0f) {
    return;
  }

  Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> canvasBrush;
  Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> railBrush;
  Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> surfaceBrush;
  Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> raisedBrush;
  Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> borderBrush;
  Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> textBrush;
  Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> mutedBrush;
  Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> quietBrush;
  Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> accentBrush;
  Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> accentWashBrush;
  Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> cyanBrush;
  Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> dangerBrush;
  Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> focusBrush;

  renderTarget_->CreateSolidColorBrush(theme::kCanvas, canvasBrush.GetAddressOf());
  renderTarget_->CreateSolidColorBrush(theme::kRail, railBrush.GetAddressOf());
  renderTarget_->CreateSolidColorBrush(theme::kSurface, surfaceBrush.GetAddressOf());
  renderTarget_->CreateSolidColorBrush(theme::kRaised, raisedBrush.GetAddressOf());
  renderTarget_->CreateSolidColorBrush(theme::kBorder, borderBrush.GetAddressOf());
  renderTarget_->CreateSolidColorBrush(theme::kText, textBrush.GetAddressOf());
  renderTarget_->CreateSolidColorBrush(theme::kMuted, mutedBrush.GetAddressOf());
  renderTarget_->CreateSolidColorBrush(theme::kQuiet, quietBrush.GetAddressOf());
  renderTarget_->CreateSolidColorBrush(theme::kAccent, accentBrush.GetAddressOf());
  renderTarget_->CreateSolidColorBrush(theme::kAccentWash, accentWashBrush.GetAddressOf());
  renderTarget_->CreateSolidColorBrush(theme::kSignal, cyanBrush.GetAddressOf());
  renderTarget_->CreateSolidColorBrush(theme::kDanger, dangerBrush.GetAddressOf());
  renderTarget_->CreateSolidColorBrush(theme::kFocus, focusBrush.GetAddressOf());

  renderTarget_->BeginDraw();
  renderTarget_->Clear(theme::kCanvas);
  renderTarget_->FillRectangle(Rect(0.0f, 0.0f, width, height), canvasBrush.Get());

  const bool compact = width < theme::kCompactBreakpoint;
  const float sidebarWidth = compact ? theme::kCompactSidebarWidth : theme::kSidebarWidth;
  const float contentInset = compact ? theme::kCompactContentInset : theme::kContentInset;
  const float contentLeft = sidebarWidth + contentInset;
  const float contentRight = width - contentInset;
  const float contentWidth = contentRight - contentLeft;

  renderTarget_->FillRectangle(Rect(0.0f, 0.0f, sidebarWidth, height), railBrush.Get());
  DrawLine(renderTarget_.Get(), borderBrush.Get(), sidebarWidth - 0.5f, 0.0f, sidebarWidth - 0.5f, height);

  const float brandX = compact ? 23.0f : 28.0f;
  const float brandY = 26.0f;
  renderTarget_->FillRoundedRectangle(
      D2D1::RoundedRect(Rect(brandX, brandY, brandX + 30.0f, brandY + 30.0f),
          theme::kControlRadius, theme::kControlRadius),
      accentWashBrush.Get());
  DrawLine(renderTarget_.Get(), accentBrush.Get(), brandX + 8.0f, brandY + 20.0f, brandX + 8.0f, brandY + 10.0f, 2.2f);
  DrawLine(renderTarget_.Get(), accentBrush.Get(), brandX + 14.0f, brandY + 20.0f, brandX + 14.0f, brandY + 6.0f, 2.2f);
  DrawLine(renderTarget_.Get(), accentBrush.Get(), brandX + 20.0f, brandY + 20.0f, brandX + 20.0f, brandY + 13.0f, 2.2f);
  if (!compact) {
    DrawText(renderTarget_.Get(), L"LIGHTSYNC", navFormat_.Get(), Rect(70.0f, 25.0f, 204.0f, 47.0f), textBrush.Get());
    DrawText(renderTarget_.Get(), L"STUDIO", labelFormat_.Get(), Rect(71.0f, 49.0f, 160.0f, 66.0f), mutedBrush.Get());
  }

  const wchar_t* groups[] = {L"STUDIO", L"BUILD", L"LIVE", L"SYSTEM"};
  const float groupY[] = {102.0f, 226.0f, 350.0f, 428.0f};
  for (size_t group = 0; group < std::size(groups); ++group) {
    if (!compact) {
      DrawText(renderTarget_.Get(), groups[group], labelFormat_.Get(),
          Rect(29.0f, groupY[group], sidebarWidth - 20.0f, groupY[group] + 16.0f), quietBrush.Get());
    }
  }

  for (size_t index = 0; index < kNavigation.size(); ++index) {
    const float top = theme::kNavigationY[index];
    const float left = compact ? 10.0f : 16.0f;
    const float right = sidebarWidth - (compact ? 10.0f : 16.0f);
    if (index == 0) {
      const float indicatorTop = NavigationIndicatorTop();
      const D2D1_RECT_F activeRow = Rect(left, indicatorTop - 7.0f, right,
          indicatorTop + theme::kNavigationRowHeight - 7.0f);
      renderTarget_->FillRoundedRectangle(
          D2D1::RoundedRect(activeRow, theme::kControlRadius, theme::kControlRadius),
          accentWashBrush.Get());
      renderTarget_->FillRoundedRectangle(
          D2D1::RoundedRect(Rect(left, indicatorTop + 3.0f, left + 2.0f, indicatorTop + 27.0f),
              1.0f, 1.0f),
          accentBrush.Get());
    }
    if (keyboardFocus_ && focusedAction_ < 0 && static_cast<int>(index) == focusedPage_) {
      renderTarget_->DrawRoundedRectangle(
          D2D1::RoundedRect(Rect(left + 1.0f, top - 6.0f, right - 1.0f, top + 36.0f),
              theme::kFocusRadius, theme::kFocusRadius),
          focusBrush.Get(),
          1.0f);
    }
    ID2D1Brush* navBrush = static_cast<int>(index) == page_ ? accentBrush.Get() : mutedBrush.Get();
    DrawNavigationGlyph(renderTarget_.Get(), static_cast<int>(index), compact ? 23.0f : 27.0f, top + 1.0f, navBrush);
    if (!compact) {
      DrawText(renderTarget_.Get(), kNavigation[index], navFormat_.Get(),
          Rect(54.0f, top, sidebarWidth - 20.0f, top + 29.0f),
          static_cast<int>(index) == page_ ? textBrush.Get() : mutedBrush.Get());
    }
  }

  const float footerTop = height - 112.0f;
  DrawLine(renderTarget_.Get(), borderBrush.Get(), compact ? 15.0f : 24.0f, footerTop, sidebarWidth - (compact ? 15.0f : 24.0f), footerTop);
  DrawDot(renderTarget_.Get(), engineRunning_ ? cyanBrush.Get() : quietBrush.Get(), compact ? 38.0f : 34.0f, footerTop + 28.0f);
  if (!compact) {
    DrawText(renderTarget_.Get(), L"ENGINE PROCESS", labelFormat_.Get(),
        Rect(47.0f, footerTop + 18.0f, sidebarWidth - 18.0f, footerTop + 34.0f), mutedBrush.Get());
    DrawText(renderTarget_.Get(), engineRunning_ ? L"RUNNING" : L"NOT RUNNING",
        bodyFormat_.Get(), Rect(47.0f, footerTop + 40.0f, sidebarWidth - 18.0f, footerTop + 64.0f),
        engineRunning_ ? textBrush.Get() : mutedBrush.Get());
    DrawText(renderTarget_.Get(), L"Room state not connected", labelFormat_.Get(),
        Rect(25.0f, height - 27.0f, sidebarWidth - 20.0f, height - 10.0f), quietBrush.Get());
  }

  DrawText(renderTarget_.Get(), kNavigation[page_], titleFormat_.Get(),
      Rect(contentLeft, 29.0f, contentRight - 240.0f, 72.0f), textBrush.Get());
  DrawText(renderTarget_.Get(), L"LIGHTSYNC STUDIO  /  LOCAL WORKSPACE", labelFormat_.Get(),
      Rect(contentLeft, 77.0f, contentRight, 96.0f), mutedBrush.Get());

  const float badgeWidth = 176.0f;
  const D2D1_RECT_F badge = Rect(contentRight - badgeWidth, 38.0f, contentRight, 70.0f);
  renderTarget_->FillRoundedRectangle(  D2D1::RoundedRect(badge, theme::kControlRadius, theme::kControlRadius), surfaceBrush.Get());
  renderTarget_->DrawRoundedRectangle(
  D2D1::RoundedRect(badge, theme::kControlRadius, theme::kControlRadius), borderBrush.Get(), 1.0f);
  DrawDot(renderTarget_.Get(), engineRunning_ ? cyanBrush.Get() : quietBrush.Get(), badge.left + 17.0f, badge.top + 16.0f);
  DrawText(renderTarget_.Get(), engineRunning_ ? L"ENGINE STARTED" : L"ENGINE NOT RUNNING",
      labelFormat_.Get(), Rect(badge.left + 31.0f, badge.top + 7.0f, badge.right - 10.0f, badge.bottom - 5.0f),
      engineRunning_ ? textBrush.Get() : mutedBrush.Get());

  const float top = 122.0f;
  const float availableHeight = height - top - 30.0f;
  switch (page_) {
    case 0: {
      const float heroHeight = (std::min)(236.0f, (std::max)(184.0f, availableHeight * 0.43f));
      const D2D1_RECT_F hero = Rect(contentLeft, top, contentRight, top + heroHeight);
      DrawPanel(renderTarget_.Get(), surfaceBrush.Get(), borderBrush.Get(), hero, theme::kHeroRadius);
      DrawText(renderTarget_.Get(), L"Make the next show deliberate.",
          titleFormat_.Get(), Rect(contentLeft + 27.0f, top + 25.0f,
              contentRight - 28.0f, top + 70.0f), textBrush.Get());
      DrawText(renderTarget_.Get(),
          L"Explore show and effect tools, and see which local engine and room controls are connected.",
          bodyFormat_.Get(), Rect(contentLeft + 28.0f, top + 78.0f,
              contentRight - 28.0f, top + 124.0f), mutedBrush.Get());

      const float actionY = top + heroHeight - 64.0f;
      const float actionWidth = (std::min)(246.0f, (std::max)(180.0f, (contentWidth - 72.0f) * 0.34f));
      const D2D1_RECT_F showsAction = Rect(contentLeft + 28.0f, actionY,
          contentLeft + 28.0f + actionWidth, actionY + 46.0f);
      const D2D1_RECT_F effectsAction = Rect(showsAction.right + 12.0f, actionY,
          showsAction.right + 12.0f + actionWidth, actionY + 46.0f);
      renderTarget_->FillRoundedRectangle(D2D1::RoundedRect(showsAction, theme::kControlRadius, theme::kControlRadius), accentBrush.Get());
      renderTarget_->FillRoundedRectangle(D2D1::RoundedRect(effectsAction, theme::kControlRadius, theme::kControlRadius), raisedBrush.Get());
      renderTarget_->DrawRoundedRectangle(D2D1::RoundedRect(effectsAction, theme::kControlRadius, theme::kControlRadius), borderBrush.Get(), 1.0f);
      if (keyboardFocus_ && focusedAction_ == 0) {
        renderTarget_->DrawRoundedRectangle(D2D1::RoundedRect(showsAction, theme::kControlRadius, theme::kControlRadius), focusBrush.Get(), 1.5f);
      } else if (keyboardFocus_ && focusedAction_ == 1) {
        renderTarget_->DrawRoundedRectangle(D2D1::RoundedRect(effectsAction, theme::kControlRadius, theme::kControlRadius), focusBrush.Get(), 1.5f);
      }
      DrawText(renderTarget_.Get(), L"Open Shows", navFormat_.Get(),
          Rect(showsAction.left + 17.0f, showsAction.top + 9.0f, showsAction.right - 12.0f, showsAction.bottom - 7.0f),
          canvasBrush.Get());
      DrawText(renderTarget_.Get(), L"Explore Effects", navFormat_.Get(),
          Rect(effectsAction.left + 17.0f, effectsAction.top + 9.0f, effectsAction.right - 12.0f, effectsAction.bottom - 7.0f),
          textBrush.Get());
      const float lowerTop = top + heroHeight + theme::kSpacingMd;
      const float lowerHeight = (std::max)(92.0f, height - lowerTop - 30.0f);
      const float columnGap = theme::kSpacingSm;
      const float columnWidth = (contentWidth - columnGap) / 2.0f;
      const D2D1_RECT_F enginePanel = Rect(contentLeft, lowerTop,
          contentLeft + columnWidth, lowerTop + lowerHeight);
      const D2D1_RECT_F roomPanel = Rect(enginePanel.right + columnGap, lowerTop,
          contentRight, lowerTop + lowerHeight);
      DrawPanel(renderTarget_.Get(), surfaceBrush.Get(), borderBrush.Get(), enginePanel);
      DrawPanel(renderTarget_.Get(), surfaceBrush.Get(), borderBrush.Get(), roomPanel);
      DrawText(renderTarget_.Get(), L"Local engine", navFormat_.Get(),
          Rect(enginePanel.left + 20.0f, enginePanel.top + 16.0f, enginePanel.right - 16.0f, enginePanel.top + 38.0f),
          textBrush.Get());
      DrawDot(renderTarget_.Get(), engineRunning_ ? cyanBrush.Get() : quietBrush.Get(),
          enginePanel.left + 24.0f, enginePanel.top + 59.0f);
      DrawText(renderTarget_.Get(), engineRunning_ ? L"Node process is running" : L"Node process is not running",
          bodyFormat_.Get(), Rect(enginePanel.left + 39.0f, enginePanel.top + 47.0f,
              enginePanel.right - 14.0f, enginePanel.top + 73.0f), mutedBrush.Get());
      DrawText(renderTarget_.Get(), L"Audience room state is not exposed to this window.",
          bodyFormat_.Get(), Rect(roomPanel.left + 20.0f, roomPanel.top + 44.0f,
              roomPanel.right - 18.0f, roomPanel.top + 88.0f), mutedBrush.Get());
      DrawText(renderTarget_.Get(), L"Show control", navFormat_.Get(),
          Rect(roomPanel.left + 20.0f, roomPanel.top + 16.0f, roomPanel.right - 18.0f, roomPanel.top + 38.0f),
          textBrush.Get());
      DrawDot(renderTarget_.Get(), dangerBrush.Get(), roomPanel.left + 24.0f, roomPanel.top + 111.0f, 3.5f);
      DrawText(renderTarget_.Get(), L"Emergency stop isn't routed from the native UI.",
          bodyFormat_.Get(), Rect(roomPanel.left + 39.0f, roomPanel.top + 99.0f,
              roomPanel.right - 18.0f, roomPanel.top + 139.0f), mutedBrush.Get());
      break;
    }
    case 1: {
      const float panelHeight = (std::min)(396.0f, availableHeight);
      const D2D1_RECT_F panel = Rect(contentLeft, top, contentRight, top + panelHeight);
      DrawPanel(renderTarget_.Get(), surfaceBrush.Get(), borderBrush.Get(), panel);
      DrawText(renderTarget_.Get(), L"SHOW WORKSPACE", labelFormat_.Get(),
          Rect(panel.left + 22.0f, panel.top + 18.0f, panel.right - 22.0f, panel.top + 38.0f),
          mutedBrush.Get());
      DrawLine(renderTarget_.Get(), borderBrush.Get(), panel.left + 20.0f, panel.top + 52.0f,
          panel.right - 20.0f, panel.top + 52.0f);
      const float columnOne = panel.left + theme::kSpacingMd;
      const float columnTwo = panel.left + contentWidth * 0.57f;
      const float columnThree = panel.left + contentWidth * 0.79f;
      DrawText(renderTarget_.Get(), L"SHOW NAME", labelFormat_.Get(),
          Rect(columnOne, panel.top + 68.0f, columnTwo - 12.0f, panel.top + 87.0f), quietBrush.Get());
      DrawText(renderTarget_.Get(), L"UPDATED", labelFormat_.Get(),
          Rect(columnTwo, panel.top + 68.0f, columnThree - 8.0f, panel.top + 87.0f), quietBrush.Get());
      DrawText(renderTarget_.Get(), L"STATE", labelFormat_.Get(),
          Rect(columnThree, panel.top + 68.0f, panel.right - 20.0f, panel.top + 87.0f), quietBrush.Get());
      DrawLine(renderTarget_.Get(), borderBrush.Get(), panel.left + 20.0f, panel.top + 98.0f,
          panel.right - 20.0f, panel.top + 98.0f);
      DrawText(renderTarget_.Get(), L"Show data has not been loaded into this workspace.",
          navFormat_.Get(), Rect(panel.left + 24.0f, panel.top + 142.0f,
              panel.right - 24.0f, panel.top + 174.0f), textBrush.Get());
      DrawText(renderTarget_.Get(), L"The local repository is not connected to this native view. No rows or sample shows are being implied.",
          bodyFormat_.Get(), Rect(panel.left + 24.0f, panel.top + 183.0f,
              panel.right - 24.0f, panel.top + 238.0f), mutedBrush.Get());
      DrawDot(renderTarget_.Get(), quietBrush.Get(), panel.left + 27.0f, panel.top + 278.0f);
      DrawText(renderTarget_.Get(), L"Repository status unavailable",
          bodyFormat_.Get(), Rect(panel.left + 41.0f, panel.top + 264.0f,
              panel.right - 20.0f, panel.top + 292.0f), mutedBrush.Get());
      break;
    }
    case 2: {
      const D2D1_RECT_F panel = Rect(contentLeft, top, contentRight, top + (std::min)(418.0f, availableHeight));
      DrawPanel(renderTarget_.Get(), surfaceBrush.Get(), borderBrush.Get(), panel);
      DrawText(renderTarget_.Get(), L"NATIVE SAMPLER VOCABULARY", labelFormat_.Get(),
          Rect(panel.left + 22.0f, panel.top + 18.0f, panel.right - 22.0f, panel.top + 38.0f),
          mutedBrush.Get());
      DrawText(renderTarget_.Get(), L"Supported effect IDs", navFormat_.Get(),
          Rect(panel.left + 22.0f, panel.top + 45.0f, panel.right - 22.0f, panel.top + 70.0f),
          textBrush.Get());
      const float columnWidth = (contentWidth - 48.0f) / 3.0f;
      const auto& effects = SupportedEffectIds();
      for (size_t index = 0; index < effects.size(); ++index) {
        const size_t column = index / 6;
        const size_t row = index % 6;
        const float x = panel.left + 22.0f + static_cast<float>(column) * columnWidth;
        const float y = panel.top + 88.0f + static_cast<float>(row) * 38.0f;
        const std::wstring label(effects[index].begin(), effects[index].end());
        DrawDot(renderTarget_.Get(), accentBrush.Get(), x + 4.0f, y + 11.0f, 2.5f);
        DrawText(renderTarget_.Get(), label.c_str(), bodyFormat_.Get(),
            Rect(x + 14.0f, y, x + columnWidth - 8.0f, y + 24.0f), mutedBrush.Get());
      }
      DrawLine(renderTarget_.Get(), borderBrush.Get(), panel.left + 22.0f, panel.bottom - 57.0f,
          panel.right - 22.0f, panel.bottom - 57.0f);
      DrawText(renderTarget_.Get(), L"Editing, preview, and live control are not connected to this page.",
          bodyFormat_.Get(), Rect(panel.left + 22.0f, panel.bottom - 46.0f,
              panel.right - 22.0f, panel.bottom - 18.0f), mutedBrush.Get());
      break;
    }
    case 3: {
      const float gap = theme::kSpacingSm;
      const float columnWidth = (contentWidth - gap) / 2.0f;
      const float panelHeight = (std::min)(218.0f, availableHeight);
      const D2D1_RECT_F sourcePanel = Rect(contentLeft, top, contentLeft + columnWidth, top + panelHeight);
      const D2D1_RECT_F timelinePanel = Rect(sourcePanel.right + gap, top, contentRight, top + panelHeight);
      DrawStatusPanel(renderTarget_.Get(), surfaceBrush.Get(), borderBrush.Get(), textBrush.Get(),
          mutedBrush.Get(), labelFormat_.Get(), navFormat_.Get(), bodyFormat_.Get(), sourcePanel,
          L"AUDIO INPUT", L"Not connected",
          L"No native capture device state is available to display.", quietBrush.Get());
      DrawStatusPanel(renderTarget_.Get(), surfaceBrush.Get(), borderBrush.Get(), textBrush.Get(),
          mutedBrush.Get(), labelFormat_.Get(), navFormat_.Get(), bodyFormat_.Get(), timelinePanel,
          L"CUE TIMELINE", L"No cue data",
          L"Timeline editing has not been connected to the native workspace.", quietBrush.Get());
      break;
    }
    case 4: {
      const float gap = theme::kSpacingSm;
      const float mainWidth = contentWidth * 0.62f;
      const float panelHeight = (std::min)(250.0f, availableHeight);
      const D2D1_RECT_F roomPanel = Rect(contentLeft, top, contentLeft + mainWidth - gap, top + panelHeight);
      const D2D1_RECT_F audiencePanel = Rect(roomPanel.right + gap, top, contentRight, top + panelHeight);
      DrawStatusPanel(renderTarget_.Get(), surfaceBrush.Get(), borderBrush.Get(), textBrush.Get(),
          mutedBrush.Get(), labelFormat_.Get(), navFormat_.Get(), bodyFormat_.Get(), roomPanel,
          L"ROOM ACCESS", L"Unavailable in this view",
          L"No room ID or join address has been retrieved by the native shell.", quietBrush.Get());
      DrawStatusPanel(renderTarget_.Get(), surfaceBrush.Get(), borderBrush.Get(), textBrush.Get(),
          mutedBrush.Get(), labelFormat_.Get(), navFormat_.Get(), bodyFormat_.Get(), audiencePanel,
          L"AUDIENCE OUTPUT", L"Not reported",
          L"Participant and torch states are not exposed to this window.", quietBrush.Get());
      break;
    }
    case 5: {
      const float panelHeight = (std::min)(174.0f, availableHeight);
      const D2D1_RECT_F panel = Rect(contentLeft, top, contentRight, top + panelHeight);
      DrawPanel(renderTarget_.Get(), surfaceBrush.Get(), borderBrush.Get(), panel);
      DrawText(renderTarget_.Get(), L"Engine process", navFormat_.Get(),
          Rect(panel.left + 24.0f, panel.top + 20.0f, panel.right - 22.0f, panel.top + 46.0f),
          textBrush.Get());
      DrawDot(renderTarget_.Get(), engineRunning_ ? cyanBrush.Get() : quietBrush.Get(),
          panel.left + 30.0f, panel.top + 76.0f);
      DrawText(renderTarget_.Get(), engineRunning_ ? L"Running" : L"Not running",
          titleFormat_.Get(), Rect(panel.left + 48.0f, panel.top + 58.0f,
              panel.right - 22.0f, panel.top + 96.0f), textBrush.Get());
      DrawText(renderTarget_.Get(), L"Observed from the supervised Node process handle.",
          bodyFormat_.Get(), Rect(panel.left + 24.0f, panel.top + 112.0f,
              panel.right - 22.0f, panel.top + 142.0f), mutedBrush.Get());
      DrawText(renderTarget_.Get(), L"Pipe authentication and room health are not reported to the UI.",
          bodyFormat_.Get(), Rect(contentLeft + 4.0f, top + panelHeight + 20.0f,
              contentRight - 4.0f, top + panelHeight + 52.0f), mutedBrush.Get());
      break;
    }
    default: {
      const float gap = theme::kSpacingSm;
      const float columnWidth = (contentWidth - gap) / 2.0f;
      const float panelHeight = (std::min)(218.0f, availableHeight);
      const D2D1_RECT_F runtimePanel = Rect(contentLeft, top,
          contentLeft + columnWidth, top + panelHeight);
      const D2D1_RECT_F roomPanel = Rect(runtimePanel.right + gap, top,
          contentRight, top + panelHeight);
      DrawStatusPanel(renderTarget_.Get(), surfaceBrush.Get(), borderBrush.Get(), textBrush.Get(),
          mutedBrush.Get(), labelFormat_.Get(), navFormat_.Get(), bodyFormat_.Get(), runtimePanel,
          L"RUNTIME", L"Locally supervised",
          L"The app launches a separately packaged Node.js engine.", engineRunning_ ? cyanBrush.Get() : quietBrush.Get());
      DrawStatusPanel(renderTarget_.Get(), surfaceBrush.Get(), borderBrush.Get(), textBrush.Get(),
          mutedBrush.Get(), labelFormat_.Get(), navFormat_.Get(), bodyFormat_.Get(), roomPanel,
          L"ROOM LIFETIME", L"In memory",
          L"Live rooms end when the desktop application closes.", quietBrush.Get());
      DrawText(renderTarget_.Get(), L"Editable native preferences are not available in this workspace.",
          bodyFormat_.Get(), Rect(contentLeft + 2.0f, top + panelHeight + 18.0f,
              contentRight - 2.0f, top + panelHeight + 48.0f), mutedBrush.Get());
      break;
    }
  }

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
  labelFormat_.Reset();
  bodyFormat_.Reset();
  navFormat_.Reset();
  titleFormat_.Reset();
  dwriteFactory_.Reset();
  renderTarget_.Reset();
  d2dFactory_.Reset();
  hwnd_ = nullptr;
}

}  // namespace lightsync
