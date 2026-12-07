[CmdletBinding()] param()
. "$PSScriptRoot\common.ps1"
Enter-Msvc
$tempStage = Join-Path $Output ("stage-" + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force $tempStage | Out-Null
try {
    Invoke-Checked 'cmake' @('--install',$Build,'--prefix',$tempStage)
    Copy-Item "$Mpv\libmpv-2.dll" $tempStage
    Invoke-Checked "$Qt\bin\windeployqt.exe" @('--release','--qmldir',"$Project\qml",'--dir',$tempStage,'--no-compiler-runtime',"$tempStage\RViewer.exe")
    $crt = Get-ChildItem "$env:VCToolsRedistDir\x64" -Directory -Filter 'Microsoft.VC*.CRT' | Select-Object -First 1
    if (-not $crt) { throw 'Install the MSVC v143 x64 redistributable files with Visual Studio.' }
    Copy-Item "$($crt.FullName)\*.dll" $tempStage
    @('[Paths]','Prefix=.','Plugins=.','QmlImports=qml') | Set-Content "$tempStage\qt.conf" -Encoding Ascii
    Copy-Item "$Project\licenses" $tempStage -Recurse
    Copy-Item "$Mpv\LICENSE.LGPL" "$tempStage\licenses\libmpv-LICENSE.LGPL"
    Copy-Item "$Project\SHORTCUTS.md" $tempStage
    $probe = Join-Path $tempStage 'runtime-report.json'
    Invoke-IsolatedApp "$tempStage\RViewer.exe" "--runtime-report `"$probe`"" $tempStage
    # Run the production scene against only the deployed DLLs. Test support is removed before packaging.
    Copy-Item "$Build\viewer_test.exe","$Qt\bin\Qt6Test.dll" $tempStage
    Invoke-IsolatedApp "$tempStage\viewer_test.exe" "-o `"$Output\staged-tests.txt`",txt" $tempStage 240
    Remove-Item "$tempStage\viewer_test.exe","$tempStage\Qt6Test.dll"
    $stage = Join-Path $Output 'stage'
    $backup = "$tempStage-previous"
    if (Test-Path $stage) { Move-Item $stage $backup }
    try { Move-Item $tempStage $stage }
    catch { if (Test-Path $backup) { Move-Item $backup $stage }; throw }
    if (Test-Path $backup) { Remove-Item -Recurse -Force $backup }
    Write-Host "Portable application staged at $stage"
} finally {
    if (Test-Path $tempStage) { Remove-Item -Recurse -Force $tempStage }
}
