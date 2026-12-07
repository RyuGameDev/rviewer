#define AppName "RViewer"
#define AppVersion "1.3.0"
#define Publisher "RViewer Project"
#define OpenVerbId "{{0977E7F1-0552-4F0A-A239-02C9B6FC5032}"
[Setup]
#if Ver >= EncodeVer(7, 0, 0)
SetupArchitecture=x64
#endif
AppId={{45797567-817E-48EE-8DE4-1DDBDCC4ECB1}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#Publisher}
DefaultDirName={autopf}\RViewer
DefaultGroupName=RViewer
DisableProgramGroupPage=yes
DisableDirPage=no
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog commandline
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.17763
ChangesAssociations=yes
SetupIconFile=..\assets\RViewer.ico
UninstallDisplayIcon={app}\RViewer.exe
OutputDir=..\out
OutputBaseFilename=RViewer-Setup-x64
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
CloseApplications=yes
VersionInfoVersion=1.3.0.0
VersionInfoCompany={#Publisher}
VersionInfoDescription=RViewer Setup

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Shortcuts:"; Flags: unchecked

[Files]
Source: "..\out\stage\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\RViewer"; Filename: "{app}\RViewer.exe"; AppUserModelID: "RViewer.Viewer"
Name: "{autodesktop}\RViewer"; Filename: "{app}\RViewer.exe"; AppUserModelID: "RViewer.Viewer"; Tasks: desktopicon

[Registry]
Root: HKA; Subkey: "Software\Classes\CLSID\{#OpenVerbId}"; ValueType: string; ValueData: "RViewer Open"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\CLSID\{#OpenVerbId}\LocalServer32"; ValueType: string; ValueData: """{app}\RViewer.exe"" --explorer-server"
Root: HKA; Subkey: "Software\Classes\Applications\RViewer.exe\shell\open\DropTarget"; ValueType: string; ValueName: "Clsid"; ValueData: "{#OpenVerbId}"
Root: HKA; Subkey: "Software\Classes\Applications\RViewer.exe"; ValueType: string; ValueName: "FriendlyAppName"; ValueData: "RViewer"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\Applications\RViewer.exe\DefaultIcon"; ValueType: string; ValueData: """{app}\RViewer.exe"",0"
Root: HKA; Subkey: "Software\Classes\Applications\RViewer.exe\shell\open"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\Applications\RViewer.exe\shell\open\command"; ValueType: string; ValueData: """{app}\RViewer.exe"" --explorer ""%1"""
Root: HKA; Subkey: "Software\RViewer\Capabilities"; ValueType: string; ValueName: "ApplicationName"; ValueData: "RViewer"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\RViewer\Capabilities"; ValueType: string; ValueName: "ApplicationDescription"; ValueData: "Borderless image and video viewer"
Root: HKA; Subkey: "Software\RViewer\Capabilities"; ValueType: string; ValueName: "ApplicationIcon"; ValueData: """{app}\RViewer.exe"",0"
Root: HKA; Subkey: "Software\RegisteredApplications"; ValueType: string; ValueName: "RViewer"; ValueData: "Software\RViewer\Capabilities"; Flags: uninsdeletevalue
#include "..\out\associations.iss"

[Run]
Filename: "{app}\RViewer.exe"; Description: "Launch RViewer"; Flags: nowait postinstall skipifsilent
