!include "MUI2.nsh"

Name "LightSync Studio"
OutFile "LightSync-Studio-Setup-x64.exe"
InstallDir "$LOCALAPPDATA\LightSync Studio"
InstallDirRegKey HKCU "Software\LightSync Studio" "InstallDir"
RequestExecutionLevel user

!define MUI_ABORTWARNING

Section "LightSync Studio"
  SetOutPath "$INSTDIR"
  File /r "..\..\release\native\LightSync Studio\*.*"

  WriteRegStr HKCU "Software\LightSync Studio" "InstallDir" "$INSTDIR"
  WriteUninstaller "$INSTDIR\Uninstall.exe"

  CreateDirectory "$SMPROGRAMS\LightSync"
  CreateShortcut "$SMPROGRAMS\LightSync\LightSync Studio.lnk" "$INSTDIR\LightSyncStudio.exe"
  CreateShortcut "$DESKTOP\LightSync Studio.lnk" "$INSTDIR\LightSyncStudio.exe"
SectionEnd

Section "Uninstall"
  Delete "$SMPROGRAMS\LightSync\LightSync Studio.lnk"
  Delete "$DESKTOP\LightSync Studio.lnk"
  RMDir "$SMPROGRAMS\LightSync"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir /r "$INSTDIR"
  DeleteRegKey HKCU "Software\LightSync Studio"
SectionEnd
