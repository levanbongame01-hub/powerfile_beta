param([Parameter(Mandatory=$true)][string]$PowerFileExe)
$ErrorActionPreference = 'Stop'
if (-not (Test-Path $PowerFileExe)) { throw "Executable not found: $PowerFileExe" }
$tmp = Join-Path $env:TEMP ('PowerFileSmoke_' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $tmp | Out-Null
try {
    $src = Join-Path $tmp 'sample.bin'; $enc = Join-Path $tmp 'sample.pwf'; $dst = Join-Path $tmp 'restored.bin'
    [byte[]]$data = 0,1,2,3,127,128,254,255,0,0,17,34,51
    [IO.File]::WriteAllBytes($src, $data)
    & $PowerFileExe encode $src $enc --threads 1 --max-search-seconds 1
    if ($LASTEXITCODE -ne 0) { throw "Encode failed with exit code $LASTEXITCODE" }
    & $PowerFileExe decode $enc $dst
    if ($LASTEXITCODE -ne 0) { throw "Decode failed with exit code $LASTEXITCODE" }
    $h1 = (Get-FileHash $src -Algorithm SHA256).Hash
    $h2 = (Get-FileHash $dst -Algorithm SHA256).Hash
    if ($h1 -ne $h2) { throw 'Round-trip hash mismatch' }
    Write-Host 'PASS: byte-for-byte round trip'
} finally { Remove-Item $tmp -Recurse -Force -ErrorAction SilentlyContinue }
