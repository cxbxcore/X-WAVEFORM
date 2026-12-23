; X WAVEFORM Installer

#define MyAppName "X WAVEFORM"
#define MyAppVersion "1.2.0"
#define MyAppPublisher "CXB & Dark Lord Releases"
#define MyAppURL "https://github.com/cxbxcore/X-WAVEFORM"
#define MyAppExeName "X WAVEFORM.exe"

[Setup]
AppId={{CXB-DARKLORD-XWAVEFORM}}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}
AppUpdatesURL={#MyAppURL}
DefaultDirName={commonpf}\{#MyAppPublisher}\{#MyAppName}
DefaultGroupName={#MyAppName}
AllowNoIcons=yes
OutputDir=.\output
OutputBaseFilename=X_WAVEFORM_Setup
Compression=lzma
SolidCompression=yes
ArchitecturesInstallIn64BitMode=x64os
PrivilegesRequired=admin
SetupIconFile=..\assets\icon.ico

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked
Name: "vst3"; Description: "Install VST3 (64-bit)"; GroupDescription: "Plugin Formats:"; Flags: checkedonce
Name: "vst2"; Description: "Install VST2 (64-bit)"; GroupDescription: "Plugin Formats:"; Flags: checkedonce
Name: "vst3_32"; Description: "Install VST3 (32-bit)"; GroupDescription: "Plugin Formats:"; Flags: unchecked
Name: "vst2_32"; Description: "Install VST2 (32-bit)"; GroupDescription: "Plugin Formats:"; Flags: unchecked

[Files]
; Standalone
Source: "..\build-rel\OszillosMegaScope_artefacts\Release\Standalone\X WAVEFORM.exe"; DestDir: "{app}"; Flags: ignoreversion
; VST3 64-bit
Source: "..\build-rel\OszillosMegaScope_artefacts\Release\VST3\X WAVEFORM.vst3"; DestDir: "{commoncf}\VST3"; Flags: ignoreversion recursesubdirs; Tasks: vst3
; VST2 64-bit
Source: "..\build-rel\OszillosMegaScope_artefacts\Release\VST\X WAVEFORM.dll"; DestDir: "{commonpf}\Steinberg\VstPlugins"; Flags: ignoreversion; Tasks: vst2
; VST3 32-bit
Source: "..\build-rel32\OszillosMegaScope_artefacts\Release\VST3\X WAVEFORM.vst3"; DestDir: "{commoncf32}\VST3"; Flags: ignoreversion recursesubdirs; Tasks: vst3_32
; VST2 32-bit
Source: "..\build-rel32\OszillosMegaScope_artefacts\Release\VST\X WAVEFORM.dll"; DestDir: "{commonpf32}\Steinberg\VstPlugins"; Flags: ignoreversion; Tasks: vst2_32

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"
Name: "{commondesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#StringChange(MyAppName, '&', '&&')}}"; Flags: nowait postinstall skipifsilent
