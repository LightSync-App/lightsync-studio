!include MUI2.nsh
!include LogicLib.nsh
!include nsDialogs.nsh
!include WinMessages.nsh

!define MUI_BGCOLOR "0B0D14"
!define MUI_TEXTCOLOR "E8ECF4"
!define MUI_WELCOMEPAGE_TITLE "Welcome to LightSync Studio"
!define MUI_WELCOMEPAGE_TEXT "Design synchronized light shows and run them from your Windows PC."
!define MUI_DIRECTORYPAGE_TEXT_TOP "Choose where LightSync Studio should be installed."
!define MUI_INSTFILESPAGE_HEADER_TEXT "Installing LightSync Studio"
!define MUI_INSTFILESPAGE_HEADER_SUBTEXT "Setting up your local show studio."
!define MUI_FINISHPAGE_TITLE "LightSync Studio is ready"
!define MUI_FINISHPAGE_TEXT "Launch Studio to design and run your next synchronized light show."
!define MUI_FINISHPAGE_RUN_TEXT "Launch LightSync Studio"
!define MUI_BUTTONTEXT_NEXT "Continue"
!define MUI_BUTTONTEXT_INSTALL "Install Studio"

!macro customHeader
!macroend

!macro customWelcomePage
  Page custom LightSyncWelcomePage
!macroend

!macro customPageAfterChangeDir
  Page custom LightSyncReviewPage
!macroend

!ifndef BUILD_UNINSTALLER
  Var LightSyncHeadingFont
  Var LightSyncBodyFont
  Var LightSyncDetailFont
  Var LightSyncBrandFont

  Function LightSyncWelcomePage
    !insertmacro MUI_HEADER_TEXT "Welcome" "Set up LightSync Studio on this device."
    InitPluginsDir
    File /oname=$PLUGINSDIR\lightsync-installer-logo.bmp "${PROJECT_DIR}\assets\installer-logo.bmp"
    nsDialogs::Create 1018
    Pop $0
    ${If} $0 == error
      Abort
    ${EndIf}
    StrCpy $1 $0
    SetCtlColors $1 "172033" "F0F0F0"
    ${NSD_CreateBitmap} 12 48 96 96 ""
    Pop $1
    ${NSD_SetBitmap} $1 "$PLUGINSDIR\lightsync-installer-logo.bmp" $2
    ${NSD_CreateLabel} 2 150 116 44 "LightSync Studio"
    Pop $0
    SetCtlColors $0 "172033" transparent
    ${If} $LightSyncHeadingFont == ""
      CreateFont $LightSyncHeadingFont "Segoe UI" "18" "700"
      CreateFont $LightSyncBodyFont "Segoe UI" "12" "400"
      CreateFont $LightSyncDetailFont "Segoe UI" "11" "400"
      CreateFont $LightSyncBrandFont "Segoe UI" "11" "700"
    ${EndIf}
    SendMessage $0 ${WM_SETFONT} $LightSyncBrandFont 1
    ${NSD_CreateLabel} 144 24 305 36 "Make the room move."
    Pop $0
    SetCtlColors $0 "101828" transparent
    SendMessage $0 ${WM_SETFONT} $LightSyncHeadingFont 1
    ${NSD_CreateLabel} 144 68 305 48 "Design and run synchronized light shows from this PC."
    Pop $0
    SetCtlColors $0 "3E4A5C" transparent
    SendMessage $0 ${WM_SETFONT} $LightSyncBodyFont 1
    ${NSD_CreateLabel} 144 140 305 24 "Show setups stay on this device."
    Pop $0
    SetCtlColors $0 "263445" transparent
    SendMessage $0 ${WM_SETFONT} $LightSyncDetailFont 1
    ${NSD_CreateLabel} 144 172 305 34 "Live rooms end when Studio closes."
    Pop $0
    SetCtlColors $0 "5E6878" transparent
    SendMessage $0 ${WM_SETFONT} $LightSyncDetailFont 1
    System::Call 'user32::AnimateWindow(p $HWNDPARENT, i 220, i 0x00080000)'
    nsDialogs::Show
    ${NSD_FreeBitmap} $2
  FunctionEnd

  Function LightSyncReviewPage
    !insertmacro MUI_HEADER_TEXT "Final review" "Check your install destination before continuing."
    nsDialogs::Create 1018
    Pop $0
    ${If} $0 == error
      Abort
    ${EndIf}
    StrCpy $1 $0
    SetCtlColors $1 "172033" "F0F0F0"
    ${NSD_CreateBitmap} 12 48 96 96 ""
    Pop $1
    ${NSD_SetBitmap} $1 "$PLUGINSDIR\lightsync-installer-logo.bmp" $2
    ${NSD_CreateLabel} 2 150 116 44 "LightSync Studio"
    Pop $0
    SetCtlColors $0 "172033" transparent
    ${If} $LightSyncHeadingFont == ""
      CreateFont $LightSyncHeadingFont "Segoe UI" "18" "700"
      CreateFont $LightSyncBodyFont "Segoe UI" "12" "400"
      CreateFont $LightSyncDetailFont "Segoe UI" "11" "400"
      CreateFont $LightSyncBrandFont "Segoe UI" "11" "700"
    ${EndIf}
    SendMessage $0 ${WM_SETFONT} $LightSyncBrandFont 1
    ${NSD_CreateLabel} 144 24 305 36 "Ready to install."
    Pop $0
    SetCtlColors $0 "101828" transparent
    SendMessage $0 ${WM_SETFONT} $LightSyncHeadingFont 1
    ${NSD_CreateLabel} 144 68 305 48 "Install LightSync Studio on this PC."
    Pop $0
    SetCtlColors $0 "3E4A5C" transparent
    SendMessage $0 ${WM_SETFONT} $LightSyncBodyFont 1
    ${NSD_CreateLabel} 144 140 305 44 "Show setups stay on this device. Live rooms end when Studio closes."
    Pop $0
    SetCtlColors $0 "5E6878" transparent
    SendMessage $0 ${WM_SETFONT} $LightSyncDetailFont 1
    System::Call 'user32::AnimateWindow(p $HWNDPARENT, i 220, i 0x00080000)'
    nsDialogs::Show
    ${NSD_FreeBitmap} $2
  FunctionEnd

!endif
