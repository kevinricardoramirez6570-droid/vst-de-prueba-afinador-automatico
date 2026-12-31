; Instalador Windows 64-bit VST3 para CafeTune
; Requiere Inno Setup 6 (instalado automaticamente en GitHub Actions)

#define MyAppName      "CafeTune"
#define MyAppVersion   "1.0.0"
#define MyAppPublisher "CafeAudio"

[Setup]
AppId={{9B7E4E1F-6B2C-4E19-A4C8-8F34C2A6E101}
AppName={#MyAppName} VST3
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={commoncf64}\VST3\CafeTune.vst3
DisableDirPage=yes
DefaultGroupName={#MyAppName}
OutputDir=..\dist
OutputBaseFilename=CafeTune-Windows-VST3-Setup
Compression=lzma2/max
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
WizardStyle=modern
PrivilegesRequired=admin
Uninstallable=yes

[Languages]
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "..\build\CafeTune_artefacts\Release\VST3\CafeTune.vst3\*"; DestDir: "{commoncf64}\VST3\CafeTune.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[Messages]
spanish.WelcomeLabel2=Este asistente instalara el plugin VST3 {#MyAppName} v{#MyAppVersion} (de bajos recursos) en:%n%nC:\Program Files\Common Files\VST3\CafeTune.vst3
