# Native Windows architecture

## Processes

LightSyncStudio.exe is the native C++23 Win32 process. It owns the window,
renderer, native state, UI Automation, audio, storage, process supervisor,
and Windows Named Pipe server.

The packaged Node.js v26.15.1 process owns the Fastify audience HTTP service,
Fastify/`ws` realtime protocol, room state, safety validation, clock, QR, and
room lifecycle. It connects to the native process only through the private
Named Pipe.

## Mode split

Standalone Web mode retains browser operator routes, browser session/auth, and
account-backed saved shows.

Studio mode serves audience assets and public join endpoints. Browser operator,
login, host-dashboard, private operator HTTP, and account routes are not
exposed. C++ owns local saved shows and sends room configuration to Node over
Named Pipe; Node does not require Neon or PostgreSQL.

## Audience networking

Sharing off binds the audience listener to loopback. Sharing on binds only to
an explicitly selected private LAN interface. The application does not expose
public interfaces, use UPnP, forward ports, or silently change firewall policy.

HTTP LAN joining supports synchronized screen output. Physical flashlight
participation requires a trusted HTTPS secure context, supported browser
camera/torch capability, and user permission.

## Safety

The audience implementation remains authoritative for local output. The single
torch governor permits no more than three rising edges in any rolling 1,000 ms
window. Its enhanced minimum rising-edge gap is 666.667 ms; its
disabled-enhanced gap is 333.333 ms. Falling/off transitions are not rising
edge changes.
