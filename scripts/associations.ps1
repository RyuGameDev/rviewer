param([Parameter(Mandatory)][string]$Inventory, [Parameter(Mandatory)][string]$Destination)
$ErrorActionPreference = 'Stop'
$info = Get-Content -Raw $Inventory | ConvertFrom-Json
if ($info.missing.Count -gt 0) { throw 'The staged runtime has missing codecs, demuxers or image plugins.' }
$entries = foreach ($kind in @('images','videos')) {
    $category = if ($kind -eq 'images') { 'Image' } else { 'Video' }
    foreach ($ext in $info.$kind) {
        if ($ext -notmatch '^[a-z0-9]+$') { throw "Invalid extension: $ext" }
        $id = "RViewer.$category.$ext"
        $base = 'Root: HKA; Subkey: "Software\Classes\'
        $base + $id + '"; ValueType: string; ValueData: "RViewer ' + $ext.ToUpper() + ' ' + $category + '"; Flags: uninsdeletekey'
        $base + $id + '\DefaultIcon"; ValueType: string; ValueData: """{app}\RViewer.exe"",0"'
        $base + $id + '\shell\open"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"'
        $base + $id + '\shell\open\DropTarget"; ValueType: string; ValueName: "Clsid"; ValueData: "{#OpenVerbId}"'
        $base + $id + '\shell\open\command"; ValueType: string; ValueData: """{app}\RViewer.exe"" --explorer ""%1"""'
        $base + '.' + $ext + '\OpenWithProgids"; ValueType: string; ValueData: ""; ValueName: "' + $id + '"; Flags: uninsdeletevalue'
        $base + 'Applications\RViewer.exe\SupportedTypes"; ValueType: string; ValueName: ".' + $ext + '"; ValueData: ""'
        'Root: HKA; Subkey: "Software\RViewer\Capabilities\FileAssociations"; ValueType: string; ValueName: ".' + $ext + '"; ValueData: "' + $id + '"'
    }
}
$entries | Set-Content -Encoding UTF8 $Destination
