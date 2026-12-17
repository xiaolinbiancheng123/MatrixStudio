Unicode true
Icon "docs\matrix.ico"
Name "Matrix Studio Desktop 2.2.0"
OutFile "MatrixStudio-Setup.exe"
RequestExecutionLevel user
InstallDir "$LOCALAPPDATA\Programs\MatrixStudioDesktop2"
SetCompressor zlib
Page components
Page instfiles
UninstPage uninstConfirm
UninstPage instfiles
LoadLanguageFile "${NSISDIR}\Contrib\Language files\SimpChinese.nlf"
Section "桌面工作站（当前用户）"
SectionIn RO
SetOutPath "$INSTDIR"
File /r /x icon.o /x portable.ini /x TestOutput /x Data "Portable\*.*"
WriteUninstaller "$INSTDIR\Uninstall.exe"
CreateShortcut "$SMPROGRAMS\Matrix Studio Desktop 2.lnk" "$INSTDIR\MatrixStudio.exe"
WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\MatrixStudioDesktop2" "DisplayName" "Matrix Studio Desktop 2.2.0"
WriteRegStr HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\MatrixStudioDesktop2" "UninstallString" '$\"$INSTDIR\Uninstall.exe$\"'
SectionEnd
Section /o "添加 .mstudio 打开方式"
WriteRegStr HKCU "Software\Classes\MatrixStudio2.Project\shell\open\command" "" '$\"$INSTDIR\MatrixStudio.exe$\" $\"%1$\"'
WriteRegStr HKCU "Software\Classes\.mstudio\OpenWithProgids" "MatrixStudio2.Project" ""
SectionEnd
Section "Uninstall"
Delete "$SMPROGRAMS\Matrix Studio Desktop 2.lnk"
DeleteRegKey HKCU "Software\Microsoft\Windows\CurrentVersion\Uninstall\MatrixStudioDesktop2"
DeleteRegValue HKCU "Software\Classes\.mstudio\OpenWithProgids" "MatrixStudio2.Project"
DeleteRegKey HKCU "Software\Classes\MatrixStudio2.Project"
!include "uninstall-files.nsh"
Delete "$INSTDIR\Uninstall.exe"
RMDir "$INSTDIR"
SectionEnd
