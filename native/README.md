# LightSync Studio Native Windows Build

## Requirements

- Windows 11 25H2 or newer is the general target. Windows 11 26H2 is validated in the support matrix.
- Visual Studio 2022 Build Tools with the C++ workload.
- CMake 3.28 or newer.
- The packaged Node.js runtime is pinned to v26.15.1 and is not installed globally.

## Configure and build

```powershell
cmake --preset windows-x64
cmake --build native/build --config Release
```

The output executable is `native/build/Release/LightSyncStudio.exe`.

## Package

```powershell
powershell.exe -ExecutionPolicy Bypass -File scripts/package-native.ps1 -Target portable
```

This creates `release/native/LightSync Studio/` and
`release/native/LightSync-Studio-windows-x64.zip`.

## Runtime layout

```text
LightSync Studio/
  LightSyncStudio.exe
  runtime/node.exe
  engine/src/
  engine/public/
  engine/node_modules/
  engine/package.json
  engine/package-lock.json
```

The native executable supervises Node through a Windows Job Object and private
Named Pipe. The pipe has a per-launch name, restrictive DACL, supervised-child
PID verification, challenge handshake, and fixed 36-byte protocol framing.
No Electron, Chromium, WebView2, browser desktop UI, or TCP loopback control
interface is used.
