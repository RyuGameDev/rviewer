[CmdletBinding()] param()
. "$PSScriptRoot\common.ps1"
Enter-Msvc
if (-not (Test-Path "$Mpv\lib\mpv.lib")) { throw 'Run scripts\setup-dependencies.ps1 first.' }
Push-Location $Project
try {
    Invoke-Checked 'cmake' @('--preset','windows-release')
    Invoke-Checked 'cmake' @('--build','--preset','windows-release')
    Invoke-Checked 'ctest' @('--preset','windows-release')
} finally { Pop-Location }
