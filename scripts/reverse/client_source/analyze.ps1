# Imports one client.dll (or, with -Module server, server.dll) into a Ghidra project and runs the whole analysis (hours of one low-priority job).
# Example: ./analyze.ps1 -Name na -Dll .cache/bin_x64/client.dll
param(
    [Parameter(Mandatory)][ValidateSet('na', 'v169')][string]$Name,
    [Parameter(Mandatory)][string]$Dll,
    [ValidateSet('client', 'server')][string]$Module = 'client',
    [string]$Ghidra = $(if ($env:GHIDRA_INSTALL_DIR) { $env:GHIDRA_INSTALL_DIR } else { 'D:\PROJETOS\VindictusPrivate\Tools\ghidra\ghidra_12.1.4_PUBLIC' }),
    [string]$MaxMemory = '8G',
    [int]$MaxCpu = 4
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot\..\..\..").Path
# Ghidra refuses a project path with an element that starts with '.', so it cannot live in .cache.
$projects = Join-Path (Split-Path $root) "Tools\ghidra-work\$Module-source"
$log = Join-Path $root ".cache\verification\$Module-source\analyze-$Name.log"
New-Item -ItemType Directory -Force $projects, (Split-Path $log) | Out-Null
$env:GHIDRA_HEADLESS_MAXMEM = $MaxMemory
[System.Diagnostics.Process]::GetCurrentProcess().PriorityClass = 'BelowNormal'  # inherited by java
& "$Ghidra\support\analyzeHeadless.bat" $projects $Name -import (Resolve-Path $Dll).Path -overwrite `
    -scriptPath "$PSScriptRoot\ghidra" -preScript AnalysisOptions.java -max-cpu $MaxCpu *> $log
"exit=$LASTEXITCODE log=$log"
exit $LASTEXITCODE
