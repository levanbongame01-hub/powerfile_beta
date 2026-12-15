param(
    [Parameter(Mandatory=$false)][string]$BoostRoot = $env:BOOST_ROOT,
    [Parameter(Mandatory=$false)][ValidateSet('Release','Debug')][string]$Configuration = 'Release'
)
$ErrorActionPreference = 'Stop'

if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
    throw 'CMake 3.20+ is required for developers building from source. End users do not need CMake.'
}
if (-not $BoostRoot) {
    throw 'Set BOOST_ROOT to the Boost directory containing the include folder. Boost is a build-time header dependency, not an end-user runtime dependency.'
}
$boostHeader = Join-Path $BoostRoot 'include\boost\multiprecision\cpp_int.hpp'
if (-not (Test-Path $boostHeader)) {
    $boostHeader = Join-Path $BoostRoot 'boost\multiprecision\cpp_int.hpp'
    if (-not (Test-Path $boostHeader)) { throw "Cannot find cpp_int.hpp under BOOST_ROOT=$BoostRoot" }
    $BoostInclude = $BoostRoot
} else {
    $BoostInclude = Join-Path $BoostRoot 'include'
}

$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root 'build-windows'
cmake -S $root -B $build -A x64 -DCMAKE_BUILD_TYPE=$Configuration -DBOOST_INCLUDE_DIR="$BoostInclude" -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded
cmake --build $build --config $Configuration --parallel

$exe = Join-Path $build "$Configuration\powerfile.exe"
if (-not (Test-Path $exe)) { throw "Build completed but executable was not found: $exe" }
$dist = Join-Path $root 'dist\PowerFile'
New-Item -ItemType Directory -Force -Path $dist | Out-Null
Copy-Item $exe (Join-Path $dist 'powerfile.exe') -Force
Copy-Item (Join-Path $root 'README_USER.md') $dist -Force
Copy-Item (Join-Path $root 'SPEC.md') $dist -Force
Write-Host "Standalone payload created at: $dist"
Write-Host 'The payload is designed not to require Visual Studio, CMake, Git, Python, or Boost on the target PC.'
Write-Host 'Run round-trip tests before publishing this build.'
