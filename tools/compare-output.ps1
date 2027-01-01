# Compare every name.expected in a directory or its subdirectories (one level) with name.out next to it.
# Console control sequences (CSI ...) and trailing blanks are ignored.
# Prints one OK/FAIL line per pair; exit code 1 if anything differs.
param([Parameter(Mandatory = $true)][string]$Directory)
$latin1 = [Text.Encoding]::GetEncoding(28591)
function Read-Lines([string]$Path) {
    $t = [IO.File]::ReadAllText($Path, $latin1).Replace("`r", '')
    $t = [regex]::Replace($t, '(\x9B|\x1B\[)[0-9;? ]*[@-~]', '')
    , @($t.TrimEnd().Split("`n") | ForEach-Object { $_.TrimEnd() })
}
$bad = 0
foreach ($e in Get-ChildItem $Directory -Recurse -Depth 1 -Filter *.expected) {
    $out = [IO.Path]::ChangeExtension($e.FullName, '.out')
    if (-not (Test-Path $out)) { "FAIL: $($e.Directory.Name) $($e.BaseName) - no output"; $bad++; continue }
    $want = Read-Lines $e.FullName; $got = Read-Lines $out
    $diff = $null
    for ($i = 0; $i -lt [Math]::Max($want.Count, $got.Count); $i++) {
        if ($want[$i] -cne $got[$i]) { $diff = "line $($i + 1): got '$($got[$i])' expected '$($want[$i])'"; break }
    }
    if ($diff) { "FAIL: $($e.Directory.Name) $($e.BaseName) - $diff"; $bad++ } else { "OK: $($e.Directory.Name) $($e.BaseName)" }
}
exit [int]($bad -gt 0)