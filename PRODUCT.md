# Product

<!-- impeccable:product-schema 1 -->

## Platform

adaptive

## Users

Show operators create and run synchronized audience-light experiences. Audience members join from their phones and use their screens or flashlights as lights.

## Product Purpose

LightSync lets a host coordinate timed light effects across audience devices, including shows run locally or on a self-hosted server.

## Positioning

The host can run the show locally while audience phones join over the local network; live rooms are ephemeral.

## Operating Context

LightSync Studio is a native Windows stage-console interface built with Win32, Direct2D, DirectWrite, and DirectComposition. It supervises a separately packaged Node.js Fastify/WebSocket engine. The audience-facing experience remains a website for ordinary mobile browsers; the desktop controller is not a browser wrapper.

## Capabilities and Constraints

- The desktop app requires sign-in before entering Studio.
- Desktop sign-in uses the existing Neon Auth identity. No separate licensing or entitlement service exists, so sign-in must not be presented as a verified paid license.
- A previously verified sign-in may be used offline only while its signed token remains valid; there is no offline grace period.
- Live rooms remain in memory and end when the desktop app closes.

## Brand Commitments

- The user-provided navy-and-white LS image is for desktop and installer icons, not a mandate for the in-app color palette.
- The user-provided neon LS loading-screen reference and red/yellow/green window-control reference guide the shell; the native workspaces use the stage-console system documented in `DESIGN.md`.

## Evidence on Hand

- Existing LightSync source and documentation in this repository.
- User-provided desktop icon and loading/window-control screenshots attached to the design request.

## Product Principles

- Keep live show control reliable and explicit.
- Preserve local operation and opt-in network sharing.
- Be honest about sign-in, licensing, and offline limits.
