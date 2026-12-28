param(
    [ValidateSet("prepare","build","material","play","bench","test","inspect","editor","package","check","gallery")]
    [string]$Action = "play",
    [string]$Engine = $env:UE_ROOT,
    [int]$Width = 2560, [int]$Height = 1440,
    [int]$X = 0, [int]$Y = 0,
    [switch]$Film, [switch]$Visible, [switch]$WithHUD, [switch]$Packaged,
    [ValidateRange(0,2)][int]$WaterDetail = 2,
    [ValidateRange(50,100)][int]$RenderScale = 100
)
$ErrorActionPreference = "Stop"
if ($Action -eq "test") { & "$PSScriptRoot/Tools/TestDive.ps1"; return }
if ($Action -eq "inspect") { & "$PSScriptRoot/Tools/Inspect.ps1" -Width $Width -Height $Height; return }
if ($Packaged -and $Action -notin "play","bench","check","gallery") {throw "Use -Packaged with play, bench, check or gallery."}
if (!$Engine -and !$Packaged) {
    $manifest = "$env:ProgramData/Epic/UnrealEngineLauncher/LauncherInstalled.dat"
    if (Test-Path $manifest) {
        $Engine = (Get-Content -LiteralPath $manifest -Raw | ConvertFrom-Json).InstallationList |
            Where-Object AppName -eq "UE_5.9" | Select-Object -First 1 -ExpandProperty InstallLocation
    }
}
if (!$Engine -and !$Packaged) {
    $Engine = Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Name.Length -eq 1 } |
        ForEach-Object { Join-Path $_.Root 'Program Files/Epic Games/UE_5.9' } |
        Where-Object { Test-Path "$_/Engine/Binaries/Win64/UnrealEditor.exe" } | Select-Object -First 1
}
if (!$Engine -and !$Packaged) {throw "Install Unreal Engine 5.9 or set UE_ROOT to its installation directory."}
$project = Join-Path $PSScriptRoot "Pelagic.uproject"
if (!$Packaged) {
    $bin = Join-Path $Engine "Engine/Binaries/Win64"
    $editor = Join-Path $bin "UnrealEditor.exe"
    $cmd = Join-Path $bin "UnrealEditor-Cmd.exe"
}
$saved = Join-Path $PSScriptRoot "Saved"
New-Item -Path $saved -ItemType Directory -Force | Out-Null
if ($Action -in "prepare","build") {
    & "$Engine/Engine/Build/BatchFiles/Build.bat" PelagicEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=8
    if ($LASTEXITCODE) {throw "Unreal build failed: $LASTEXITCODE"}
}
if ($Action -in "prepare","material") {
    $log = "$saved/Generate.log"
    & $cmd $project -run=pythonscript "-script=$PSScriptRoot/Tools/Material.py" -unattended -nosplash -nop4 -nullrhi -nosound "-abslog=$log"
    if ($LASTEXITCODE -or !(Select-String -Path $log -SimpleMatch 'PELAGIC_MATERIAL_SAVED' -Quiet)) {
        throw "Material generation failed. See $log."
    }
}
if ($Action -in "prepare","material","build") {return}
if (!$Packaged -and !(Test-Path "$PSScriptRoot/Content/Generated/M_Pelagic.uasset")) { throw "Run dev.ps1 prepare first." }
if ($Action -eq "package") {
    $backup = $null
    $config = Join-Path $saved 'StagedBuilds/Windows/Pelagic/Saved/Config'
    if (Test-Path -LiteralPath $config) {
        $backup = Join-Path $saved ("BeforePackage-" + [Guid]::NewGuid().ToString("N"))
        Copy-Item -LiteralPath $config -Destination $backup -Recurse
        Write-Output "Previous packaged preferences backed up to $backup"
    }
    & "$Engine/Engine/Build/BatchFiles/RunUAT.bat" BuildCookRun "-project=$project" -noP4 -unattended -platform=Win64 -clientconfig=Development -build -cook "-map=/Engine/Maps/Entry" -stage -pak -utf8output -NoDebugInfo
    if ($LASTEXITCODE) { throw "Unreal packaging failed: $LASTEXITCODE" }
    if ($backup) {
        New-Item -ItemType Directory -Path $config -Force | Out-Null
        Get-ChildItem -LiteralPath $backup | Copy-Item -Destination $config -Recurse -Force
    }
    Get-Item "$saved/StagedBuilds/Windows/Pelagic.exe"
    return
}
if ($Action -eq "editor") { Start-Process $editor -ArgumentList ('"{0}"' -f $project); return }
$options = @('-windowed','-NoSplash','-NoP4',"-ResX=$Width","-ResY=$Height","-WinX=$X","-WinY=$Y",'-ForceRes')
if ($Packaged) {
    $stage = Join-Path $saved 'StagedBuilds/Windows'
    $editor = Join-Path $stage 'Pelagic.exe'
    if (!(Test-Path $editor)) {throw "Run dev.ps1 package first."}
    $saved = Join-Path $stage 'Pelagic/Saved'
} else {
    $options = @('"{0}"' -f $project) + @('-game') + $options
}
if ($Action -eq "play") {
    if ($Packaged -and !$PSBoundParameters.ContainsKey("Width") -and !$PSBoundParameters.ContainsKey("Height")) {
        Start-Process $editor
        return
    }
    Start-Process $editor -ArgumentList $options
    return
}
# Keep automated game runs off the desktop unless explicitly requested.
$launch = @{FilePath=$editor;PassThru=$true;Wait=$true}
if (!$Visible) {
    $options += @('-RenderOffscreen','-NoSplash','-NoLoadingScreen','-NoCrashDialog','-NoScreenMessages','-NoPause')
    $launch.WindowStyle = 'Hidden'
}
if ($Action -eq "gallery") {
    $start=Get-Date
    if ($Film) {
        $options += '-DiveFilm'
        New-Item -Path "$saved/Reel" -ItemType Directory -Force | Out-Null
    }
    $options += @('-DiveGallery','-nosound','-unattended','-NoVSync','-NoScreenMessages','-ExecCmds="t.MaxFPS 0,r.ScreenPercentage 100"')
    $process=Start-Process @launch -ArgumentList $options
    if ($process.ExitCode) { throw "Gallery failed with $($process.ExitCode)" }
    if ($Film) {
        foreach ($i in 0..671) {
            $frame=Get-Item ("$saved/Reel/Shot{0:0000}.png" -f $i)
            if ($frame.LastWriteTime -lt $start -or $frame.Length -lt 1024) {throw "Missing film frame $i"}
        }
        "Captured 672 frames under $saved/Reel"
        return
    }
    foreach ($i in 0..10) {
        $shot=Get-Item "$saved/Plate$i.png"
        if ($shot.LastWriteTime -lt $start -or $shot.Length -lt 1024) {throw "Missing plate $i"}
    }
    "Captured eleven views under $saved"
    return
}
if ($Action -eq "check") {
    $start = Get-Date
    $options += @("-DiveCheck",'-ini:Engine:[Audio]:UnfocusedVolumeMultiplier=1.0',"-unattended","-NoVSync","-NoScreenMessages","-NoPause")
    $process = Start-Process @launch -ArgumentList $options
    $log = "$saved/Logs/Pelagic.log"
    if ($process.ExitCode -or !(Select-String -LiteralPath $log -SimpleMatch 'DiveCheck passed' -Quiet)) {
        throw "Input or menu check failed. See $log."
    }
    foreach ($index in 0..5) {
        $shot = Get-Item "$saved/Panel$index.png"
        if ($shot.LastWriteTime -lt $start -or $shot.Length -lt 1024) {throw "Missing or stale menu capture for $index"}
    }
    "Input and six panel checks passed."
    return
}
$options += @("-DiveBench","-WaterDetail=$WaterDetail","-unattended","-NoVSync","-NoScreenMessages","-NoPause","-NoLoadingScreen","-ExecCmds=`"t.MaxFPS 0,r.ScreenPercentage $RenderScale`"")
if ($WithHUD) { $options += @('-DiveInstruments','-ini:Engine:[Audio]:UnfocusedVolumeMultiplier=1.0'); $prefix = 'Dive' }
else { $options += '-nosound'; $prefix = 'Style' }
$start = Get-Date
$process = Start-Process @launch -ArgumentList $options
if ($process.ExitCode) {throw "Unreal benchmark failed with $($process.ExitCode)"}
foreach ($index in 0..2) {
    $file = Get-Item "$saved/$prefix$index.csv"
    $shot = Get-Item "$saved/$prefix$index.png"
    if ($shot.LastWriteTime -lt $start -or $shot.Length -lt 1024) {throw "Missing or stale capture for $index"}
    $times = Import-Csv $file.FullName
    if ($file.LastWriteTime -lt $start -or $times.Count -ne 600) {throw "Missing or stale frame data for $index"}
    $ordered = @($times | ForEach-Object { [double]$_.ms } | Sort-Object)
    [pscustomobject]@{Style=$index; Frames=$times.Count; MedianMs=($ordered[299]+$ordered[300])/2; P95Ms=$ordered[569]; P99Ms=$ordered[593]}
}
