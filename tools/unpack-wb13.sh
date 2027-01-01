#!/bin/bash
# Unpacks the AmigaOS 1.3 disks from local/ for run-amigabasic.ps1 (called by it).
set -e
cd "$(dirname "$0")/.."
xdf=$(command -v xdftool || echo "$HOME/amitools-venv/bin/xdftool")
out=local/test/wb13
mkdir -p $out
for d in c l libs devs s fonts; do
    "$xdf" local/workbench-134-1-system.adf read $d $out
done
"$xdf" local/workbench-134-2-extras.adf read AmigaBASIC $out
