#define AppName "PowerFile"
#define AppVersion "0.5.0"
#define AppPublisher "PowerFile Project"
#define GuiExeName "PowerFile.exe"
#define CliExeName "powerfile.exe"

[Setup]
AppId={{7E2D6C8B-9A6C-4C90-A85A-040000000001}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#AppPublisher}
DefaultDirName={autopf}\PowerFile
DefaultGroupName=PowerFile
OutputDir=..\dist
OutputBaseFilename=PowerFile_Setup_{#AppVersion}_x64
ArchitecturesInstallIn64BitMode=x64
PrivilegesRequired=admin
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayIcon={app}\{#GuiExeName}

[Files]
Source: "..\dist\PowerFile\PowerFile.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\dist\PowerFile\powerfile.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\dist\PowerFile\README_USER.md"; DestDir: "{app}\docs"; Flags: ignoreversion
Source: "..\dist\PowerFile\SPEC.md"; DestDir: "{app}\docs"; Flags: ignoreversion

[Icons]
Name: "{group}\PowerFile"; Filename: "{app}\{#GuiExeName}"
Name: "{group}\PowerFile CLI"; Filename: "{app}\{#CliExeName}"
Name: "{group}\Uninstall PowerFile"; Filename: "{uninstallexe}"
