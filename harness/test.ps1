#Requires -Version 7.0
$ErrorActionPreference = 'Stop'
$parent = [IO.Path]::GetFullPath([IO.Path]::GetTempPath())
$testRoot = Join-Path $parent ("register-" + [guid]::NewGuid())
[void](New-Item -ItemType Directory -Path $testRoot)
$script = Join-Path $testRoot 'harness/task.ps1'

function Assert-Resume([bool]$Stale) {
    $report = (& $script resume example 3>&1) -join "`n"
    if (($report.Contains('STALE register') -ne $Stale) -or !$report.Contains('Keep this note')) {
        throw "Unexpected resume output $report"
    }
}

function Assert-Rejected([scriptblock]$Operation) {
    try { & $Operation } catch { return }
    throw "Unexpected success running $Operation"
}

try {
    Copy-Item -LiteralPath $PSScriptRoot -Destination $testRoot -Recurse
    git -C $testRoot init -q
    if ($LASTEXITCODE) { throw 'Git init failed.' }
    $file = Join-Path $testRoot 'untracked file.txt'
    $note = Join-Path $testRoot '.work-harness/example.md'
    Set-Content -LiteralPath $file -Value 'first'
    & $script new example
    Add-Content -LiteralPath $note -Value 'Keep this note'
    Assert-Rejected { & $script new example }
    Assert-Rejected { & $script new '../outside' }
    & $script new other
    if (@(& $script list).Count -ne 2) { throw 'Expected two registers.' }
    Assert-Resume $false
    Set-Content -LiteralPath $file -Value 'second'
    Assert-Resume $true
    Assert-Resume $true
    & $script checkpoint example
    Assert-Resume $false
    git -C $testRoot add -- 'untracked file.txt'
    if ($LASTEXITCODE) { throw 'Git add failed.' }
    Assert-Resume $true
    Set-Content -LiteralPath $file -Value 'third'
    & $script checkpoint example
    Set-Content -LiteralPath $file -Value 'fourth'
    Assert-Resume $true
    & $script checkpoint example
    $unrelated = Join-Path $testRoot 'unrelated.txt'
    Set-Content -LiteralPath $unrelated -Value 'unrelated content'
    Assert-Resume $true
    & $script checkpoint example
    Assert-Resume $false
    if ((Get-Content -LiteralPath $unrelated) -ne 'unrelated content') { throw 'Unrelated file changed.' }
    Set-Content -LiteralPath $note -Value 'missing marker'
    Assert-Rejected { & $script checkpoint example }
    if ((Get-Content -LiteralPath $note) -ne 'missing marker') { throw 'Malformed note overwritten.' }
    'Register tests passed.'
} finally {
    $resolved = (Resolve-Path -LiteralPath $testRoot).Path
    if ($resolved -eq $testRoot -and (Split-Path -Parent $resolved) -eq $parent.TrimEnd('\','/')) {
        Remove-Item -LiteralPath $resolved -Recurse -Force
    }
}
