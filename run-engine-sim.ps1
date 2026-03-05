$ErrorActionPreference = "Stop"

$scriptRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$buildDir = Join-Path $scriptRoot "build-vs18-md"
$exePath = Join-Path $buildDir "engine-sim-app.exe"

if (-not (Test-Path $exePath)) {
  throw "engine-sim-app.exe not found at: $exePath"
}

Push-Location $buildDir
try {
  $env:PATH = "C:\vcpkg\installed\x64-windows\bin;$buildDir;$env:PATH"
  & $exePath
}
finally {
  Pop-Location
}
