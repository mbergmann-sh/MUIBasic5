# MUIBasic5 - run programs in the original AmigaBASIC under Kickstart 1.3.
#
#   powershell -ExecutionPolicy Bypass -File tools\run-amigabasic.ps1 tests\amigabasic\first.bas
#
# AmigaBASIC is only started, never examined. Ask the user before running this
# on a computer somebody is working at: it opens a WinUAE window.
#
# Needed in local\ (never in the repository):
#   kickstart-130-a1000.adf     Kickstart disk; holds the plain 1.3 ROM image
#   workbench-134-1-system.adf, workbench-134-2-extras.adf
# and xdftool (amitools) in WSL to unpack the disks once to local\test\.
#
# Each program is started as "AmigaBASIC name" with MB5TEST: as current
# directory and has to end with SYSTEM. AmigaBASIC stops at an error with a
# requester; then the run ends with the timeout and a screenshot.
# With -Alone n the next program is started after n seconds in any case.
# Everything the programs have written goes to build\amigabasic\<first program>\.
# Exit code: 0 all programs have ended, 1 otherwise.
param(
    [Parameter(Mandatory = $true, Position = 0)][string[]]$Programs,
    [int]$Timeout = 120,
    [string[]]$Files = @(), # only copied, for CHAIN and OPEN
    [int]$Alone = 0,        # seconds per program: start each as a process of its own
    [string]$WinUAE = $(if ($env:WINUAE) { $env:WINUAE } else { 'D:\winUAE\winuae64.exe' })
)
$ErrorActionPreference = 'Stop'
$root   = Split-Path -Parent $PSScriptRoot
$local  = Join-Path $root 'local'
$test   = Join-Path $local 'test'
$wb     = Join-Path $test 'wb13'
$rom    = Join-Path $test 'kick13.rom'
$name   = [IO.Path]::GetFileNameWithoutExtension($Programs[0])
$share  = Join-Path $test ('basic13-' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
$result = Join-Path $root "build\amigabasic\$name"
$latin1 = [Text.Encoding]::GetEncoding(28591)

function Write-Amiga([string]$Path, [string]$Text) {
    [IO.File]::WriteAllText($Path, $Text.Replace("`r`n", "`n"), $latin1)
}

New-Item -ItemType Directory -Force $test, $share, $result | Out-Null
if (-not (Test-Path $rom)) {
    $disk = [IO.File]::ReadAllBytes("$local\kickstart-130-a1000.adf")
    $image = New-Object byte[] 262144
    [Array]::Copy($disk, 512, $image, 0, 262144)
    [IO.File]::WriteAllBytes($rom, $image)
}
if (-not (Test-Path "$wb\AmigaBASIC")) {
    Push-Location $root
    try { & wsl bash tools/unpack-wb13.sh } finally { Pop-Location }
    if (-not (Test-Path "$wb\AmigaBASIC")) { throw 'Unpacking the 1.3 disks failed' }
}

foreach ($p in $Files) {
    Write-Amiga "$share\$(Split-Path -Leaf $p)" $latin1.GetString([IO.File]::ReadAllBytes((Resolve-Path $p)))
}
$start = "FailAt 30`nStack 20000`nCD MB5TEST:`n"
foreach ($p in $Programs) {
    $file = Split-Path -Leaf $p
    $bytes = [IO.File]::ReadAllBytes((Resolve-Path $p))
    if ($bytes[0] -eq 0xF5) { [IO.File]::WriteAllBytes("$share\$file", $bytes) }  # tokenised
    else { Write-Amiga "$share\$file" $latin1.GetString($bytes) }
    $start += "Echo >MB5TEST:running `"$file`"`n"
    if ($Alone) { $start += "Run >NIL: SYS:AmigaBASIC $file`nWait $Alone`n" }
    else { $start += "SYS:AmigaBASIC $file`n" }
}
Write-Amiga "$wb\s\startup-sequence" ($start + "Echo >MB5TEST:done `"done`"`n")

$cfg = @(
    'config_description=MUIBasic5 AmigaBASIC tests', 'use_gui=no', 'sound_output=interrupts'
    'win32.start_not_captured=true', 'win32.inactive_pause=false', 'win32.iconified_pause=false'
    "kickstart_rom_file=$rom", 'chipset=ocs', 'ntsc=false', 'cpu_model=68000', 'cpu_speed=max'
    'cpu_compatible=false', 'cpu_cycle_exact=false', 'chipmem_size=1', 'bogomem_size=2'
    'fastmem_size=2', 'nr_floppies=1', 'floppy0type=0', 'gfx_width=720', 'gfx_height=568'
    'gfx_width_windowed=720', 'gfx_height_windowed=568', 'gfx_fullscreen_amiga=false'
    "filesystem2=rw,DH0:System:$wb,0", "filesystem2=rw,DH1:MB5TEST:$share,-128"
)
$cfgFile = Join-Path $test 'mb5-basic13.uae'
Write-Amiga $cfgFile (($cfg -join "`n") + "`n")
. "$PSScriptRoot\uae-window.ps1"

# One start per call; only the process started here is ever stopped.
$ok = $false
$uae = Start-Process $WinUAE -PassThru -ArgumentList '-f', "`"$cfgFile`"", '-s', 'use_gui=no'
try {
    $end = (Get-Date).AddSeconds($Timeout)
    while ((Get-Date) -lt $end -and -not $uae.HasExited) {
        $uae.Refresh()
        [Mb5Shot]::Shield($uae.MainWindowHandle)
        if (Test-Path "$share\done") { $ok = $true; break }
        Start-Sleep -Milliseconds 300
    }
    if (-not $ok -and -not $uae.HasExited) {
        $uae.Refresh()
        [void][Mb5Shot]::Save($uae.MainWindowHandle, "$result\timeout.png")
    }
} finally {
    if (-not $uae.HasExited) {
        $uae.Refresh()
        [Mb5Shot]::Unshield($uae.MainWindowHandle)
        [void]$uae.CloseMainWindow()
        if (-not $uae.WaitForExit(5000)) { Stop-Process -Id $uae.Id -Force }
    }
}
"Window put into the background: $([Mb5Shot]::Moves) times"
Get-ChildItem $share -File | Where-Object Name -notin 'done', 'running' |
    Copy-Item -Destination $result -Force
if (-not $ok) {
    $at = if (Test-Path "$share\running") { (Get-Content "$share\running" -TotalCount 1) } else { 'boot' }
    "FAILED at $at, see $result\timeout.png"; exit 1
}
"Finished: $result"; exit 0
