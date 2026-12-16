# Product

<!-- impeccable:product-schema 1 -->

## Platform

web

## Users

Show operators create and run synchronized audience-light experiences. Audience members join from their phones and use their screens or flashlights as lights.

## Product Purpose

LightSync lets a host coordinate timed light effects across audience devices, including shows run locally or on a self-hosted server.

## Positioning

The host can run the show locally while audience phones join over the local network; live rooms are ephemeral.

## Operating Context

The Windows desktop package wraps the existing web interface and a local Fastify server in Electron. Local shows run on the user's computer, with phone sharing as an explicit opt-in.

## Capabilities and Constraints

- The desktop app requires sign-in before entering Studio.
- Desktop sign-in uses the existing Neon Auth identity. No separate licensing or entitlement service exists, so sign-in must not be presented as a verified paid license.
- A previously verified sign-in may be used offline only while its signed token remains valid; there is no offline grace period.
- Live rooms remain in memory and end when the desktop app closes.

## Brand Commitments

- The user-provided navy-and-white LS image is for the desktop app and installer icons; the in-app visual identity remains unchanged.
- The user-provided neon LS loading-screen reference and red/yellow/green traffic-light window controls guide the desktop shell.

## Evidence on Hand

- Existing LightSync source and documentation in this repository.
- User-provided desktop icon and loading/window-control screenshots attached to the design request.

## Product Principles

- Keep live show control reliable and explicit.
- Preserve local operation and opt-in network sharing.
- Be honest about sign-in, licensing, and offline limits.
