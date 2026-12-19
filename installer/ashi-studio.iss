; ASHI Studio - Inno Setup installer script.
;
; Build with ISCC.exe, passing the version and staging folder:
;   ISCC.exe /DAppVersion=0.1.0 /DStageDir=..\stage /DOutDir=..\dist ashi-studio.iss
;
; StageDir must contain ashi-studio.exe, the windeployqt output (Qt DLLs and
; plugins) and tools\ffmpeg\bin\ffmpeg.exe + ffprobe.exe.

#ifndef AppVersion
  #define AppVersion "0.1.0"
#endif
#ifndef StageDir
  #define StageDir "..\stage"
#endif
#ifndef OutDir
  #define OutDir "..\dist"
#endif

#define AppName "ASHI Studio"
#define AppExe "ashi-studio.exe"

[Setup]
; Constant GUID: keeps upgrades and uninstalls pointing at the same product.
AppId={{6F1B2C7E-4A9D-4B8E-9C3F-A5B1D0E0C0DE}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher=ASHI
DefaultDirName={autopf}\ASHI Studio
DefaultGroupName=ASHI Studio
DisableProgramGroupPage=yes
LicenseFile=..\LICENSE.txt
OutputDir={#OutDir}
OutputBaseFilename=ASHI-Studio-Setup
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
PrivilegesRequiredOverridesAllowed=dialog
UninstallDisplayIcon={app}\{#AppExe}
UninstallDisplayName={#AppName}
VersionInfoVersion={#AppVersion}
; Refuse to install when the disk is too small for the bundled runtime.
ExtraDiskSpaceRequired=900000000
MinVersion=10.0.17763

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "Create a &desktop shortcut"; GroupDescription: "Shortcuts:"
Name: "startmenuicon"; Description: "Create a &Start menu shortcut"; GroupDescription: "Shortcuts:"; Flags: checkedonce

[Components]
Name: "app"; Description: "ASHI Studio application (required)"; Types: full compact custom; Flags: fixed
Name: "ffmpeg"; Description: "FFmpeg media tools (required for import and export)"; Types: full compact custom; Flags: fixed

[Files]
Source: "{#StageDir}\{#AppExe}"; DestDir: "{app}"; Components: app; Flags: ignoreversion
Source: "{#StageDir}\*"; Excludes: "{#AppExe},tools\*"; DestDir: "{app}"; Components: app; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#StageDir}\tools\ffmpeg\bin\*"; DestDir: "{app}\tools\ffmpeg\bin"; Components: ffmpeg; Flags: ignoreversion
Source: "..\LICENSE.txt"; DestDir: "{app}"; Components: app; Flags: ignoreversion

[Icons]
Name: "{group}\{#AppName}"; Filename: "{app}\{#AppExe}"; Tasks: startmenuicon
Name: "{group}\Uninstall {#AppName}"; Filename: "{uninstallexe}"; Tasks: startmenuicon
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppExe}"; Tasks: desktopicon

[Registry]
; Associate .ashi project files with ASHI Studio.
Root: HKA; Subkey: "Software\Classes\.ashi"; ValueType: string; ValueName: ""; ValueData: "ASHI.Project"; Flags: uninsdeletevalue
Root: HKA; Subkey: "Software\Classes\ASHI.Project"; ValueType: string; ValueName: ""; ValueData: "ASHI Studio Project"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\ASHI.Project\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\{#AppExe},0"
Root: HKA; Subkey: "Software\Classes\ASHI.Project\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#AppExe}"" ""%1"""

[Run]
Filename: "{app}\{#AppExe}"; Description: "Launch {#AppName}"; Flags: nowait postinstall skipifsilent
