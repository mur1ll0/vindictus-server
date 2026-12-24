# Runs one script on an analyzed project. CreateMissed.java is the only one that saves into it.
param(
    [Parameter(Mandatory)][ValidateSet('na', 'v169')][string]$Name,
    [Parameter(Mandatory)][ValidateSet('ExportMap.java', 'ExportPseudoC.java', 'CreateMissed.java')][string]$Script,
    [ValidatePattern('^\w+$')][string]$Module = 'client',
    [string]$Ghidra = $(if ($env:GHIDRA_INSTALL_DIR) { $env:GHIDRA_INSTALL_DIR } else { 'D:\PROJETOS\VindictusPrivate\Tools\ghidra\ghidra_12.1.4_PUBLIC' }),
    [string]$MaxMemory = '6G',
    [int]$MaxCpu = 4
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot\..\..\..").Path
$log = Join-Path $root ".cache\verification\$Module-source\$([IO.Path]::GetFileNameWithoutExtension($Script))-$Name.log"
[string[]]$access = if ($Script -ne 'CreateMissed.java') { '-readOnly' }
$env:GHIDRA_HEADLESS_MAXMEM = $MaxMemory
[System.Diagnostics.Process]::GetCurrentProcess().PriorityClass = 'BelowNormal'
# -process takes no file name: a project holds one DLL, and Ghidra compares the case (StudioRender.dll).
& "$Ghidra\support\analyzeHeadless.bat" (Join-Path (Split-Path $root) "Tools\ghidra-work\$Module-source") $Name -process -noanalysis @access `
    -scriptPath "$PSScriptRoot\ghidra" -postScript $Script (Join-Path $root ".cache\$Module-source\$Name\export") -max-cpu $MaxCpu *> $log
"exit=$LASTEXITCODE log=$log"
exit $LASTEXITCODE
