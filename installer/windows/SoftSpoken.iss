; Inno Setup script for SoftSpoken (Windows, 64-bit VST3 + standalone app).
; Build first:  cmake -B build  &&  cmake --build build --config Release
; Then:         iscc installer\windows\SoftSpoken.iss
; Output:       dist\SoftSpoken-1.0.0-Windows-Setup.exe

#define AppVersion "1.0.0"
#define Art "..\..\build\SoftSpoken_artefacts\Release"

[Setup]
AppId={{B52E16CC-FA56-4689-BBD4-B4DC8F1058A5}
AppName=SoftSpoken
AppVersion={#AppVersion}
AppVerName=SoftSpoken {#AppVersion}
AppPublisher=Humble Bexar Audio
DefaultDirName={commonpf64}\Humble Bexar Audio\SoftSpoken
DefaultGroupName=Humble Bexar Audio\SoftSpoken
DisableProgramGroupPage=yes
DisableDirPage=yes
OutputDir=..\..\dist
OutputBaseFilename=SoftSpoken-{#AppVersion}-Windows-Setup
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
WizardStyle=modern
Compression=lzma2
SolidCompression=yes
InfoBeforeFile=BeforeInstall.txt
InfoAfterFile=QuickStart.txt
UninstallDisplayName=SoftSpoken (Humble Bexar Audio)
VersionInfoCompany=Humble Bexar Audio
VersionInfoDescription=SoftSpoken vocal de-esser and de-plosive installer

[Types]
Name: "full";   Description: "Full installation"
Name: "custom"; Description: "Custom installation"; Flags: iscustom

[Components]
Name: "vst3";       Description: "VST3 plug-in (Ableton Live, Cubase, FL Studio, Reaper, Studio One, Bitwig)"; Types: full custom
Name: "standalone"; Description: "Standalone app (process a microphone live)"; Types: full
Name: "docs";       Description: "User guide (PDF)"; Types: full custom

[Files]
Source: "{#Art}\VST3\SoftSpoken.vst3\*"; DestDir: "{commoncf64}\VST3\SoftSpoken.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: vst3
Source: "{#Art}\Standalone\SoftSpoken.exe"; DestDir: "{app}"; Flags: ignoreversion; Components: standalone
Source: "..\..\docs\SoftSpoken User Guide.pdf"; DestDir: "{app}"; Flags: ignoreversion; Components: docs
Source: "QuickStart.txt"; DestDir: "{app}"; DestName: "Quick Start.txt"; Flags: ignoreversion

[Icons]
Name: "{group}\SoftSpoken"; Filename: "{app}\SoftSpoken.exe"; Components: standalone
Name: "{group}\SoftSpoken User Guide"; Filename: "{app}\SoftSpoken User Guide.pdf"; Components: docs
Name: "{group}\Quick Start"; Filename: "{app}\Quick Start.txt"
Name: "{group}\Uninstall SoftSpoken"; Filename: "{uninstallexe}"

[Run]
Filename: "{app}\SoftSpoken User Guide.pdf"; Description: "Open the user guide"; Flags: postinstall shellexec skipifsilent unchecked; Components: docs

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\SoftSpoken.vst3"
