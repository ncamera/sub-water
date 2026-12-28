$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$out = Join-Path $root 'Saved/Tests'
$src = Join-Path $root 'Source/Pelagic'
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw 'Install the Visual Studio C++ build tools with the Windows SDK.' }
$envScript = Join-Path $vs 'VC/Auxiliary/Build/vcvars64.bat'
New-Item -ItemType Directory -Force -Path $out | Out-Null
Push-Location $out
try {
    $files = @('Dive.cpp','Garden.cpp','School.cpp','SeaMesh.cpp','SeaSculptures.cpp','Bestiary.cpp','Reef.cpp') | ForEach-Object { '"{0}\{1}"' -f $src, $_ }
    $build = 'call "{0}" && cl /nologo /DPELAGIC_TEST /O2 /W4 /EHsc /std:c++17 /I"{1}" "{2}\TestDive.cpp" {3}' -f $envScript, $src, $PSScriptRoot, ($files -join ' ')
    & cmd.exe /d /c $build
    if ($LASTEXITCODE) { throw "Dive test build failed ($LASTEXITCODE)" }
    & .\TestDive.exe
    if ($LASTEXITCODE) { throw "Dive tests failed ($LASTEXITCODE)" }
} finally {
    Pop-Location
}
