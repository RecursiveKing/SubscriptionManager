[Setup]
AppId={{A3F9B2C1-4D8E-4A1B-9C2E-7F6D5E4C3B2A}}
AppName=Менеджер подписок
AppVersion=1.0.0
AppPublisher=SubscriptionManager
DefaultDirName={autopf}\SubscriptionManager
DefaultGroupName=Менеджер подписок
PrivilegesRequired=lowest
SetupIconFile=resources\app.ico
OutputDir=release_packages
OutputBaseFilename=SubscriptionManager-v1.0.0-Setup-win64
Compression=lzma
SolidCompression=yes
WizardStyle=modern

[Languages]
Name: "russian"; MessagesFile: "compiler:Languages\Russian.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "dist\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\Менеджер подписок"; Filename: "{app}\SubscriptionManager.exe"
Name: "{autodesktop}\Менеджер подписок"; Filename: "{app}\SubscriptionManager.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\SubscriptionManager.exe"; Description: "{cm:LaunchProgram,Менеджер подписок}"; Flags: nowait postinstall skipifsilent