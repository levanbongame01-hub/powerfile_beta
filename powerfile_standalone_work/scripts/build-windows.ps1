param(
    [Parameter(Mandatory=$false)][string]$BoostRoot = $env:BOOST_ROOT,
    [Parameter(Mandatory=$false)][ValidateSet('Release','Debug')][string]$Configuration = 'Release',
    [Parameter(Mandatory=$false)][string]$InnoSetupCompiler = ''
)
$ErrorActionPreference = 'Stop'

if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
    throw 'CMake 3.20+ is required for developers building from source. End users do not need CMake.'
}
if (-not $BoostRoot) {
    throw 'Set BOOST_ROOT to the directory containing Boost headers. Boost is a build-time dependency only.'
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

$guiExe = Join-Path $build "$Configuration\PowerFile.exe"
$cliExe = Join-Path $build "$Configuration\powerfile.exe"
if (-not (Test-Path $guiExe)) { throw "GUI executable missing: $guiExe" }
if (-not (Test-Path $cliExe)) { throw "CLI executable missing: $cliExe" }

$dist = Join-Path $root 'dist\PowerFile'
New-Item -ItemType Directory -Force -Path $dist | Out-Null
Copy-Item $guiExe (Join-Path $dist 'PowerFile.exe') -Force
Copy-Item $cliExe (Join-Path $dist 'powerfile.exe') -Force
Copy-Item (Join-Path $root 'README_USER.md') $dist -Force
Copy-Item (Join-Path $root 'SPEC.md') $dist -Force

if (-not $InnoSetupCompiler) {
    $candidate = Get-Command ISCC.exe -ErrorAction SilentlyContinue
    if ($candidate) { $InnoSetupCompiler = $candidate.Source }
}
if ($InnoSetupCompiler) {
    if (-not (Test-Path $InnoSetupCompiler)) { throw "Inno Setup compiler not found: $InnoSetupCompiler" }
    & $InnoSetupCompiler (Join-Path $root 'installer\PowerFile.iss')
    if ($LASTEXITCODE -ne 0) { throw "Inno Setup failed with exit code $LASTEXITCODE" }
    Write-Host "Installer created under: $(Join-Path $root 'dist')"
} else {
    Write-Warning 'ISCC.exe not found. GUI/CLI payload was built, but Setup.exe was not created.'
}
Write-Host "Standalone GUI and CLI payload created at: $dist"
Write-Host 'End users do not need Visual Studio, CMake, Git, Python, or Boost.'
