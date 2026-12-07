[CmdletBinding(DefaultParameterSetName='Installed')]
param(
    [Parameter(Mandatory,ParameterSetName='Installed')][string]$InstalledPath,
    [Parameter(Mandatory,ParameterSetName='Installer')][string]$Installer
)
. "$PSScriptRoot\common.ps1"
if (-not [Environment]::Is64BitProcess) { throw 'Run this check from x64 PowerShell.' }
$testingInstaller = $PSCmdlet.ParameterSetName -eq 'Installer'
$work = Join-Path ([IO.Path]::GetTempPath()) ("RViewer check " + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory $work | Out-Null
$registration = 'HKCU:\Software\RegisteredApplications'
$classes = 'HKCU:\Software\Classes'
function Read-Registry([string]$key,[string]$name) {
    if (Test-Path -LiteralPath $key) { return (Get-Item -LiteralPath $key).GetValue($name,$null) }
    return $null
}
function Assert-Equal($value,$expected,[string]$message) {
    if ($value -cne $expected) { throw "$message. Expected [$expected], got [$value]." }
}
function Get-OtherJpgOffers {
    $key="$classes\.jpg\OpenWithProgids"
    if (Test-Path $key) { return @((Get-Item $key).GetValueNames() | Where-Object { $_ -notlike 'RViewer.*' } | Sort-Object) -join '|' }
    return ''
}
$choice = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\FileExts\.jpg\UserChoice'
$originalChoice = Read-Registry $choice 'ProgId'
$originalHash = Read-Registry $choice 'Hash'
$originalOffers = Get-OtherJpgOffers
$createdInstall = $false
try {
    if ($testingInstaller) {
        foreach ($base in @('HKCU:','HKLM:')) {
            if ((Read-Registry "$base\Software\RegisteredApplications" 'RViewer') -or
                (Test-Path "$base\Software\Classes\Applications\RViewer.exe") -or
                (Test-Path "$base\Software\Microsoft\Windows\CurrentVersion\Uninstall\{45797567-817E-48EE-8DE4-1DDBDCC4ECB1}_is1")) {
                throw 'Installer lifecycle testing requires a clean Windows account or VM. Use -InstalledPath to check the existing installation.'
            }
        }
        $InstalledPath=Join-Path $work 'Installed RViewer'
        $installerPath=(Resolve-Path -LiteralPath $Installer).Path
        $arguments="/CURRENTUSER /VERYSILENT /SUPPRESSMSGBOXES /NORESTART /DIR=`"$InstalledPath`" /LOG=`"$work\install.log`""
        Invoke-IsolatedApp $installerPath $arguments $work
        $createdInstall=$true
        Invoke-IsolatedApp $installerPath $arguments $work
    }
    $app=Join-Path $InstalledPath 'RViewer.exe'
    $inventory=Join-Path $work 'runtime.json'
    Invoke-IsolatedApp $app "--runtime-report `"$inventory`"" $work
    $runtime=Get-Content -Raw $inventory | ConvertFrom-Json
    if ($runtime.missing.Count) { throw 'The installed application reports missing media capabilities.' }
    if (-not (Read-Registry $registration 'RViewer')) {
        $registration = 'HKLM:\Software\RegisteredApplications'
        $classes = 'HKLM:\Software\Classes'
    }
    Assert-Equal (Read-Registry $registration 'RViewer') 'Software\RViewer\Capabilities' 'Application registration'
    $hive = $classes.Substring(0,5)
    $caps = "$hive\Software\RViewer\Capabilities\FileAssociations"
    $openCommand = '"'+$app+'" --explorer "%1"'
    $openVerb = '{0977E7F1-0552-4F0A-A239-02C9B6FC5032}'
    Assert-Equal (Read-Registry "$classes\CLSID\$openVerb\LocalServer32" '') ('"'+$app+'" --explorer-server') 'Explorer selection handler'
    Assert-Equal (Read-Registry "$classes\Applications\RViewer.exe\shell\open\DropTarget" 'Clsid') $openVerb 'Open With selection handler'
    foreach ($ext in @($runtime.images)+@($runtime.videos)) {
        $id=Read-Registry $caps ".$ext"
        if (-not $id -or $id -notlike 'RViewer.*') { throw "Missing ProgID for .$ext." }
        Assert-Equal (Read-Registry "$classes\$id\shell\open\command" '') $openCommand "Open command for .$ext"
        Assert-Equal (Read-Registry "$classes\$id\shell\open\DropTarget" 'Clsid') $openVerb "Selection handler for .$ext"
        if ($id -notin (Get-Item "$classes\.$ext\OpenWithProgids").GetValueNames()) { throw "Missing Open With entry for .$ext." }
        if (".$ext" -notin (Get-Item "$classes\Applications\RViewer.exe\SupportedTypes").GetValueNames()) { throw "Missing SupportedTypes entry for .$ext." }
    }
    $sample = Join-Path $work ('Portrait ' + [char]0x96ea + '.png')
    Copy-Item "$Project\tests\media\portrait.png" $sample
    $p=Start-Process -FilePath $app -WorkingDirectory $work -ArgumentList ('"'+$sample+'"') -PassThru
    try {
        $p.WaitForInputIdle(8000) | Out-Null
        $timer=[Diagnostics.Stopwatch]::StartNew()
        do { Start-Sleep -Milliseconds 80; $p.Refresh() } while (!$p.HasExited -and !$p.MainWindowTitle.StartsWith([IO.Path]::GetFileName($sample)) -and $timer.Elapsed.TotalSeconds -lt 10)
        if ($p.HasExited -or !$p.MainWindowTitle.StartsWith([IO.Path]::GetFileName($sample))) { throw 'The installed viewer did not open the Unicode path.' }
    } finally { if (!$p.HasExited) { $p.CloseMainWindow() | Out-Null; if (!$p.WaitForExit(5000)) { $p.Kill() } }; $p.Dispose() }
    Assert-Equal (Read-Registry $choice 'ProgId') $originalChoice 'Existing JPG default'
    Assert-Equal (Read-Registry $choice 'Hash') $originalHash 'Existing JPG UserChoice'
} finally {
    if ($createdInstall) {
        $uninstaller = Get-ChildItem -LiteralPath $InstalledPath -Filter 'unins*.exe' | Select-Object -First 1
        if (-not $uninstaller) { throw "No uninstaller at $InstalledPath." }
        Invoke-IsolatedApp $uninstaller.FullName '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART' $work
        if ((Test-Path "$InstalledPath\RViewer.exe") -or (Read-Registry $registration 'RViewer')) { throw 'Uninstall left the executable or registration behind.' }
        foreach ($key in @("$classes\Applications\RViewer.exe","$classes\RViewer.Image.jpg","HKCU:\Software\RViewer\Capabilities")) {
            if (Test-Path $key) { throw "Uninstall left $key behind." }
        }
        Assert-Equal (Get-OtherJpgOffers) $originalOffers 'Other applications in Open With'
        Assert-Equal (Read-Registry $choice 'ProgId') $originalChoice 'JPG default after uninstall'
        Assert-Equal (Read-Registry $choice 'Hash') $originalHash 'UserChoice after uninstall'
    }
}
Write-Host "Windows checks passed. Results are in $work"
