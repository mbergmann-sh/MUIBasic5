# MUIBasic5 - run compiled programs on an emulated A500: 68000 with 7 MHz, 512 KB
# chip and 512 KB slow memory, AmigaOS 3.2 from ROM, cycle by cycle.
#
#   powershell -ExecutionPolicy Bypass -File tools\run-a500.ps1 tests\emu\a500.script -Files dir,dir
#
# This opens a WinUAE window. Ask the user before running it on a computer
# somebody is working at. Nothing in local\ outside of local\test is changed.
#
# The script runs as part of the startup sequence, with MB5TEST: as current
# directory, where the directories given with -Files are. Every name.expected
# is compared with name.out. Results go to build\emu\a500\.
param(
    [Parameter(Mandatory = $true, Position = 0)][string]$Script,
    [string[]]$Files = @(),
    [int]$Timeout = 900,
    [string]$WinUAE = $(if ($env:WINUAE) { $env:WINUAE } else { 'D:\winUAE\winuae64.exe' })
)
$ErrorActionPreference = 'Stop'
$root   = Split-Path -Parent $PSScriptRoot
$local  = Join-Path $root 'local'
$test   = Join-Path $local 'test'
$wb     = Join-Path $test 'wb500'
$rom    = Join-Path $local 'Workbench\Downloads\Update3.2.3\ROMs\CDTVA500A600A2000.47.115.rom'
$share  = Join-Path $test ('a500-' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
$result = Join-Path $root 'build\emu\a500'
$latin1 = [Text.Encoding]::GetEncoding(28591)

function Write-Amiga([string]$Path, [string]$Text) {
    [IO.File]::WriteAllText($Path, $Text.Replace("`r`n", "`n"), $latin1)
}

# --- as little system as possible: no Workbench, no SetPatch
New-Item -ItemType Directory -Force "$wb\C", "$wb\Libs", "$wb\S", "$wb\L", $share, $result | Out-Null
foreach ($n in 'Assign', 'Execute', 'List', 'Type', 'Version', 'Avail') {
    if (Test-Path "$local\Workbench\C\$n") { Copy-Item "$local\Workbench\C\$n" "$wb\C" -Force }
}
Copy-Item "$local\Workbench\Libs\mathieee*.library" "$wb\Libs" -Force
foreach ($f in $Files) { Copy-Item (Resolve-Path $f) $share -Recurse }
Write-Amiga "$share\run.script" ([IO.File]::ReadAllText((Resolve-Path $Script)))
Write-Amiga "$wb\S\Startup-Sequence" ("FailAt 30`nAssign ENV: RAM:`nAssign T: RAM:`nCD MB5TEST:`n" +
    "Execute run.script >output.txt`nEcho >MB5TEST:done `"done`"`n")

$cfg = @(
    'config_description=MUIBasic5 A500 tests', 'use_gui=no', 'sound_output=interrupts'
    'win32.start_not_captured=true', 'win32.inactive_pause=false', 'win32.iconified_pause=false'
    "kickstart_rom_file=$rom", 'chipset=ocs', 'ntsc=false', 'cpu_model=68000', 'cpu_speed=real'
    'cpu_compatible=true', 'cpu_cycle_exact=true', 'cpu_memory_cycle_exact=true'
    'blitter_cycle_exact=true', 'cachesize=0', 'chipmem_size=1', 'bogomem_size=2'
    'fastmem_size=0', 'nr_floppies=1', 'floppy0type=0', 'gfx_width=720', 'gfx_height=568'
    'gfx_width_windowed=720', 'gfx_height_windowed=568', 'gfx_fullscreen_amiga=false'
    "filesystem2=rw,DH0:System:$wb,0", "filesystem2=rw,DH1:MB5TEST:$share,-128"
)
$cfgFile = Join-Path $test 'mb5-a500.uae'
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
if (Test-Path "$share\output.txt") {
    Copy-Item "$share\output.txt" $result
    [IO.File]::ReadAllText("$share\output.txt", $latin1)
}
& powershell -NoProfile -ExecutionPolicy Bypass -File "$PSScriptRoot\compare-output.ps1" $share | Tee-Object "$result\compare.txt"
if (-not $ok) { "FAILED (timeout or WinUAE ended), see $result\timeout.png"; exit 1 }
if ($LASTEXITCODE -ne 0) { "FAILED (see comparison): $result"; exit 1 }
"Finished: $result"; exit 0
