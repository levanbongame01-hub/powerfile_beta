#define AppName "PowerFile"
#define AppVersion "0.4.0"
#define AppPublisher "PowerFile Project"
#define AppExeName "powerfile.exe"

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
UninstallDisplayIcon={app}\{#AppExeName}

[Files]
Source: "..\dist\PowerFile\powerfile.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\dist\PowerFile\README_USER.md"; DestDir: "{app}\docs"; Flags: ignoreversion
Source: "..\dist\PowerFile\SPEC.md"; DestDir: "{app}\docs"; Flags: ignoreversion

[Icons]
Name: "{group}\PowerFile Command Prompt"; Filename: "{cmd}"; Parameters: "/K cd /d ""{app}"""
Name: "{group}\Uninstall PowerFile"; Filename: "{uninstallexe}"

[UninstallDelete]
Type: filesandordirs; Name: "{app}\logs"
