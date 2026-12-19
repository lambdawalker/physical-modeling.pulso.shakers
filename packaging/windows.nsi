Unicode true
!include "MUI2.nsh"
!include "x64.nsh"
!include "FileFunc.nsh"
Var CLAPDir
Var VSTDir
Var OldVSTDir
Name "Semilla"
OutFile "..\dist\Semilla-${VERSION}-Windows-x64-Setup.exe"
InstallDir "$LOCALAPPDATA\Programs\Semilla"
RequestExecutionLevel user
SetCompressor /SOLID lzma
VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "Semilla"
VIAddVersionKey "FileDescription" "Semilla shakers instrument setup"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "LegalCopyright" "Semilla contributors"
!define UninstallKey "Software\Microsoft\Windows\CurrentVersion\Uninstall\SemillaShakers"
!insertmacro MUI_PAGE_WELCOME
!define MUI_PAGE_HEADER_TEXT "Choose the VST3 folder"
!define MUI_PAGE_HEADER_SUBTEXT "Install Semilla and Semilla Multi for your DAW."
!define MUI_DIRECTORYPAGE_VARIABLE $VSTDir
!define MUI_DIRECTORYPAGE_TEXT_TOP "Choose a writable folder your DAW scans for VST3 plug-ins. The default folder is for your Windows account. CLAP plug-ins go in $LOCALAPPDATA\Programs\Common\CLAP. The standalone app will be installed separately."
!define MUI_DIRECTORYPAGE_TEXT_DESTINATION "VST3 plug-in folder"
!define MUI_PAGE_CUSTOMFUNCTION_LEAVE CheckVSTDir
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\Semilla.exe"
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
Function .onInit
  StrCpy $CLAPDir "$LOCALAPPDATA\Programs\Common\CLAP"
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "Semilla requires 64-bit Windows."
    Abort
  ${EndIf}
  ReadRegStr $OldVSTDir HKCU "${UninstallKey}" "VST3Dir"
  StrCpy $VSTDir "$OldVSTDir"
  ${If} $VSTDir == ""
    StrCpy $VSTDir "$LOCALAPPDATA\Programs\Common\VST3"
  ${EndIf}
  ${GetParameters} $0
  ${GetOptions} $0 "/VST3DIR=" $1
  ${IfNot} ${Errors}
    StrCpy $VSTDir "$1"
  ${EndIf}
  ClearErrors
FunctionEnd

Function CheckVSTDir
  ClearErrors
  CreateDirectory "$VSTDir"
  GetTempFileName $0 "$VSTDir"
  ${If} ${Errors}
    MessageBox MB_ICONSTOP "Choose a VST3 folder you have permission to write to." /SD IDOK
    SetErrorLevel 1
    Abort
  ${EndIf}
  Delete "$0"
  GetFullPathName $VSTDir "$VSTDir"
  SetErrorLevel 0
FunctionEnd

!macro RemovePlugin DIR NAME
  Delete "${DIR}\${NAME}.vst3\Contents\x86_64-win\${NAME}.vst3"
  RMDir "${DIR}\${NAME}.vst3\Contents\x86_64-win"
  RMDir "${DIR}\${NAME}.vst3\Contents"
  RMDir "${DIR}\${NAME}.vst3"
!macroend

Section "Install"
  SetOutPath "$CLAPDir"
  File "..\bin\windows\Semilla-${VERSION}.clap"
  File "..\bin\windows\SemillaMulti-${VERSION}.clap"
  WriteRegStr HKCU "${UninstallKey}" "CLAPDir" "$CLAPDir"
  Call CheckVSTDir
  SetOutPath "$VSTDir\Semilla.vst3\Contents\x86_64-win"
  File "..\bin\windows\Semilla.vst3\Contents\x86_64-win\Semilla.vst3"
  SetOutPath "$VSTDir\SemillaMulti.vst3\Contents\x86_64-win"
  File "..\bin\windows\SemillaMulti.vst3\Contents\x86_64-win\SemillaMulti.vst3"
  ${If} $OldVSTDir != ""
  ${AndIf} $OldVSTDir != $VSTDir
    !insertmacro RemovePlugin "$OldVSTDir" Semilla
    !insertmacro RemovePlugin "$OldVSTDir" SemillaMulti
  ${EndIf}
  WriteRegStr HKCU "${UninstallKey}" "VST3Dir" "$VSTDir"
  SetShellVarContext current
  SetOutPath "$INSTDIR"
  File "..\Source\standalone\out\Semilla.exe"
  File "${SDL_DLL}"
  File "..\Source\standalone\out\Semilla.app\Contents\Resources\Notices.txt"
  File "..\Source\standalone\PLAY.txt"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  CreateShortcut "$SMPROGRAMS\Semilla.lnk" "$INSTDIR\Semilla.exe"
  WriteRegStr HKCU "${UninstallKey}" "DisplayName" "Semilla Shakers"
  WriteRegStr HKCU "${UninstallKey}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKCU "${UninstallKey}" "DisplayIcon" "$INSTDIR\Semilla.exe"
  WriteRegStr HKCU "${UninstallKey}" "UninstallString" '$\"$INSTDIR\Uninstall.exe$\"'
  WriteRegDWORD HKCU "${UninstallKey}" "NoModify" 1
  WriteRegDWORD HKCU "${UninstallKey}" "NoRepair" 1
SectionEnd
Section "Uninstall"
  ReadRegStr $CLAPDir HKCU "${UninstallKey}" "CLAPDir"
  ${If} $CLAPDir != ""
    Delete "$CLAPDir\Semilla-${VERSION}.clap"
    Delete "$CLAPDir\SemillaMulti-${VERSION}.clap"
  ${EndIf}
  ReadRegStr $VSTDir HKCU "${UninstallKey}" "VST3Dir"
  ${If} $VSTDir != ""
    !insertmacro RemovePlugin "$VSTDir" Semilla
    !insertmacro RemovePlugin "$VSTDir" SemillaMulti
  ${EndIf}
  SetShellVarContext current
  Delete "$SMPROGRAMS\Semilla.lnk"
  Delete "$INSTDIR\Semilla.exe"
  Delete "$INSTDIR\SDL2.dll"
  Delete "$INSTDIR\PLAY.txt"
  Delete "$INSTDIR\Notices.txt"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
  DeleteRegKey HKCU "${UninstallKey}"
SectionEnd
