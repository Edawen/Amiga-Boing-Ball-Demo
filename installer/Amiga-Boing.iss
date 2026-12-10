; SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
; Required Notice: Copyright © 2026 Edward Teach Computing. All rights reserved.
; Reusable Inno Setup definition. Build-Installer.ps1 supplies release inputs.
#define ProductName "Amiga Boing"
#define ProductGuid "5D029211-E14E-4FBE-BC74-77F0D06A798D"

[Setup]
AppId={{{#ProductGuid}}
AppName={#ProductName}
AppVersion={#AppSemVer}
AppPublisher={#Publisher}
AppCopyright={#CopyrightNotice}
DefaultDirName={autopf}\{#Publisher}\{#ProductName}
DisableDirPage=auto
DisableProgramGroupPage=yes
UninstallDisplayIcon={app}\Demo_Amiga_Boing.exe
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=commandline
CloseApplications=yes
RestartApplications=no
SetupMutex=AmigaBoingSetup{#ProductGuid},Global\AmigaBoingSetup{#ProductGuid}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
OutputDir={#OutputDirectory}
OutputBaseFilename={#InstallerBaseName}
VersionInfoVersion={#WindowsVersion}
VersionInfoTextVersion={#AppSemVer}
VersionInfoProductTextVersion={#AppSemVer}
VersionInfoDescription={#ProductName} Windows Setup
VersionInfoCompany={#Publisher}
VersionInfoCopyright={#CopyrightNotice}
#ifdef LicenseSource
LicenseFile={#LicenseSource}
#endif
#ifdef UseSigning
SignTool=BoingAuthenticode
SignedUninstaller=yes
SignedUninstallerDir={#OutputDirectory}
#endif

[Tasks]
Name: desktopicon; Description: "Create a desktop shortcut"; Flags: unchecked

[Files]
; The inventory is installed and tracked by Inno and can also be read at preflight.
Source: "{#InventorySource}"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#InventorySource}"; Flags: dontcopy
#include FileEntries

[Icons]
Name: "{autoprograms}\{#ProductName}"; Filename: "{app}\Demo_Amiga_Boing.exe"; WorkingDir: "{app}"
Name: "{autodesktop}\{#ProductName}"; Filename: "{app}\Demo_Amiga_Boing.exe"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\Demo_Amiga_Boing.exe"; WorkingDir: "{app}"; Description: "Launch {#ProductName}"; Flags: nowait postinstall skipifsilent unchecked runasoriginaluser; Check: PayloadReady

[Code]
const
  UninstallKey = 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{{#ProductGuid}}_is1';
  RuntimeKey = 'Software\Microsoft\VisualStudio\14.0\VC\Runtimes\x64';
  RuntimeURL = 'https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist/';
  InventoryName = 'boing-installer-files.txt';
  InvalidAttributes = $FFFFFFFF;
  ReparsePoint = $400;

var
  PreviousDir: String;
  PreviousFiles, CandidateFiles: TStringList;
  CleanPayload: Boolean;

function GetFileAttributes(Path: String): LongWord;
  external 'GetFileAttributesW@kernel32.dll stdcall';

{ Split version identifiers and relative paths while consuming the original string. }
function TakePart(var Value: String; Delimiter: Char): String;
var
  Index: Integer;
begin
  Index := Pos(Delimiter, Value);
  if Index = 0 then begin
    Result := Value;
    Value := '';
  end else begin
    Result := Copy(Value, 1, Index - 1);
    Delete(Value, 1, Index);
  end;
end;

function IsNumeric(Value: String): Boolean;
var
  Index: Integer;
begin
  Result := False;
  if Value = '' then
    Exit;
  for Index := 1 to Length(Value) do
    if (Value[Index] < '0') or (Value[Index] > '9') then
      Exit;
  Result := True;
end;

function CompareNumber(Left, Right: String): Integer;
begin
  { Valid decimal identifiers have no leading zeros. Compare by length first. }
  Result := Length(Left) - Length(Right);
  if Result = 0 then
    Result := CompareStr(Left, Right);
end;

{ SemVer compares prereleases identifier by identifier and ignores build metadata. }
function CompareSemVer(Left, Right: String): Integer;
var
  CoreLeft, CoreRight, PartLeft, PartRight: String;
  Index: Integer;
begin
  Left := Copy(Left, 1, Pos('+', Left + '+') - 1);
  Right := Copy(Right, 1, Pos('+', Right + '+') - 1);
  CoreLeft := TakePart(Left, '-');
  CoreRight := TakePart(Right, '-');
  for Index := 1 to 3 do begin
    PartLeft := TakePart(CoreLeft, '.');
    PartRight := TakePart(CoreRight, '.');
    Result := CompareNumber(PartLeft, PartRight);
    if Result <> 0 then
      Exit;
  end;

  if (Left = '') or (Right = '') then begin
    Result := Ord(Left = '') - Ord(Right = '');
    Exit;
  end;
  while (Left <> '') and (Right <> '') do begin
    PartLeft := TakePart(Left, '.');
    PartRight := TakePart(Right, '.');
    if IsNumeric(PartLeft) and IsNumeric(PartRight) then
      Result := CompareNumber(PartLeft, PartRight)
    else if IsNumeric(PartLeft) <> IsNumeric(PartRight) then
      Result := Ord(IsNumeric(PartRight)) - Ord(IsNumeric(PartLeft))
    else
      Result := CompareStr(PartLeft, PartRight);
    if Result <> 0 then
      Exit;
  end;
  Result := Ord(Left <> '') - Ord(Right <> '');
end;

function SetupError(Message: String): Boolean;
begin
  Log(Message);
  SuppressibleMsgBox(Message, mbError, MB_OK, IDOK);
  Result := False;
end;

{ Keep one registration visible to the current Windows account and block older setup. }
function InitializeSetup(): Boolean;
var
  Scope, OtherScope: Integer;
  InstalledVersion: String;
begin
  if IsAdminInstallMode then begin
    Scope := HKLM64;
    OtherScope := HKCU64;
  end else begin
    Scope := HKCU64;
    OtherScope := HKLM64;
  end;
  if RegKeyExists(OtherScope, UninstallKey) then begin
    Result := SetupError('Amiga Boing is already installed for a different installation scope. ' +
      'Run Setup with the existing scope or uninstall that copy before switching.');
    Exit;
  end;
  if RegKeyExists(Scope, UninstallKey) then begin
    if not RegQueryStringValue(Scope, UninstallKey, 'DisplayVersion', InstalledVersion) or
       not RegQueryStringValue(Scope, UninstallKey, 'Inno Setup: App Path', PreviousDir) or
       (InstalledVersion = '') or (PreviousDir = '') then begin
      Result := SetupError('The existing Amiga Boing registration is incomplete. Uninstall it before continuing.');
      Exit;
    end;
    if CompareSemVer(InstalledVersion, '{#AppSemVer}') > 0 then begin
      Result := SetupError('Amiga Boing ' + InstalledVersion + ' is already installed. ' +
        'Uninstall it before installing {#AppSemVer}.');
      Exit;
    end;
  end;
  Result := True;
end;

{ Microsoft records the installed x64 v14 redistributable under VC\Runtimes\x64. }
function HasRequiredRuntime(): Boolean;
var
  Minimum, Actual: Int64;
  Installed: Cardinal;
  Runtime: String;
begin
  Result := False;
  if not RegQueryDWordValue(HKLM64, RuntimeKey, 'Installed', Installed) or (Installed <> 1) then
    Exit;
  if not RegQueryStringValue(HKLM64, RuntimeKey, 'Version', Runtime) then
    Exit;
  if CompareText(Copy(Runtime, 1, 1), 'v') = 0 then
    Delete(Runtime, 1, 1);
  if StrToVersion(Runtime, Actual) and StrToVersion('{#RuntimeVersion}', Minimum) then
    Result := ComparePackedVersion(Actual, Minimum) >= 0;
end;

{ Walk every parent so cleanup cannot cross a junction or symbolic link. }
function IsOrdinaryPath(Path: String): Boolean;
var
  Parent: String;
  Attributes: LongWord;
begin
  Result := False;
  repeat
    Attributes := GetFileAttributes(Path);
    if (Attributes <> InvalidAttributes) and ((Attributes and ReparsePoint) <> 0) then
      Exit;
    Parent := RemoveBackslashUnlessRoot(ExtractFileDir(Path));
    if CompareText(Parent, Path) = 0 then
      Break;
    Path := Parent;
  until Path = '';
  Result := True;
end;

{ Validate each stored entry before it can participate in a filesystem operation. }
function IsPayloadPath(RelativeName: String): Boolean;
var
  Part, Remaining: String;
begin
  Result := False;
  if (RelativeName = '') or (Pos('\\', RelativeName) > 0) or
     (RelativeName[1] = '\') or (RelativeName[Length(RelativeName)] = '\') or
     (Pos(':', RelativeName) > 0) or (Pos('/', RelativeName) > 0) or
     (Pos('*', RelativeName) > 0) or (Pos('?', RelativeName) > 0) then
    Exit;
  if Pos('\', RelativeName) = 0 then begin
    Part := Lowercase(ExtractFileExt(RelativeName));
    if (CompareText(RelativeName, 'Demo_Amiga_Boing.exe') <> 0) and
       (Part <> '.md') and (Part <> '.txt') and (Part <> '.rtf') and (Part <> '.json') then
      Exit;
  end else begin
    Remaining := RelativeName;
    Part := Lowercase(TakePart(Remaining, '\'));
    if (Part <> 'demo_amiga_boing') and (Part <> 'engine') and (Part <> 'docs') and
       (Part <> 'thirdpartylicenses') then
      Exit;
  end;

  Remaining := RelativeName;
  repeat
    Part := Lowercase(TakePart(Remaining, '\'));
    if (Part = '') or (Part[Length(Part)] = '.') or (Part[Length(Part)] = ' ') or
       (Part = 'saved') or (Part = '.git') or (Part = 'boing-installer-files.txt') then
      Exit;
  until Remaining = '';
  Result := True;
end;

function LoadInventory(Path: String; Inventory: TStringList): Boolean;
var
  Index: Integer;
begin
  Result := False;
  if not IsOrdinaryPath(Path) or not FileExists(Path) then
    Exit;
  try
    Inventory.LoadFromFile(Path);
  except
    Log('Cannot read inventory ' + Path + ': ' + GetExceptionMessage);
    Exit;
  end;
  if Inventory.Count = 0 then
    Exit;
  for Index := 0 to Inventory.Count - 1 do
    if not IsPayloadPath(Inventory[Index]) then
      Exit;
  Inventory.Sorted := True;
  Result := True;
end;

{ Preflight checks the prerequisite, registered location, and exact files to be touched. }
function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  InstallDir, RelativeName, FullName: String;
  Index, LaunchCode: Integer;
begin
  if not HasRequiredRuntime() then begin
    Result := 'Install the official Microsoft Visual C++ x64 Redistributable version {#RuntimeVersion} ' +
      'or newer, then run Setup again.' + #13#10 + RuntimeURL;
    Log(Result);
    if not WizardSilent and
       (SuppressibleMsgBox(Result + #13#10#13#10 + 'Open the Microsoft download page?', mbConfirmation,
        MB_YESNO, IDNO) = IDYES) then
      ShellExecAsOriginalUser('open', RuntimeURL, '', '', SW_SHOWNORMAL, ewNoWait, LaunchCode);
    Exit;
  end;

  InstallDir := RemoveBackslashUnlessRoot(WizardDirValue);
  if (PreviousDir <> '') and
     (CompareText(InstallDir, RemoveBackslashUnlessRoot(PreviousDir)) <> 0) then begin
    Result := 'Install upgrades and repairs in the registered location: ' + PreviousDir;
    Exit;
  end;
  if not IsOrdinaryPath(InstallDir) then begin
    Result := 'Choose an installation directory with no symbolic links or junctions in its path.';
    Exit;
  end;

  PreviousFiles.Clear;
  CandidateFiles.Clear;
  ExtractTemporaryFile(InventoryName);
  if not LoadInventory(ExpandConstant('{tmp}\') + InventoryName, CandidateFiles) then begin
    Result := 'The installer payload inventory could not be read.';
    Exit;
  end;
  FullName := AddBackslash(InstallDir) + InventoryName;
  if PreviousDir <> '' then begin
    if not LoadInventory(FullName, PreviousFiles) then begin
      Result := 'The existing payload inventory is missing or invalid. Uninstall the existing copy before continuing.';
      Exit;
    end;
  end else if FileExists(FullName) or DirExists(FullName) then begin
    Result := 'Choose a directory that does not contain another Amiga Boing installation.';
    Exit;
  end;

  for Index := 0 to CandidateFiles.Count - 1 do begin
    RelativeName := CandidateFiles[Index];
    FullName := AddBackslash(InstallDir) + RelativeName;
    if not IsOrdinaryPath(FullName) or DirExists(FullName) or
       (FileExists(FullName) and (PreviousFiles.IndexOf(RelativeName) < 0)) then begin
      Result := 'Setup cannot safely replace the following item: ' + FullName;
      Exit;
    end;
  end;
  Result := '';
end;

{ Give Restart Manager the obsolete paths as well as the files Setup will replace. }
procedure RegisterExtraCloseApplicationsResources();
var
  Index: Integer;
  FullName: String;
begin
  for Index := 0 to PreviousFiles.Count - 1 do
    if CandidateFiles.IndexOf(PreviousFiles[Index]) < 0 then begin
      FullName := ExpandConstant('{app}\') + PreviousFiles[Index];
      if IsOrdinaryPath(FullName) and FileExists(FullName) then
        RegisterExtraCloseApplicationsResource(True, FullName);
    end;
end;

{ Remove only named, obsolete payload files. Leave unrelated files and user data in place. }
procedure CurStepChanged(CurStep: TSetupStep);
var
  InstallDir, RelativeName, FullName, Warning: String;
  Index: Integer;
begin
  if CurStep <> ssPostInstall then
    Exit;
  InstallDir := ExpandConstant('{app}\');
  CleanPayload := True;
  for Index := 0 to PreviousFiles.Count - 1 do begin
    RelativeName := PreviousFiles[Index];
    if CandidateFiles.IndexOf(RelativeName) < 0 then begin
      FullName := InstallDir + RelativeName;
      if not IsOrdinaryPath(FullName) or (FileExists(FullName) and not DeleteFile(FullName)) then begin
        Log('Could not remove obsolete payload file: ' + FullName);
        CandidateFiles.Add(RelativeName);
        CleanPayload := False;
      end;
    end;
  end;
  if not CleanPayload then begin
    Warning := 'Close any running copy of Amiga Boing and run this installer again to finish removing obsolete program files.';
    try
      CandidateFiles.SaveToFile(InstallDir + InventoryName);
    except
      Log('Could not retain the obsolete-file inventory: ' + GetExceptionMessage);
      Warning := 'Setup could not finish updating program files. Uninstall Amiga Boing before reinstalling.';
    end;
    Log(Warning);
    SuppressibleMsgBox(Warning, mbError, MB_OK, IDOK);
  end;
end;

function PayloadReady(): Boolean;
begin
  Result := CleanPayload;
end;

function GetCustomSetupExitCode(): Integer;
begin
  if CleanPayload then
    Result := 0
  else
    Result := 20;
end;

procedure InitializeWizard();
begin
  PreviousFiles := TStringList.Create;
  CandidateFiles := TStringList.Create;
end;

procedure DeinitializeSetup();
begin
  if PreviousFiles <> nil then
    PreviousFiles.Free;
  if CandidateFiles <> nil then
    CandidateFiles.Free;
end;
