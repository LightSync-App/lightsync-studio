param(
  [ValidateSet("portable", "installer", "all")]
  [string]$Target = "portable"
)

$ErrorActionPreference = "Stop"
$root = Resolve-Path (Join-Path $PSScriptRoot "..")
$cmake = "C:\Program Files\CMake\bin\cmake.exe"
$buildDir = Join-Path $root "native\build"
$releaseDir = Join-Path $buildDir "Release"
$outputDir = Join-Path $root "release\native"

& $cmake -S (Join-Path $root "native") -B $buildDir -G "Visual Studio 17 2022" -A x64
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed" }
& $cmake --build $buildDir --config Release
if ($LASTEXITCODE -ne 0) { throw "Native build failed" }

New-Item -ItemType Directory -Force -Path $outputDir | Out-Null
$runtimeDir = Join-Path $releaseDir "runtime"
$engineDir = Join-Path $releaseDir "engine"
New-Item -ItemType Directory -Force -Path $runtimeDir | Out-Null
New-Item -ItemType Directory -Force -Path $engineDir | Out-Null
Copy-Item (Join-Path $root "src") $engineDir -Recurse -Force
Copy-Item (Join-Path $root "public") $engineDir -Recurse -Force
Copy-Item (Join-Path $root "package.json") $engineDir -Force
Copy-Item (Join-Path $root "package-lock.json") $engineDir -Force
if (Test-Path (Join-Path $root "dist")) {
  Copy-Item (Join-Path $root "dist") $engineDir -Recurse -Force
}
if (-not (Test-Path (Join-Path $runtimeDir "node.exe"))) {
  throw "Verified Node runtime is missing from the release directory"
}
if (-not (Test-Path (Join-Path $engineDir "src\server.js"))) {
  throw "Packaged engine is missing from the release directory"
}

$packageDir = Join-Path $outputDir "LightSync Studio"
if (Test-Path $packageDir) { Remove-Item $packageDir -Recurse -Force }
New-Item -ItemType Directory -Force -Path $packageDir | Out-Null
Copy-Item (Join-Path $releaseDir "LightSyncStudio.exe") $packageDir -Force
Copy-Item $runtimeDir (Join-Path $packageDir "runtime") -Recurse -Force
Copy-Item $engineDir (Join-Path $packageDir "engine") -Recurse -Force
Remove-Item (Join-Path $packageDir "engine\node_modules") -Recurse -Force -ErrorAction SilentlyContinue
$npm = (Get-Command npm.cmd -ErrorAction Stop).Source
Push-Location (Join-Path $packageDir "engine")
try {
  $runtimeManifest = @{
    name = "lightsync-native-engine"
    version = "1.0.0"
    private = $true
    type = "module"
    dependencies = @{
      "@neon/auth" = "^0.9.0"
      "@neon/config" = "^1.16.0"
      "dotenv" = "^18.0.10"
      "fastify" = "^5.12.10"
      "jose" = "^6.3.1"
      "pg" = "^8.23.1"
      "qrcode" = "^1.5.4"
      "ws" = "^8.23.3"
    }
  } | ConvertTo-Json -Depth 5
  Set-Content -Encoding UTF8 -Path "package.json" -Value $runtimeManifest
  Remove-Item "package-lock.json" -Force -ErrorAction SilentlyContinue
  & $npm install --omit=dev --package-lock=false --ignore-scripts
  if ($LASTEXITCODE -ne 0) { throw "Production Node dependency install failed" }
} finally {
  Pop-Location
}
Copy-Item (Join-Path $root "LICENSE") $packageDir -Force
New-Item -ItemType Directory -Force -Path (Join-Path $packageDir "licenses") | Out-Null

if ($Target -eq "portable" -or $Target -eq "all") {
  $portableZip = Join-Path $outputDir "LightSync-Studio-windows-x64.zip"
  if (Test-Path $portableZip) { Remove-Item $portableZip -Force }
  Compress-Archive -Path $packageDir -DestinationPath $portableZip
}

if ($Target -eq "installer" -or $Target -eq "all") {
  $makensis = "C:\Users\Hector\.copilot\session-state\2717963a-3084-4f0c-8aed-a4e5e5a9551f\files\nsis\nsis-3.11\makensis.exe"
  if (-not (Test-Path $makensis)) {
    throw "NSIS makensis.exe is not available"
  }
  Push-Location (Join-Path $root "native\packaging")
  try {
    & $makensis /DVERSION=1.0.0 lightsync-studio.nsi
    if ($LASTEXITCODE -ne 0) { throw "NSIS installer build failed" }
    $installer = Join-Path (Get-Location) "LightSync-Studio-Setup-x64.exe"
    $installerDestination = Join-Path $outputDir "LightSync-Studio-Setup-x64.exe"
    Copy-Item $installer $installerDestination -Force
  } finally {
    Pop-Location
  }
}

Write-Output "Native portable package: $packageDir"
