param(
  [string]$Commit = "94685ea06acf0986ea56f4975e99bba200284be0",
  [switch]$CheckOnly
)

$ErrorActionPreference = "Stop"
$root = Resolve-Path (Join-Path $PSScriptRoot "..")
$temp = Join-Path $env:TEMP "lightsync-web-sync-$([guid]::NewGuid())"
$repoUrl = "https://github.com/LightSync-App/lightsync-web.git"

git clone --quiet --filter=blob:none --single-branch $repoUrl $temp
Push-Location $temp
try {
  git checkout --quiet $Commit
  $resolved = git rev-parse HEAD
  if ($resolved -ne $Commit) { throw "Upstream commit did not resolve exactly" }
} finally {
  Pop-Location
}

$vendor = Join-Path $root "vendor\lightsync-web\snapshot"
if ($CheckOnly) {
  Write-Output "Verified upstream commit $resolved"
  Remove-Item $temp -Recurse -Force
  exit 0
}

if (Test-Path $vendor) { Remove-Item $vendor -Recurse -Force }
New-Item -ItemType Directory -Force -Path $vendor | Out-Null
foreach ($path in @("src","public","test","docs","package.json","package-lock.json","AGENTS.md","README.md","PRODUCT.md")) {
  $source = Join-Path $temp $path
  if (Test-Path $source) {
    Copy-Item $source (Join-Path $vendor $path) -Recurse -Force
  }
}

$manifest = @{
  repository = $repoUrl
  commit = $resolved
  syncedAt = (Get-Date).ToUniversalTime().ToString("yyyy-MM-ddTHH:mm:ssZ")
}
$manifest | ConvertTo-Json -Depth 4 | Set-Content (Join-Path $vendor "PROVENANCE.json") -Encoding UTF8
Remove-Item $temp -Recurse -Force

Push-Location $vendor
try {
  npm.cmd ci
  npm.cmd test
  npm.cmd run build
} finally {
  Pop-Location
}
