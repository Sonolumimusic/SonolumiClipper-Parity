[Setup]
AppId={{8F3D9E2A-4C71-4B65-A2E8-9D1C5B7A3F04}
AppName=Sonolumi Clipper
AppVersion=1.0.0
AppPublisher=Sonolumi Audio
AppPublisherURL=http://www.sonolumi.com
AppSupportURL=http://www.sonolumi.com
DefaultDirName={commonpf64}\Sonolumi Audio\Sonolumi Clipper
DisableDirPage=yes
DefaultGroupName=Sonolumi Audio\Sonolumi Clipper
LicenseFile=..\docs\EULA.txt
OutputDir=..\..\dist
OutputBaseFilename=Sonolumi-Clipper-1.0.0-Windows-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesInstallIn64BitMode=x64compatible
ArchitecturesAllowed=x64compatible

[Components]
Name: "vst3"; Description: "VST3 Plugin (64-bit)"; Types: full compact custom
Name: "standalone"; Description: "Standalone App & Manual"; Types: full compact custom

[Files]
Source: "..\..\build-rel\SonolumiClipper_artefacts\Release\VST3\Sonolumi Clipper.vst3\*"; DestDir: "{commoncf64}\VST3\Sonolumi Clipper.vst3"; Excludes: "*.ilk"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: vst3
Source: "..\..\build-rel\SonolumiClipper_artefacts\Release\Standalone\Sonolumi Clipper.exe"; DestDir: "{commonpf64}\Sonolumi Audio\Sonolumi Clipper"; Flags: ignoreversion; Components: standalone
Source: "..\..\docs\Sonolumi-Clipper-Manual.pdf"; DestDir: "{commonpf64}\Sonolumi Audio\Sonolumi Clipper\Docs"; Flags: ignoreversion; Components: standalone
Source: "..\docs\*.txt"; DestDir: "{commonpf64}\Sonolumi Audio\Sonolumi Clipper\Docs"; Flags: ignoreversion; Components: standalone

[Icons]
Name: "{group}\Sonolumi Clipper"; Filename: "{commonpf64}\Sonolumi Audio\Sonolumi Clipper\Sonolumi Clipper.exe"; Components: standalone
Name: "{group}\Sonolumi Clipper Manual"; Filename: "{commonpf64}\Sonolumi Audio\Sonolumi Clipper\Docs\Sonolumi-Clipper-Manual.pdf"; Components: standalone
Name: "{group}\Uninstall Sonolumi Clipper"; Filename: "{uninstallexe}"