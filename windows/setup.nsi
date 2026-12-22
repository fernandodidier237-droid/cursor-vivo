Unicode true
Name "Cursor Vivo 4.0 Preview"
OutFile "out\CursorVivo-Setup-x64.exe"
InstallDir "$LOCALAPPDATA\CursorVivo"
RequestExecutionLevel user
Icon "app.ico"
Page license
LicenseData "..\LICENSE"
Page instfiles
!define APP "Software\Microsoft\Windows\CurrentVersion\Uninstall\CursorVivo"
Section
 SetOutPath "$INSTDIR"
 File "out\CursorVivo.exe"
 File "..\LICENSE"
 WriteUninstaller "$INSTDIR\Uninstall.exe"
 CreateShortcut "$SMPROGRAMS\Cursor Vivo.lnk" "$INSTDIR\CursorVivo.exe"
 WriteRegStr HKCU "${APP}" "DisplayName" "Cursor Vivo 4.0 Preview"
 WriteRegStr HKCU "${APP}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
 IfSilent +2
 Exec '"$INSTDIR\CursorVivo.exe"'
SectionEnd
Section "Uninstall"
 FindWindow $0 "#32770" "Cursor Vivo 4.0 · Windows Preview"
 StrCmp $0 0 +3
 MessageBox MB_OK "Cierra Cursor Vivo con Salir antes de desinstalar." /SD IDOK
 Abort
 Delete "$SMPROGRAMS\Cursor Vivo.lnk"
 Delete "$INSTDIR\CursorVivo.exe"
 Delete "$INSTDIR\LICENSE"
 Delete "$INSTDIR\Uninstall.exe"
 RMDir "$INSTDIR"
 DeleteRegKey HKCU "${APP}"
 DeleteRegValue HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "CursorVivo"
 DeleteRegKey HKCU "Software\CursorVivo"
SectionEnd
