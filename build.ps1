
param([string]$Zig = 'zig')
$ErrorActionPreference = 'Stop'
Push-Location -LiteralPath $PSScriptRoot
try {
  & $Zig c++ -target x86_64-windows-gnu '-Wl,--subsystem,windows' -O2 -std=c++20 -fno-exceptions -fno-rtti arcade.cpp kernel.S -lgdi32 -luser32 -lshell32 -o MC1271-Symbol-Arcade-x64-v1.0.0.exe
  if ($LASTEXITCODE -ne 0) { throw "Build failed ($LASTEXITCODE)." }
  $p = Start-Process -FilePath (Join-Path $PSScriptRoot 'MC1271-Symbol-Arcade-x64-v1.0.0.exe') -ArgumentList '--selftest' -WindowStyle Hidden -Wait -PassThru
  if ($p.ExitCode -ne 0) { throw "Self-test failed ($($p.ExitCode))." }
  'Build and self-test successful.'
} finally {
  Pop-Location
}

