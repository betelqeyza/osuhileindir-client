; Inno Setup Script for osuhileindir.xyz
; Installs per-user into %APPDATA%\osuhileindir.xyz and registers URL protocol

#define AppName "osuhileindir"
#define AppPublisher "osuhileindir.xyz"
#define AppVersion "1.0.0"
#define AppExeName "osuhileindir.exe"
#define UpdaterExeName "osuhileindir-updater.exe"

[Setup]
AppId={{F2D9F6A7-0C21-4B08-9F4F-9E3A5E4A1B71}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#AppPublisher}
DefaultDirName={userappdata}\osuhileindir.xyz
DefaultGroupName={#AppName}
OutputBaseFilename=osuhileindir-setup-{#AppVersion}
OutputDir=..
Compression=lzma
SolidCompression=yes
ArchitecturesInstallIn64BitMode=x64
DisableDirPage=yes
DisableProgramGroupPage=yes
PrivilegesRequired=none
UsePreviousPrivileges=yes
ChangesAssociations=yes
UninstallDisplayIcon={app}\{#AppExeName}
LicenseFile=..\LICENSE

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: desktopicon; Description: "Create a &desktop icon"; Flags: unchecked

[Files]
; Copy everything from build\Release into {app}
; If this .iss lives in installer/, Release is at ..\build\Release
Source: "..\\build\\Release\\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs; Excludes: "*.pdb;*.ilk;*.exp;*.lib;.vs\*"

[Icons]
Name: "{group}\{#AppName}"; Filename: "{app}\\{#AppExeName}"; WorkingDir: "{app}"
Name: "{userdesktop}\{#AppName}"; Filename: "{app}\\{#AppExeName}"; Tasks: desktopicon; WorkingDir: "{app}"

[Registry]
; Register osuhileindir:// protocol for current user
Root: HKCU; Subkey: "Software\Classes\osuhileindir"; ValueType: string; ValueName: ""; ValueData: "URL:osuhileindir Protocol"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\osuhileindir"; ValueType: string; ValueName: "URL Protocol"; ValueData: ""
Root: HKCU; Subkey: "Software\Classes\osuhileindir\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\\{#AppExeName},1"
; Use doubled quotes inside string per Inno quoting rules
Root: HKCU; Subkey: "Software\Classes\osuhileindir\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\\{#AppExeName}"" ""%1"""

[Run]
; Optionally run the app after install
Filename: "{app}\\{#AppExeName}"; Description: "Launch {#AppName}"; Flags: nowait postinstall skipifsilent
