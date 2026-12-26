; Single-file, installation-free monolithic launcher wrapper built with Inno Setup 6.
; Extracts the self-contained Qt/OpenSSL/VC143 bundle to a per-version local cache dir
; without writing registry entries, Start Menu shortcuts, or requiring admin privileges,
; then launches the application immediately.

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
#ifndef AppCacheFolder
  #define AppCacheFolder "VibeAccess-Portable"
#endif
#ifndef AppId
  #define AppId "{{A91F4C22-8E3B-4D7A-9F05-3C6E1D8B2A14}"
#endif
#ifndef DistDir
  #define DistDir "..\..\dist-windows"
#endif
#ifndef OutputDir
  #define OutputDir "..\..\dist-installer"
#endif
#ifndef OutputBaseFilename
  #define OutputBaseFilename "VibeAccess-" + AppVersion + "-Windows-x64-Portable"
#endif

[Setup]
AppId={#AppId}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#AppPublisher}
AppPublisherURL={#AppURL}
DefaultDirName={localappdata}\{#AppCacheFolder}\{#AppVersion}
UsePreviousAppDir=no
PrivilegesRequired=lowest
CreateUninstallRegKey=no
Uninstallable=no
DisableWelcomePage=yes
DisableDirPage=yes
DisableReadyPage=yes
DisableProgramGroupPage=yes
DisableFinishedPage=yes
ShowLanguageDialog=no
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir={#OutputDir}
OutputBaseFilename={#OutputBaseFilename}
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
SetupIconFile=..\..\resources\app.ico
CloseApplications=no

[Files]
Source: "{#DistDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Run]
Filename: "{app}\{#AppExeName}"; WorkingDir: "{app}"; Flags: nowait runasoriginaluser skipifsilent; Check: ShouldAutoRun

[Code]
function ShouldAutoRun(): Boolean;
begin
  Result := True;
end;

function InitializeSetup(): Boolean;
var
  ExePath: String;
  ResultCode: Integer;
begin
  ExePath := ExpandConstant('{localappdata}\{#AppCacheFolder}\{#AppVersion}\{#AppExeName}');
  // Fast path: reuse already-extracted bundle for this version when not explicitly overwritten.
  if FileExists(ExePath) and not WizardSilent then
  begin
    Exec(ExePath, '', ExtractFileDir(ExePath), SW_SHOWNORMAL, ewNoWait, ResultCode);
    Result := False;
    exit;
  end;
  Result := True;
end;
