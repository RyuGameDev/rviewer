Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$Project = Split-Path -Parent $PSScriptRoot
$Deps = Join-Path $Project '.deps'
$Output = Join-Path $Project 'out'
$Build = Join-Path $Output 'build'
$QtVersion = '6.8.3'
$Qt = Join-Path $Deps "Qt\$QtVersion\msvc2022_64"
$Mpv = Join-Path $Deps 'mpv'
$Publisher = 'RViewer Project'

function Invoke-Checked {
    param([string]$Tool, [string[]]$Arguments)
    & $Tool @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Tool exited with code $LASTEXITCODE." }
}

function Enter-Msvc {
    if (-not [Environment]::Is64BitOperatingSystem) { throw 'RViewer requires x64 Windows.' }
    if (-not $env:VCToolsInstallDir -or $env:VSCMD_ARG_TGT_ARCH -ne 'x64') {
        $find = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
        if (-not (Test-Path $find)) { throw 'Install Visual Studio 2022 Build Tools with Desktop development with C++ and the Windows SDK.' }
        $vs = & $find -latest -products '*' -version '[17.0,18.0)' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if (-not $vs) { throw 'MSVC v143 x64 build tools were not found.' }
        $dev = Join-Path $vs 'Common7\Tools\VsDevCmd.bat'
        $lines = & $env:ComSpec /d /s /c ('"call "{0}" -arch=x64 -host_arch=x64 >nul && set"' -f $dev)
        if ($LASTEXITCODE -ne 0) { throw 'The Visual Studio developer environment did not initialize.' }
        foreach ($line in $lines) {
            $i = $line.IndexOf('=')
            if ($i -gt 0) { [Environment]::SetEnvironmentVariable($line.Substring(0,$i),$line.Substring($i+1),'Process') }
        }
    }
    $env:QTDIR = $Qt
    $env:QT_PLUGIN_PATH = "$Qt\plugins"
    $env:QML_IMPORT_PATH = "$Qt\qml"
    $env:PATH = "$Qt\bin;$Mpv;$env:PATH"
}

function Invoke-IsolatedApp {
    param([string]$Executable, [string]$CommandLine, [string]$Directory, [int]$Timeout = 180)
    $start = New-Object Diagnostics.ProcessStartInfo
    $start.FileName = $Executable
    $start.WorkingDirectory = $Directory
    $start.Arguments = $CommandLine
    $start.UseShellExecute = $false
    $start.EnvironmentVariables['PATH'] = "$env:SystemRoot\System32;$env:SystemRoot"
    foreach ($key in @('QTDIR','QT_PLUGIN_PATH','QT_QPA_PLATFORM_PLUGIN_PATH','QML_IMPORT_PATH','QML2_IMPORT_PATH','QT_QPA_PLATFORM','QT_QUICK_BACKEND')) {
        $start.EnvironmentVariables.Remove($key)
    }
    $process = [Diagnostics.Process]::Start($start)
    try {
        if (-not $process.WaitForExit($Timeout * 1000)) { $process.Kill(); throw "Timed out running $Executable." }
        if ($process.ExitCode -ne 0) { throw "$Executable exited with code $($process.ExitCode)." }
    } finally { $process.Dispose() }
}
