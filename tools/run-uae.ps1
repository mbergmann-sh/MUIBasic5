# MUIBasic5 - run an AmigaDOS script in WinUAE and collect output and screenshots.
#
#   powershell -ExecutionPolicy Bypass -File tools\run-uae.ps1 tests\emu\muiwindow.script
#
# This opens a WinUAE window on the desktop for about 30 seconds. Ask the user
# before running it on a computer somebody is working at.
#
# The original test system in local\ is never changed. It is copied once to
# local\test\Workbench; -Refresh copies it again. The configuration is derived
# from the one in local\ and written to local\test\mb5-test.uae.
#
# The script runs with MB5TEST: as current directory. MB5TEST: holds
#   build\*, icons\   copied from the repository
#   extra files       given with -Files
#   shot              "Execute MB5TEST:shot name" takes a screenshot
# -Cpu 68030-50 emulates a 68030 with 50 MHz cycle by cycle (slow to boot; give a
# longer -Timeout). The default is the 68040 at full speed from the base file.
# Memory and graphics card stay faster than on a real machine.
# Every name.expected in the extra files is compared with the name.out that the
# script has written next to it.
# Results go to build\emu\<script name>\: output.txt and *.png
# Exit code: 0 the script ran to its end and printed no line starting with FAIL,
# 1 otherwise. Screenshots still have to be looked at.
param(
    [Parameter(Mandatory = $true, Position = 0)][string]$Script,
    [string[]]$Files = @(),
    [int]$Timeout = 180,
    [string]$WinUAE = $(if ($env:WINUAE) { $env:WINUAE } else { 'D:\winUAE\winuae64.exe' }),
    [ValidateSet('68040', '68030-50')][string]$Cpu = '68040',
    [switch]$Refresh
)
$ErrorActionPreference = 'Stop'
$root   = Split-Path -Parent $PSScriptRoot
$local  = Join-Path $root 'local'
$test   = Join-Path $local 'test'
$wb     = Join-Path $test 'Workbench'
$share  = Join-Path $test 'share'
$name   = [IO.Path]::GetFileNameWithoutExtension($Script)
$result = Join-Path $root "build\emu\$name$(if ($Cpu -ne '68040') { "-$Cpu" })"

function Write-Amiga([string]$Path, [string]$Text) {
    $latin1 = [Text.Encoding]::GetEncoding(28591)
    [IO.File]::WriteAllText($Path, $Text.Replace("`r`n", "`n"), $latin1)
}

# --- private copy of the test system
# robocopy also copies the NTFS streams in which WinUAE keeps Amiga attributes.
if ($Refresh -or -not (Test-Path "$wb\S\Startup-Sequence")) {
    robocopy "$local\Workbench" $wb /MIR /XD "$local\Workbench\Downloads" /NFL /NDL /NJH /NJS | Out-Null
    if ($LASTEXITCODE -ge 8) { throw "Copying the test system failed ($LASTEXITCODE)" }
}
$us = [IO.File]::ReadAllText("$local\Workbench\S\User-Startup", [Text.Encoding]::GetEncoding(28591))
Write-Amiga "$wb\S\User-Startup" ($us + "`nRun >NIL: <NIL: Execute MB5TEST:boot`n")

# --- shared directory
if (Test-Path $share) { Remove-Item $share -Recurse -Force }
New-Item -ItemType Directory -Force $share, $result | Out-Null
Remove-Item "$result\*" -Force -ErrorAction SilentlyContinue
if (Test-Path "$root\build") {
    New-Item -ItemType Directory "$share\build" | Out-Null
    Get-ChildItem "$root\build" -File | Where-Object Extension -notin '.o', '.d' |
        Copy-Item -Destination "$share\build"
}
Copy-Item "$root\icons" "$share\icons" -Recurse
foreach ($f in $Files) { Copy-Item $f $share -Recurse }
Write-Amiga "$share\test.script" ([IO.File]::ReadAllText((Resolve-Path $Script)))
Write-Amiga "$share\boot" @'
FailAt 30
Wait 5
CD MB5TEST:
If EXISTS MB5TEST:resume
  ; A diagnostic script wants to go on after a crash; it has to keep count.
Else
If EXISTS MB5TEST:started
  ; The machine has crashed and rebooted: do not start over.
  ; ExecBase->LastAlert: error number and task address
  Rx >MB5TEST:alert.txt "say 'last alert' c2x(import(d2c(c2d(import('00000004'x,4))+514,4),8))"
  Echo "crash" >MB5TEST:crashed
  Quit
EndIf
EndIf
Echo "yes" >MB5TEST:started
Stack 65536
Execute MB5TEST:test.script >MB5TEST:output.txt
Echo "done" >MB5TEST:done
'@
Write-Amiga "$share\shot" @'
.key NAME/A
.bra {
.ket }
Echo "{NAME}" >MB5TEST:shot.tmp
Rename MB5TEST:shot.tmp MB5TEST:shot.req
Lab again
Wait 1
If EXISTS MB5TEST:shot.req
  Skip again BACK
EndIf
'@

# --- configuration
$base = Get-ChildItem $local -Filter *.uae | Select-Object -First 1
if (-not $base) { throw "No .uae file in $local" }
$rom = Get-Item "$local\A4000.47.115.rom"
$cfg = Get-Content $base.FullName | Where-Object {
    $_ -notmatch '^(filesystem2?|uaehf\d+|use_gui|kickstart_rom_file|kickstart_rom_file_id|config_description|sound_output|win32\.start_not_captured|win32\.inactive_pause|win32\.iconified_pause)='
}
$cfg += 'config_description=MUIBasic5 automatic tests'
$cfg += 'use_gui=no', 'sound_output=none', 'win32.start_not_captured=true'
$cfg += 'win32.inactive_pause=false', 'win32.iconified_pause=false'
$cfg += "kickstart_rom_file=$($rom.FullName)"
$cfg += "filesystem2=rw,DH0:Workbench:$wb,0"
$cfg += "filesystem2=ro,DH1:Work:$local\Work,-128"
$cfg += "filesystem2=rw,DH2:MB5TEST:$share,-128"
if ($Cpu -eq '68030-50') {
    $cfg = $cfg | Where-Object {
        $_ -notmatch '^(cpu_\w+|fpu_model|mmu_model|cachesize|blitter_cycle_exact|cycle_exact)='
    }
    $cfg += 'cpu_model=68030', 'fpu_model=68882', 'cachesize=0', 'cpu_speed=real'
    $cfg += 'cpu_24bit_addressing=false', 'cpu_compatible=true', 'cpu_data_cache=true'
    $cfg += 'cpu_cycle_exact=true', 'cpu_memory_cycle_exact=true', 'blitter_cycle_exact=true'
    $cfg += 'cpu_frequency=50000000'
}
$cfgFile = Join-Path $test 'mb5-test.uae'
Write-Amiga $cfgFile (($cfg -join "`n") + "`n")

Add-Type -ReferencedAssemblies System.Drawing @'
using System; using System.Drawing; using System.Runtime.InteropServices;
public static class Mb5Shot {
    [StructLayout(LayoutKind.Sequential)] struct R { public int l, t, r, b; }
    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out R r);
    [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] static extern bool EnableWindow(IntPtr h, bool on);
    [DllImport("user32.dll")] static extern bool ShowWindow(IntPtr h, int cmd);
    /* Keys and clicks of the user must not get into the test, and the test must
       not take the focus away: disable the window; if it is in front, minimise
       it (Windows then activates the previous window) and show it again without
       activating it. */
    public static void Shield(IntPtr h) {
        if (h == IntPtr.Zero) return;
        EnableWindow(h, false);
        if (GetForegroundWindow() == h) { ShowWindow(h, 7); ShowWindow(h, 4); }
    }
    public static void Unshield(IntPtr h) { if (h != IntPtr.Zero) EnableWindow(h, true); }
    [DllImport("user32.dll")] static extern bool PrintWindow(IntPtr h, IntPtr dc, uint f);
    public static bool Save(IntPtr h, string file) {
        R r; if (!GetWindowRect(h, out r) || r.r <= r.l || r.b <= r.t) return false;
        using (Bitmap b = new Bitmap(r.r - r.l, r.b - r.t)) {
            bool ok;
            using (Graphics g = Graphics.FromImage(b)) {
                IntPtr dc = g.GetHdc();
                ok = PrintWindow(h, dc, 2);          /* PW_RENDERFULLCONTENT */
                g.ReleaseHdc(dc);
            }
            b.Save(file, System.Drawing.Imaging.ImageFormat.Png);
            return ok;
        }
    }
}
'@

# --- run; only the process started here is ever stopped
# One start per call. If the user closes the window, the run ends: never retry.
$ok = $false
$uae = Start-Process $WinUAE -PassThru -ArgumentList '-f', "`"$cfgFile`"", '-s', 'use_gui=no'
try {
    $end = (Get-Date).AddSeconds($Timeout)
    while ((Get-Date) -lt $end -and -not $uae.HasExited) {
        $uae.Refresh()
        [Mb5Shot]::Shield($uae.MainWindowHandle)
        if (Test-Path "$share\shot.req") {
            Start-Sleep -Milliseconds 300
            $shot = (Get-Content "$share\shot.req" -TotalCount 1).Trim()
            $uae.Refresh()
            if (-not [Mb5Shot]::Save($uae.MainWindowHandle, "$result\$shot.png")) {
                Write-Warning "Screenshot $shot failed"
            }
            Remove-Item "$share\shot.req" -Force
        }
        if (Test-Path "$share\done") { $ok = $true; break }
        if (Test-Path "$share\crashed") {
            'The Amiga crashed and rebooted'
            Get-Content "$share\alert.txt" -ErrorAction SilentlyContinue
            break
        }
        Start-Sleep -Milliseconds 300
    }
    if (-not $ok) {
        $uae.Refresh()
        if ($uae.HasExited) { "WinUAE was closed or ended after $([int]((Get-Date) - $uae.StartTime).TotalSeconds) s, exit code $($uae.ExitCode)" }
        elseif (-not [Mb5Shot]::Save($uae.MainWindowHandle, "$result\timeout.png")) { "Timeout, and no WinUAE window to capture" }
    }
} finally {
    # Close the window like a user would; kill only if that does not work.
    if (-not $uae.HasExited) {
        $uae.Refresh()
        [Mb5Shot]::Unshield($uae.MainWindowHandle)
        [void]$uae.CloseMainWindow()
        if (-not $uae.WaitForExit(5000)) { Stop-Process -Id $uae.Id -Force }
    }
}
if (Test-Path "$share\output.txt") {
    Copy-Item "$share\output.txt" $result
    Get-Content "$share\output.txt"
}
if (-not $ok) { "FAILED (timeout or WinUAE ended): $result"; exit 1 }
& powershell -NoProfile -ExecutionPolicy Bypass -File "$PSScriptRoot\compare-output.ps1" $share | Tee-Object "$result\compare.txt"
if ($LASTEXITCODE -ne 0) { "FAILED (see comparison): $result"; exit 1 }
if (Select-String -Path "$result\output.txt" -Pattern '^FAIL' -Quiet) {
    "FAILED (see output): $result"; exit 1
}
"Finished: $result"; exit 0
