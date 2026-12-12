; Instalator Mateo Bus Compressor (Inno Setup 6)
; Instaluje wtyczkę VST3 do C:\Program Files\Common Files\VST3

#define AppName "Mateo Bus Compressor"
#define AppVersion "1.0.0"

[Setup]
AppId={{35418996-41C9-4D79-A391-473A42706673}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher=Mateo
DefaultDirName={commoncf64}\VST3
DisableDirPage=yes
DisableProgramGroupPage=yes
DisableReadyPage=no
OutputDir=..\dist
OutputBaseFilename=Mateo-Bus-Compressor-Setup
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin
Compression=lzma2
SolidCompression=yes
UninstallDisplayName={#AppName}
WizardStyle=modern

[Languages]
Name: "polish"; MessagesFile: "compiler:Languages\Polish.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "..\build\MateoBusCompressor_artefacts\Release\VST3\Mateo Bus Compressor.vst3\*"; \
    DestDir: "{commoncf64}\VST3\Mateo Bus Compressor.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf64}\VST3\Mateo Bus Compressor.vst3"
