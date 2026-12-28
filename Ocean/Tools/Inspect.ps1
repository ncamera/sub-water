param(
    [ValidateRange(320,7680)][int] $Width = 2560,
    [ValidateRange(180,4320)][int] $Height = 1440,
    [ValidateRange(0,3600)][float] $Time = 0
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$out = Join-Path $root 'Saved/Inspection'
$src = Join-Path $root 'Source/Pelagic'
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw 'Install the Visual Studio C++ build tools with the Windows SDK.' }
$envScript = Join-Path $vs 'VC/Auxiliary/Build/vcvars64.bat'
New-Item -ItemType Directory -Force -Path $out | Out-Null
Push-Location $out
try {
    $files = @('Dive.cpp','Garden.cpp','School.cpp','SeaMesh.cpp','SeaSculptures.cpp','Bestiary.cpp','Reef.cpp') | ForEach-Object { '"{0}\{1}"' -f $src, $_ }
    $build = 'call "{0}" && cl /nologo /O2 /W4 /EHsc /std:c++17 /I"{1}" "{2}\Inspect.cpp" {3} /link d3d11.lib dxgi.lib d3dcompiler.lib windowscodecs.lib ole32.lib' -f $envScript, $src, $PSScriptRoot, ($files -join ' ')
    & cmd.exe /d /c $build
    if ($LASTEXITCODE) { throw "Inspection build failed ($LASTEXITCODE)" }
    & .\Inspect.exe "$PSScriptRoot/Inspect.hlsl" $Width $Height $Time.ToString([cultureinfo]::InvariantCulture)
    if ($LASTEXITCODE) { throw "Inspection failed ($LASTEXITCODE)" }
} finally {
    Pop-Location
}
