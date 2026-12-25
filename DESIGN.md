---
name: LightSync Studio
description: A native stage-console interface for building synchronized audience-light shows.
colors:
  cue-amber: "rgba(242,176,79,1)"
  amber-wash: "rgba(47,40,29,1)"
  signal-cyan: "rgba(96,198,213,1)"
  stop-red: "rgba(215,93,93,1)"
  focus-amber: "rgba(253,212,141,1)"
  canvas-graphite: "rgba(12,14,18,1)"
  rail-graphite: "rgba(15,17,21,1)"
  surface-graphite: "rgba(22,25,30,1)"
  raised-graphite: "rgba(30,34,40,1)"
  instrument-border: "rgba(45,50,58,1)"
  primary-text: "rgba(243,245,248,1)"
  secondary-text: "rgba(175,185,197,1)"
  quiet-text: "rgba(122,133,149,1)"
typography:
  title:
    fontFamily: "Segoe UI Variable"
    fontSize: "30px"
    fontWeight: 600
  navigation:
    fontFamily: "Segoe UI Variable"
    fontSize: "15px"
    fontWeight: 600
  body:
    fontFamily: "Segoe UI"
    fontSize: "14px"
    fontWeight: 400
  label:
    fontFamily: "Segoe UI"
    fontSize: "11px"
    fontWeight: 600
rounded:
  control: "8px"
  panel: "12px"
  hero: "14px"
spacing:
  sm: "16px"
  md: "24px"
  lg: "36px"
  compact-inset: "22px"
  navigation-row: "44px"
components:
  button-primary:
    backgroundColor: "{colors.cue-amber}"
    textColor: "{colors.canvas-graphite}"
    typography: "{typography.navigation}"
    rounded: "{rounded.control}"
    height: "46px"
    padding: "0 16px"
  button-secondary:
    backgroundColor: "{colors.raised-graphite}"
    textColor: "{colors.primary-text}"
    typography: "{typography.navigation}"
    rounded: "{rounded.control}"
    height: "46px"
    padding: "0 16px"
  navigation-active:
    backgroundColor: "{colors.amber-wash}"
    textColor: "{colors.primary-text}"
    typography: "{typography.navigation}"
    rounded: "{rounded.control}"
    height: "{spacing.navigation-row}"
  workspace-panel:
    backgroundColor: "{colors.surface-graphite}"
    textColor: "{colors.primary-text}"
    rounded: "{rounded.panel}"
    padding: "20px"
---

## Overview

**Creative North Star: "The Cue-Call Console"**

LightSync Studio is a native operator surface, not a browser dashboard. Its visual grammar borrows the disciplined grouping and signal clarity of a stage-control desk: one quiet rail for destinations, a broad work area, and only a few accents that carry operational meaning. The palette stays dark for the low-light show environment while keeping text and boundaries legible.

The page content reports only what the native application can observe. Engine process state is derived from its supervised process handle; room, audio, and repository data are not invented to fill empty space. The audience-facing mobile website is a separate surface and must not inherit these desktop layout rules.

**Key Characteristics:**
- Matte graphite surfaces with thin instrument-like borders.
- Cue amber marks selection and primary actions; cyan is reserved for a running engine.
- Native Win32 controls remain keyboard and screen-reader operable.

## Colors

Use the graphite neutrals to establish depth by surface role; reserve saturated color for a clear action or observed state. Amber is the interface's primary cue color, cyan indicates a running engine, and red marks an unavailable emergency-stop route rather than a working control.

## Typography

Use Segoe UI Variable for page titles and navigation, with Segoe UI for supporting copy. The title scale is 30px, navigation 15px, body 14px, and compact labels 11px. Keep labels short and measurements or system state literal; do not use monospace as decoration.

## Layout

The full navigation rail is 252px wide. Below 980 DIPs it becomes a 76px icon rail while preserving native button names for assistive technology. The content inset changes from 36px to 22px in compact mode. The window enforces a minimum tracking size of 860 by 620 DIPs; workspace panels remain readable at that size.

Group destinations by Studio, Build, Live, and System. Keep the page title and engine status at the top of the work area. Home leads with show-oriented shortcuts and real engine/room-control status; other workspaces use content-specific panels and explicit unavailable states instead of sample records or fabricated counts.

## Elevation & Depth

The interface is intentionally flat: it uses canvas, rail, surface, and raised tones with a one-pixel border instead of shadows. Keep this tonal hierarchy consistent; do not add glow or blur as decoration.

## Shapes

Use an 8px radius for controls, a 12px radius for workspace panels, and a 14px radius for the Home hero surface. Keep borders thin and corners restrained; the surfaces should read as equipment panels, not floating cards.

## Components

- **Primary action:** Amber fill, dark text, 46px height, and an 8px radius. Use only for a clear next step.
- **Secondary action:** Raised graphite fill with a thin border and light text.
- **Navigation item:** 44px row with a line-drawn icon and a meaningful native Button name. The active row uses an amber wash and a narrow amber marker; keyboard focus adds a separate visible outline.
- **Workspace panel:** Surface graphite, thin instrument border, and concise status-led content.
- **Status indicator:** Cyan only for a running engine; muted graphite for not-running or unknown states; red only for the warning that emergency stop is not routed.
- **Transition:** The active navigation marker eases between rows for 180ms when Windows client-area animation is enabled. Otherwise, selection changes immediately.

## Do's and Don'ts

### Do:
- **Do** derive operational labels from the process or data source the UI actually observes.
- **Do** keep each workspace's unavailable integrations explicit and readable.
- **Do** preserve keyboard focus and accessible names even when the compact rail hides labels visually.

### Don't:
- **Don't** imply that show editing, audio capture, audience output, room creation, or emergency stop is connected until it is implemented.
- **Don't** invent audience counts, show rows, connection health, or settings values.
- **Don't** apply the native desktop rail or palette to the separate mobile audience website without a separate design decision.
