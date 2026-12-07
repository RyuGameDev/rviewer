[CmdletBinding()] param([string]$Iscc)
. "$PSScriptRoot\common.ps1"
& "$PSScriptRoot\deploy.ps1"
& "$PSScriptRoot\associations.ps1" -Inventory "$Output\stage\runtime-report.json" -Destination "$Output\associations.iss"
if (-not $Iscc) {
    $command = Get-Command 'ISCC.exe' -ErrorAction SilentlyContinue
    if ($command) { $Iscc=$command.Source }
    else {
        $Iscc = @("$env:LOCALAPPDATA\Programs\Inno Setup 7\ISCC.exe","$env:ProgramFiles\Inno Setup 7\ISCC.exe",
                  "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe","${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe") |
            Where-Object { Test-Path $_ } | Select-Object -First 1
    }
}
if (-not $Iscc) { throw 'Install Inno Setup 6.4 or newer, or pass -Iscc with the path to ISCC.exe.' }
Invoke-Checked $Iscc @("$Project\installer\setup.iss")
Get-FileHash "$Output\RViewer-Setup-x64.exe"
