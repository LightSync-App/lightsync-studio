#pragma once

#include <array>
#include <d2d1.h>

namespace lightsync::theme {

inline constexpr float kSidebarWidth = 252.0f;
inline constexpr float kCompactSidebarWidth = 76.0f;
inline constexpr float kCompactBreakpoint = 980.0f;
inline constexpr float kSpacingSm = 16.0f;
inline constexpr float kSpacingMd = 24.0f;
inline constexpr float kSpacingLg = 36.0f;
inline constexpr float kContentInset = kSpacingLg;
inline constexpr float kCompactContentInset = 22.0f;
inline constexpr float kNavigationRowHeight = 44.0f;
inline constexpr float kPanelRadius = 12.0f;
inline constexpr float kHeroRadius = 14.0f;
inline constexpr float kControlRadius = 8.0f;
inline constexpr float kFocusRadius = 7.0f;
inline constexpr float kTitleFontSize = 30.0f;
inline constexpr float kNavigationFontSize = 15.0f;
inline constexpr float kBodyFontSize = 14.0f;
inline constexpr float kLabelFontSize = 11.0f;
inline constexpr unsigned long long kNavigationAnimationDurationMs = 180;
inline constexpr std::array<float, 7> kNavigationY{
    128.0f, 174.0f, 252.0f, 298.0f, 376.0f, 454.0f, 500.0f};

inline constexpr D2D1_COLOR_F kCanvas{0.047f, 0.055f, 0.071f, 1.0f};
inline constexpr D2D1_COLOR_F kRail{0.059f, 0.067f, 0.082f, 1.0f};
inline constexpr D2D1_COLOR_F kSurface{0.086f, 0.098f, 0.118f, 1.0f};
inline constexpr D2D1_COLOR_F kRaised{0.118f, 0.133f, 0.157f, 1.0f};
inline constexpr D2D1_COLOR_F kBorder{0.176f, 0.196f, 0.227f, 1.0f};
inline constexpr D2D1_COLOR_F kText{0.953f, 0.961f, 0.973f, 1.0f};
inline constexpr D2D1_COLOR_F kMuted{0.686f, 0.725f, 0.773f, 1.0f};
inline constexpr D2D1_COLOR_F kQuiet{0.478f, 0.522f, 0.584f, 1.0f};
inline constexpr D2D1_COLOR_F kAccent{0.949f, 0.690f, 0.310f, 1.0f};
inline constexpr D2D1_COLOR_F kAccentWash{0.184f, 0.157f, 0.114f, 1.0f};
inline constexpr D2D1_COLOR_F kSignal{0.376f, 0.776f, 0.835f, 1.0f};
inline constexpr D2D1_COLOR_F kDanger{0.843f, 0.365f, 0.365f, 1.0f};
inline constexpr D2D1_COLOR_F kFocus{0.992f, 0.831f, 0.553f, 1.0f};

}  // namespace lightsync::theme
