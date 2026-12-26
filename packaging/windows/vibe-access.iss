; Inno Setup script for Vibe Access / branded Qt clients (e.g. Qing Access).
; Supports both standard (system or per-user) and portable (custom folder, no registry/shortcuts) modes.
; Override defaults via ISCC /D<Name>=<Value>, or use build-installer.ps1.

#ifndef AppName
  #define AppName "Vibe Access"
#endif
#ifndef AppVersion
  #define AppVersion "0.1.0"
#endif
#ifndef AppPublisher
  #define AppPublisher "Vibe Access"
#endif
#ifndef AppURL
  #define AppURL "https://github.com/brucekomike/vibe-access-client-qt"
#endif
#ifndef AppExeName
  #define AppExeName "vibe-access.exe"
#endif
#ifndef AppId
  #define AppId "{{7E5D3A9B-4F12-4A8E-9C3D-2B6F8A1E5D40}"
#endif
#ifndef DistDir
  #define DistDir "..\..\dist-windows"
#endif
#ifndef OutputDir
  #define OutputDir "..\..\dist-installer"
#endif
#ifndef OutputBaseFilename
  #define OutputBaseFilename "VibeAccess-" + AppVersion + "-Windows-x64-Setup"
#endif
#ifndef InstallMode
  #define InstallMode "standard"
#endif

[Setup]
AppId={#AppId}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher={#AppPublisher}
AppPublisherURL={#AppURL}
AppSupportURL={#AppURL}
AppUpdatesURL={#AppURL}
#if InstallMode == "portable"
DefaultDirName={userdocs}\{#AppName}
PrivilegesRequired=lowest
CreateUninstallRegKey=no
Uninstallable=no
DisableProgramGroupPage=yes
#else
DefaultDirName={autopf}\{#AppName}
DefaultGroupName={#AppName}
AllowNoIcons=yes
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
DisableProgramGroupPage=auto
UninstallDisplayIcon={app}\{#AppExeName}
UninstallDisplayName={#AppName}
#endif
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir={#OutputDir}
OutputBaseFilename={#OutputBaseFilename}
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
SetupIconFile=..\..\resources\app.ico

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

#if InstallMode != "portable"
[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked
#endif

[Files]
Source: "{#DistDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

#if InstallMode != "portable"
[Icons]
Name: "{group}\{#AppName}"; Filename: "{app}\{#AppExeName}"
Name: "{group}\{cm:UninstallProgram,{#AppName}}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppExeName}"; Tasks: desktopicon
#endif

[Run]
Filename: "{app}\{#AppExeName}"; Description: "{cm:LaunchProgram,{#StringChange(AppName, '&', '&&')}}"; Flags: nowait postinstall skipifsilent
