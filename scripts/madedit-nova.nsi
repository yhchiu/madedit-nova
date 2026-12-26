Target amd64-unicode
RequestExecutionLevel user
Name "MadEdit Nova ${VERSION}"
OutFile "${OUTPUT}"
Icon "../images/madedit-nova.ico"
UninstallIcon "../images/madedit-nova.ico"
InstallDir "$LOCALAPPDATA\Programs\MadEdit Nova"
SetCompressor /SOLID lzma
!define REGKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\MadEditNova"

Page instfiles
UninstPage uninstConfirm
UninstPage instfiles

Section
    SetOutPath "$INSTDIR"
    File /r "${SOURCE}\*"
    ; Only seed a new profile. Never move or replace either edition's settings.
    IfFileExists "$INSTDIR\MadEdit.cfg" profile_done
    IfFileExists "$LOCALAPPDATA\Programs\MadEdit\MadEdit.cfg" 0 profile_done
    CopyFiles /SILENT "$LOCALAPPDATA\Programs\MadEdit\MadEdit.cfg" "$INSTDIR"
    profile_done:
    WriteUninstaller "$INSTDIR\Uninstall.exe"
    CreateShortcut "$SMPROGRAMS\MadEdit Nova.lnk" "$INSTDIR\MadEditNova.exe"
    WriteRegStr HKCU "${REGKEY}" "DisplayName" "MadEdit Nova"
    WriteRegStr HKCU "${REGKEY}" "DisplayVersion" "${VERSION}"
    WriteRegStr HKCU "${REGKEY}" "DisplayIcon" "$INSTDIR\MadEditNova.exe"
    WriteRegStr HKCU "${REGKEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
    WriteRegDWORD HKCU "${REGKEY}" "NoModify" 1
    WriteRegDWORD HKCU "${REGKEY}" "NoRepair" 1
SectionEnd

Section "Uninstall"
    Delete "$SMPROGRAMS\MadEdit Nova.lnk"
    DeleteRegKey HKCU "${REGKEY}"
    ; Leave entries belonging to another copy of the editor intact.
    ReadRegStr $0 HKCU "Software\Classes\*\shell\MadEdit Nova\command" ""
    StrCmp $0 '"$INSTDIR\MadEditNova.exe" "%1"' 0 +2
    DeleteRegKey HKCU "Software\Classes\*\shell\MadEdit Nova"
    !include "${UNINSTALL}"
    Delete "$INSTDIR\Uninstall.exe"
    RMDir "$INSTDIR"
SectionEnd
