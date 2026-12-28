#Requires -Version 7.0
[CmdletBinding()]
param(
    [Parameter(Mandatory, Position=0)]
    [ValidateSet('new','checkpoint','resume','list')]
    [string]$Action,
    [Parameter(Position=1)]
    [string]$Slug
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$directory = Join-Path $root '.work-harness'

function Assert-RegularPath([string]$Path) {
    if ((Get-Item -LiteralPath $Path -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) {
        throw "Links are unsupported at $Path"
    }
}

function Get-Snapshot {
    # Porcelain v2 includes HEAD and staged object IDs. Hash the working copies
    # too, since successive edits can leave the status and index unchanged.
    $status = git -C $root --no-optional-locks status --porcelain=v2 --branch --no-renames -uall -z -- . ':(exclude).work-harness'
    if ($LASTEXITCODE) { throw 'Cannot inspect Git state.' }
    $rows = ($status -join "`n").Split([char]0, [StringSplitOptions]::RemoveEmptyEntries)
    $records = foreach ($row in $rows) {
        $row
        $name = switch ($row[0]) {
            '#' { continue }
            '?' { $row.Substring(2) }
            '1' { ($row -split ' ',9)[8] }
            'u' { ($row -split ' ',11)[10] }
            default { throw 'Unexpected Git status record.' }
        }
        if (!$name) { continue }
        $file = Join-Path $root $name
        if (Test-Path -LiteralPath $file -PathType Leaf) {
            Assert-RegularPath $file
            (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash
        }
    }
    $sha = [Security.Cryptography.SHA256]::Create()
    try {
        $bytes = [Text.Encoding]::UTF8.GetBytes(($records -join "`0"))
        [Convert]::ToBase64String($sha.ComputeHash($bytes))
    } finally { $sha.Dispose() }
}

$top = git -C $root rev-parse --show-toplevel
if ($LASTEXITCODE -or [IO.Path]::GetFullPath($top) -ne $root) {
    throw 'Install harness/ at the Git worktree root.'
}
if (Test-Path -LiteralPath $directory) { Assert-RegularPath $directory }
if ($Action -eq 'list') {
    if (Test-Path -LiteralPath $directory) {
        Get-ChildItem -LiteralPath $directory -File -Filter '*.md' -Name
    }
    return
}
if ($Slug -cnotmatch '\A[a-z0-9][a-z0-9-]{0,63}\z' -or $Slug -match '^(con|prn|aux|nul|com\d|lpt\d)$') {
    throw 'Supply a lowercase task slug using letters, digits and hyphens.'
}
$path = Join-Path $directory "$Slug.md"
if ($Action -eq 'new') {
    [void][IO.Directory]::CreateDirectory($directory)
    Assert-RegularPath $directory
    $body = [IO.File]::ReadAllText((Join-Path $PSScriptRoot 'template.md')).Replace('{{slug}}',$Slug)
} else {
    Assert-RegularPath $path
    $body = [IO.File]::ReadAllText($path)
}
$marker = [regex]'(?m)^<!-- work-harness: (?:unset|[A-Za-z0-9+/]{43}=) -->(?=\r?$)'
if ($marker.Matches($body).Count -ne 1) { throw 'Expected exactly one register marker.' }
$current = "<!-- work-harness: $(Get-Snapshot) -->"
if ($Action -eq 'resume') {
    if ($marker.Match($body).Value -ne $current) {
        Write-Warning 'STALE register. Reconcile Git changes and repeat affected checks before checkpointing.'
    } else {
        'Git snapshot matches the checkpoint.'
    }
    $marker.Replace($body,'').TrimEnd()
    return
}
$temp = Join-Path $directory ([IO.Path]::GetRandomFileName())
try {
    [IO.File]::WriteAllText($temp, $marker.Replace($body,$current))
    [IO.File]::Move($temp, $path, ($Action -eq 'checkpoint'))
} finally {
    [IO.File]::Delete($temp)
}
"Saved $path"
