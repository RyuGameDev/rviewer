[CmdletBinding()] param()
. "$PSScriptRoot\common.ps1"
Enter-Msvc
New-Item -Force -ItemType Directory $Deps | Out-Null
$venv = Join-Path $Deps 'python'
if (-not (Test-Path "$venv\Scripts\python.exe")) { Invoke-Checked 'py' @('-3','-m','venv',$venv) }
$python = "$venv\Scripts\python.exe"
Invoke-Checked $python @('-m','pip','install','--disable-pip-version-check','aqtinstall==3.3.0')
if (-not ((Test-Path "$Qt\bin\windeployqt.exe") -and (Test-Path "$Qt\plugins\imageformats\qtiff.dll"))) {
    Invoke-Checked $python @('-m','aqt','install-qt','windows','desktop',$QtVersion,'win64_msvc2022_64','-O',"$Deps\Qt",'-m','qtimageformats')
}
$asset = 'libmpv-v0.42.0-x86_64-w64-mingw32-lgpl.zip'
$expected = '8e5f77430efc53ef175804ba6618527e3af0448a0dcabf04d3cc72659d1a6fce'
$zip = Join-Path $Deps $asset
if (-not (Test-Path $zip) -or (Get-FileHash $zip).Hash -ne $expected) {
    Invoke-WebRequest -UseBasicParsing "https://github.com/mpv-player/mpv/releases/download/v0.42.0/$asset" -OutFile $zip
}
if ((Get-FileHash $zip).Hash -ne $expected) { throw 'The libmpv archive failed its pinned SHA-256 check.' }
Expand-Archive $zip $Mpv -Force
# The upstream DLL exports a C ABI. Produce an MSVC import library from its actual export table.
$exports = & dumpbin /nologo /exports "$Mpv\libmpv-2.dll"
if ($LASTEXITCODE -ne 0) { throw 'Cannot read the libmpv exports.' }
$symbols = @($exports | ForEach-Object { if ($_ -match '^\s*\d+\s+[0-9A-Fa-f]+\s+[0-9A-Fa-f]+\s+(mpv_\w+)\s*$') { $Matches[1] } })
if ('mpv_render_context_create' -notin $symbols -or 'mpv_initialize' -notin $symbols) { throw 'The DLL lacks the required libmpv exports.' }
New-Item -Force -ItemType Directory "$Mpv\lib" | Out-Null
@('LIBRARY libmpv-2.dll','EXPORTS') + $symbols | Set-Content "$Mpv\mpv.def" -Encoding Ascii
Invoke-Checked 'lib.exe' @('/nologo','/machine:x64',"/def:$Mpv\mpv.def","/out:$Mpv\lib\mpv.lib")
Write-Host "Qt $QtVersion and libmpv 0.42.0 are ready."
