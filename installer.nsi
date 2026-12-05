!include "MUI2.nsh"

Name "FL-DSP Studio"
OutFile "FL-DSP-Studio-Setup-x64.exe"
InstallDir "$LOCALAPPDATA\FL-DSP Studio"
RequestExecutionLevel user

!define MUI_ICON "assets\icon.ico"
!define MUI_UNICON "assets\icon.ico"

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "Italian"

Section "FL-DSP Studio (Programma Principale)" SecMain
  SectionIn RO
  SetOutPath "$INSTDIR"
  File "FL-DSP-Studio-Windows\FL_DSP_Studio.exe"
  SetOutPath "$INSTDIR\assets"
  File /r "FL-DSP-Studio-Windows\assets\*.*"
  WriteUninstaller "$INSTDIR\Uninstall.exe"

  CreateDirectory "$SMPROGRAMS\FL-DSP Studio"
  CreateShortcut "$SMPROGRAMS\FL-DSP Studio\FL-DSP Studio.lnk" "$INSTDIR\FL_DSP_Studio.exe" "" "$INSTDIR\FL_DSP_Studio.exe" 0
  CreateShortcut "$SMPROGRAMS\FL-DSP Studio\Disinstalla.lnk" "$INSTDIR\Uninstall.exe"
SectionEnd

Section "Collegamento sul Desktop (FL-DSP Studio)" SecDesktop
  SetOutPath "$INSTDIR"
  CreateShortcut "$DESKTOP\FL-DSP Studio.lnk" "$INSTDIR\FL_DSP_Studio.exe" "" "$INSTDIR\FL_DSP_Studio.exe" 0
SectionEnd

Section /o "Estensione Demucs AI (~2 GB - Separazione Strumenti)" SecAI
  DetailPrint "Configurazione Python e installazione Demucs AI in corso..."
  nsExec::ExecToLog 'cmd.exe /c where python >nul 2>&1 || winget install --id Python.Python.3.11 -e --source winget --accept-package-agreements --accept-source-agreements'
  nsExec::ExecToLog 'cmd.exe /c pip install demucs torchcodec soundfile'
SectionEnd

LangString DESC_SecMain ${LANG_ITALIAN} "Workstation Audio C++ con Equalizzatore, Compressore e Stem Splitter FFT."
LangString DESC_SecDesktop ${LANG_ITALIAN} "Crea l'icona 'FL-DSP Studio' sul Desktop di Windows."
LangString DESC_SecAI ${LANG_ITALIAN} "Scarica e installa la rete neurale Demucs AI per separare Batteria, Basso, Voce e Melodia."

!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${SecMain} $(DESC_SecMain)
  !insertmacro MUI_DESCRIPTION_TEXT ${SecDesktop} $(DESC_SecDesktop)
  !insertmacro MUI_DESCRIPTION_TEXT ${SecAI} $(DESC_SecAI)
!insertmacro MUI_FUNCTION_DESCRIPTION_END

Section "Uninstall"
  Delete "$DESKTOP\FL-DSP Studio.lnk"
  RMDir /r "$SMPROGRAMS\FL-DSP Studio"
  RMDir /r "$INSTDIR"
SectionEnd
