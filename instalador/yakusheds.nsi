; Instalador de YakuSheds. No pide permisos de administrador: instala solo para quien lo ejecuta.
; Compilar:  makensis -DORIGEN=<carpeta de arma.sh> -DSALIDA=<YakuSheds-0.7.0-instalador.exe> instalador/yakusheds.nsi
Unicode true
!include "MUI2.nsh"
!include "x64.nsh"
!include "WinVer.nsh"
!include "FileFunc.nsh"
!ifndef VERSION
  !define VERSION "0.7.0"
!endif
!define AUTOR "Juan Pablo Sebastián Chavarría Castillo"
!define CLAVE "Software\Microsoft\Windows\CurrentVersion\Uninstall\YakuSheds"
Name "YakuSheds ${VERSION}"
OutFile "${SALIDA}"
InstallDir "$LOCALAPPDATA\Programs\YakuSheds"
InstallDirRegKey HKCU "Software\YakuSheds" "Carpeta"
RequestExecutionLevel user
SetCompressor /SOLID lzma
BrandingText "YakuSheds, por ${AUTOR}"
!define MUI_ICON "..\recursos\yakusheds.ico"
!define MUI_UNICON "..\recursos\yakusheds.ico"
!define MUI_ABORTWARNING
!define MUI_WELCOMEFINISHPAGE_BITMAP "lateral.bmp"
!define MUI_UNWELCOMEFINISHPAGE_BITMAP "lateral.bmp"
!define MUI_WELCOMEPAGE_TITLE "YakuSheds ${VERSION}"
!define MUI_WELCOMEPAGE_TEXT "Programa de hidrología de cuencas.$\r$\n$\r$\nSe instala en su cuenta de Windows, sin permisos de administrador. Ocupa unos 65 MB y funciona sin internet.$\r$\n$\r$\nCierre YakuSheds si está abierto."
!define MUI_FINISHPAGE_RUN "$INSTDIR\YakuSheds.exe"
!define MUI_FINISHPAGE_RUN_TEXT "Abrir YakuSheds"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "Spanish"
VIProductVersion "${VERSION}.0"
VIAddVersionKey /LANG=1034 "ProductName" "YakuSheds"
VIAddVersionKey /LANG=1034 "FileDescription" "Instalador de YakuSheds"
VIAddVersionKey /LANG=1034 "FileVersion" "${VERSION}"
VIAddVersionKey /LANG=1034 "ProductVersion" "${VERSION}"
VIAddVersionKey /LANG=1034 "CompanyName" "${AUTOR}"
VIAddVersionKey /LANG=1034 "LegalCopyright" "© 2026 ${AUTOR}"

Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_ICONSTOP "YakuSheds necesita Windows de 64 bits."
    Abort
  ${EndIf}
  ${IfNot} ${AtLeastWin10}
    MessageBox MB_ICONSTOP "YakuSheds necesita Windows 10 (versión 1809) o Windows 11."
    Abort
  ${EndIf}
FunctionEnd

Section "YakuSheds"
  SetOutPath "$INSTDIR"
  ; Una versión anterior puede tener archivos que ya no se usan
  RMDir /r "$INSTDIR\manuales"
  RMDir /r "$INSTDIR\python"
  File /r "${ORIGEN}/*.*"
  WriteUninstaller "$INSTDIR\Desinstalar.exe"
  CreateDirectory "$SMPROGRAMS\YakuSheds"
  CreateShortcut "$SMPROGRAMS\YakuSheds\YakuSheds.lnk" "$INSTDIR\YakuSheds.exe"
  Delete "$SMPROGRAMS\YakuSheds\Manual de usuario.lnk"
  CreateShortcut "$SMPROGRAMS\YakuSheds\Manual de la interfaz.lnk" "$INSTDIR\manuales\manual\manual-de-usuario.html"
  CreateShortcut "$SMPROGRAMS\YakuSheds\Tutorial.lnk" "$INSTDIR\manuales\manual\tutorial-antapucro.html"
  CreateShortcut "$SMPROGRAMS\YakuSheds\Desinstalar YakuSheds.lnk" "$INSTDIR\Desinstalar.exe"
  CreateShortcut "$DESKTOP\YakuSheds.lnk" "$INSTDIR\YakuSheds.exe"
  WriteRegStr HKCU "Software\YakuSheds" "Carpeta" "$INSTDIR"
  WriteRegStr HKCU "Software\Classes\.yks" "" "YakuSheds.Proyecto"
  WriteRegStr HKCU "Software\Classes\YakuSheds.Proyecto" "" "Proyecto de YakuSheds"
  WriteRegStr HKCU "Software\Classes\YakuSheds.Proyecto\DefaultIcon" "" "$INSTDIR\YakuSheds.exe,0"
  WriteRegStr HKCU "Software\Classes\YakuSheds.Proyecto\shell\open\command" "" '"$INSTDIR\YakuSheds.exe" "%1"'
  WriteRegStr HKCU "${CLAVE}" "DisplayName" "YakuSheds"
  WriteRegStr HKCU "${CLAVE}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKCU "${CLAVE}" "Publisher" "${AUTOR}"
  WriteRegStr HKCU "${CLAVE}" "DisplayIcon" "$INSTDIR\YakuSheds.exe"
  WriteRegStr HKCU "${CLAVE}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKCU "${CLAVE}" "UninstallString" '"$INSTDIR\Desinstalar.exe"'
  WriteRegStr HKCU "${CLAVE}" "QuietUninstallString" '"$INSTDIR\Desinstalar.exe" /S'
  WriteRegDWORD HKCU "${CLAVE}" "NoModify" 1
  WriteRegDWORD HKCU "${CLAVE}" "NoRepair" 1
  ${GetSize} "$INSTDIR" "/S=0K" $0 $1 $2
  WriteRegDWORD HKCU "${CLAVE}" "EstimatedSize" $0
  System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
SectionEnd

Section "Uninstall"
  ; Se borra solo lo que puso el instalador. Si el usuario guardó algo en esta carpeta, se queda.
  Delete "$INSTDIR\*.exe"
  Delete "$INSTDIR\*.dll"
  RMDir /r "$INSTDIR\platforms"
  RMDir /r "$INSTDIR\iconengines"
  RMDir /r "$INSTDIR\imageformats"
  RMDir /r "$INSTDIR\tls"
  RMDir /r "$INSTDIR\proj"
  Delete "$INSTDIR\datos\obrajillo.tif"
  Delete "$INSTDIR\datos\ejemplo-series.csv"
  Delete "$INSTDIR\datos\lurin.tif.aux.xml"
  Delete "$INSTDIR\datos\obrajillo.tif.aux.xml"
  Delete "$INSTDIR\datos\LEAME.txt"
  Delete "$INSTDIR\datos\lurin.tif"
  Delete "$INSTDIR\datos\lurin-series.csv"
  Delete "$INSTDIR\datos\lurin-maximos.csv"
  Delete "$INSTDIR\datos\limites\peru.gpkg"
  RMDir "$INSTDIR\datos\limites"
  RMDir "$INSTDIR\datos"
  RMDir /r "$INSTDIR\manuales"
  RMDir /r "$INSTDIR\python"
  RMDir /r "$INSTDIR\licencias"
  RMDir "$INSTDIR"
  RMDir /r "$SMPROGRAMS\YakuSheds"
  Delete "$DESKTOP\YakuSheds.lnk"
  DeleteRegKey HKCU "Software\YakuSheds"
  DeleteRegKey HKCU "Software\Classes\YakuSheds.Proyecto"
  DeleteRegValue HKCU "Software\Classes\.yks" ""
  DeleteRegKey HKCU "${CLAVE}"
SectionEnd
