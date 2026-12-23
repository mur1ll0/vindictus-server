# Runs one script on an analyzed project. CreateMissed.java is the only one that saves into it.
param(
    [Parameter(Mandatory)][ValidateSet('na', 'v169')][string]$Name,
    [Parameter(Mandatory)][ValidateSet('ExportMap.java', 'ExportPseudoC.java', 'CreateMissed.java')][string]$Script,
    [string]$Ghidra = $(if ($env:GHIDRA_INSTALL_DIR) { $env:GHIDRA_INSTALL_DIR } else { 'D:\PROJETOS\VindictusPrivate\Tools\ghidra\ghidra_12.1.4_PUBLIC' }),
    [string]$MaxMemory = '6G',
    [int]$MaxCpu = 6
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot\..\..\..").Path
$log = Join-Path $root ".cache\verification\client-source\$([IO.Path]::GetFileNameWithoutExtension($Script))-$Name.log"
[string[]]$access = if ($Script -ne 'CreateMissed.java') { '-readOnly' }
$env:GHIDRA_HEADLESS_MAXMEM = $MaxMemory
[System.Diagnostics.Process]::GetCurrentProcess().PriorityClass = 'BelowNormal'
& "$Ghidra\support\analyzeHeadless.bat" (Join-Path (Split-Path $root) 'Tools\ghidra-work\client-source') $Name -process client.dll -noanalysis @access `
    -scriptPath "$PSScriptRoot\ghidra" -postScript $Script (Join-Path $root ".cache\client-source\$Name\export") -max-cpu $MaxCpu *> $log
"exit=$LASTEXITCODE log=$log"
exit $LASTEXITCODE
