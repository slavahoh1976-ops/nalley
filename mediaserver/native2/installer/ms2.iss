; Установщик «Медиасервера 2» (Inno Setup 6). Ставится для текущего пользователя, без прав администратора —
; в %LOCALAPPDATA%\Programs\Mediaserver2: встроенное обновление программы может само заменять файлы.
; Сборка: ISCC /DAPPVER=2.0.37 /DSRC=..\out installer\ms2.iss  (из папки mediaserver/native2)
#ifndef APPVER
  #define APPVER "0.0.0"
#endif
#ifndef SRC
  #define SRC "..\out"
#endif

[Setup]
AppId={{B7E6A4B1-6C1E-4C55-9E8D-6D2E0F3A2B71}
AppName=Медиасервер 2
AppVersion={#APPVER}
AppVerName=Медиасервер 2 {#APPVER}
AppPublisher=VIDEO LAND
DefaultDirName={localappdata}\Programs\Mediaserver2
DefaultGroupName=Медиасервер 2
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\dist
OutputBaseFilename=Mediaserver2-Setup-{#APPVER}
SetupIconFile=..\src\ms2.ico
UninstallDisplayIcon={app}\Mediaserver2.exe
UninstallDisplayName=Медиасервер 2
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
CloseApplications=yes
RestartApplications=no

[Languages]
Name: "ru"; MessagesFile: "compiler:Languages\Russian.isl"

[Tasks]
Name: "desktopicon"; Description: "Ярлык на рабочем столе"; GroupDescription: "Ярлыки:"

[Files]
Source: "{#SRC}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\Медиасервер 2"; Filename: "{app}\Mediaserver2.exe"
Name: "{group}\Удалить Медиасервер 2"; Filename: "{uninstallexe}"
Name: "{userdesktop}\Медиасервер 2"; Filename: "{app}\Mediaserver2.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\Mediaserver2.exe"; Description: "Запустить Медиасервер 2"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
Type: filesandordirs; Name: "{app}\ffmpeg"
Type: filesandordirs; Name: "{app}\demo"
