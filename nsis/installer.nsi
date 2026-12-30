;
; Copyright 2025-2026 voidtools / David Carpenter
;
; Single x64 installer with automatic OS UI language selection (Chinese / English).
; Output: ..\release\${VERSION}\voidImageViewer-Setup.exe
;

!verbose 3

!ifndef VS_VERSION
	!define VS_VERSION "vs2026"
!endif

!ifndef BUILD_CONFIG
	!define BUILD_CONFIG "Release"
!endif

; We request user level and elevate via voidImageViewer.exe /install when needed.
RequestExecutionLevel user

CRCCheck On
XPStyle on

; includes
!include "MUI.nsh"
!include "version.nsh"
!include WinMessages.nsh
!include InstallOptions.nsh
!include FileFunc.nsh

; x64 only
!define TARGETMACHINE "x64"
InstallDir "$PROGRAMFILES64\voidImageViewer"

; vars
Var existing_ini_filename
Var admin_install_options
Var user_install_options
Var io_file1
Var io_file2

BrandingText "void Image Viewer ${VERSION}${BETAVERSION} (x64) Setup"

SetCompressor /SOLID lzma
Name "void Image Viewer"

!ifndef OUT_FILE
	!define OUT_FILE "..\release\${VERSION}\voidImageViewer-Setup.exe"
!endif

OutFile "${OUT_FILE}"

; MUI settings
!define MUI_ICON "..\res\voidImageViewer.ico"

!insertmacro MUI_PAGE_LICENSE $(license_data)
!insertmacro MUI_PAGE_DIRECTORY

Page custom InstallOptions
Page custom InstallOptions2

!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_UNPAGE_FINISH

; Languages bundled into the single installer (English first as default fallback)
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "SimpChinese"

LicenseLangString license_data ${LANG_ENGLISH} "installer_license_English.txt"
LicenseLangString license_data ${LANG_SIMPCHINESE} "installer_license_Chinese.txt"

LangString MSG_NOT_X64 ${LANG_ENGLISH} "OS is not x64.$\nInstall anyway?"
LangString MSG_NOT_X64 ${LANG_SIMPCHINESE} "当前操作系统不是 64 位。$\n仍要继续安装吗？"

LangString MSG_ADMIN_FAIL ${LANG_ENGLISH} "Failed to execute admin command"
LangString MSG_ADMIN_FAIL ${LANG_SIMPCHINESE} "执行管理员安装命令失败"

LangString MSG_OPTS_FAIL ${LANG_ENGLISH} "Failed to execute install options"
LangString MSG_OPTS_FAIL ${LANG_SIMPCHINESE} "执行安装选项配置失败"

LangString HDR_OPTS_TITLE ${LANG_ENGLISH} "Select Install Options"
LangString HDR_OPTS_TITLE ${LANG_SIMPCHINESE} "选择安装选项"

LangString HDR_OPTS_SUB ${LANG_ENGLISH} "Choose any additional install options."
LangString HDR_OPTS_SUB ${LANG_SIMPCHINESE} "请选择需要的附加安装选项。"

!insertmacro GetOptions

; Version Info
VIProductVersion "${VERSION_NUMERIC}"
VIAddVersionKey "ProductName" "void Image Viewer"
VIAddVersionKey "Comments" ""
VIAddVersionKey "CompanyName" ""
VIAddVersionKey "LegalTrademarks" ""
VIAddVersionKey "LegalCopyright" "Copyright (c) 2025-2026 voidtools / David Carpenter"
VIAddVersionKey "FileDescription" "void Image Viewer Setup (x64)"
VIAddVersionKey "FileVersion" "${VERSION}${BETAVERSION}.x64"
VIAddVersionKey "ProductVersion" "${VERSION}${BETAVERSION}.x64"

Function .onInit

	; Match OS UI language: Chinese (PRIMARYLANGID 0x04) -> Simplified Chinese, else English.
	System::Call 'kernel32::GetUserDefaultUILanguage() i.r0'
	IntOp $0 $0 & 0x3FF
	IntCmp $0 4 0 set_lang_en set_lang_en
	StrCpy $LANGUAGE ${LANG_SIMPCHINESE}
	StrCpy $io_file1 "InstallOptions_Chinese.ini"
	StrCpy $io_file2 "InstallOptions2_Chinese.ini"
	Goto lang_done
set_lang_en:
	StrCpy $LANGUAGE ${LANG_ENGLISH}
	StrCpy $io_file1 "InstallOptions.ini"
	StrCpy $io_file2 "InstallOptions2.ini"
lang_done:

	; Extract both option INI pairs and use the one matching $LANGUAGE at runtime.
	!insertmacro INSTALLOPTIONS_EXTRACT "InstallOptions.ini"
	!insertmacro INSTALLOPTIONS_EXTRACT "InstallOptions2.ini"
	!insertmacro INSTALLOPTIONS_EXTRACT "InstallOptions_Chinese.ini"
	!insertmacro INSTALLOPTIONS_EXTRACT "InstallOptions2_Chinese.ini"

	; Remember previous x64 install dir.
	ClearErrors
	SetRegView 64
	ReadRegStr $R2 HKLM "SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\voidImageViewer" 'UninstallString'
	IfErrors no_existing_install_dir

	ClearErrors
	System::Call 'Shlwapi::PathUnquoteSpaces(tR2R2)'
	System::Call 'Shlwapi::PathRemoveFileSpec(tR2R2) i.r1'
	IfErrors no_existing_install_dir
	IntCmp $1 0 no_existing_install_dir
	StrCmp $R2 "" no_existing_install_dir
	StrCpy $INSTDIR $R2

no_existing_install_dir:

	StrCpy $existing_ini_filename "$APPDATA\voidImageViewer\voidImageViewer.ini"
	ReadINIStr $0 "$INSTDIR\voidImageViewer.ini" "voidImageViewer" "appdata"
	StrCmp $0 "0" 0 skip_check_app_data
	StrCpy $existing_ini_filename "$INSTDIR\voidImageViewer.ini"
	WriteINIStr "$PLUGINSDIR\$io_file1" "Field 2" "State" "0"
	WriteINIStr "$PLUGINSDIR\$io_file1" "Field 3" "State" "1"

skip_check_app_data:

	; Warn if running on a 32-bit Windows OS.
	System::Call "kernel32::GetCurrentProcess() i .s"
	System::Call "kernel32::IsWow64Process(i s, *i .r0)"
	IntCmp $0 0 is32
	Goto is64

is32:
	MessageBox MB_YESNOCANCEL|MB_ICONEXCLAMATION "$(MSG_NOT_X64)" IDYES is64
	Abort

is64:

FunctionEnd

Function un.onInit

	; Match OS UI language in uninstaller as well.
	System::Call 'kernel32::GetUserDefaultUILanguage() i.r0'
	IntOp $0 $0 & 0x3FF
	IntCmp $0 4 0 un_lang_en un_lang_en
	StrCpy $LANGUAGE ${LANG_SIMPCHINESE}
	Goto un_lang_done
un_lang_en:
	StrCpy $LANGUAGE ${LANG_ENGLISH}
un_lang_done:

	StrCpy $existing_ini_filename "$APPDATA\voidImageViewer\voidImageViewer.ini"
	ReadINIStr $0 "$INSTDIR\voidImageViewer.ini" "voidImageViewer" "appdata"
	StrCmp $0 "0" 0 skip_check_app_data
	StrCpy $existing_ini_filename "$INSTDIR\voidImageViewer.ini"

skip_check_app_data:

FunctionEnd

Section "voidImageViewer" SECTION_VOIDIMAGEVIEWER

	StrCpy $admin_install_options ""
	StrCpy $user_install_options ""

	; appdata
	ReadINIStr $R0 "$PLUGINSDIR\$io_file1" "Field 2" "State"
	StrCmp $R0 "0" no_app_data
	StrCpy $admin_install_options "$admin_install_options /appdata"
	Goto skip_app_data
no_app_data:
	StrCpy $admin_install_options "$admin_install_options /noappdata"
skip_app_data:

	; startmenu
	ReadINIStr $R0 "$PLUGINSDIR\$io_file2" "Field 1" "State"
	StrCmp $R0 "0" no_startmenu
	StrCpy $admin_install_options "$admin_install_options /startmenu"
	Goto skip_startmenu
no_startmenu:
	StrCpy $admin_install_options "$admin_install_options /nostartmenu"
skip_startmenu:

	; BMP Associations
	ReadINIStr $R0 "$PLUGINSDIR\$io_file2" "Field 3" "State"
	StrCmp $R0 "0" no_bmp_association
	StrCpy $user_install_options "$user_install_options /bmp"
	Goto skip_bmp_association
no_bmp_association:
	StrCpy $user_install_options "$user_install_options /nobmp"
skip_bmp_association:

	; GIF Associations
	ReadINIStr $R0 "$PLUGINSDIR\$io_file2" "Field 4" "State"
	StrCmp $R0 "0" no_gif_association
	StrCpy $user_install_options "$user_install_options /gif"
	Goto skip_gif_association
no_gif_association:
	StrCpy $user_install_options "$user_install_options /nogif"
skip_gif_association:

	; ICO Associations
	ReadINIStr $R0 "$PLUGINSDIR\$io_file2" "Field 5" "State"
	StrCmp $R0 "0" no_ico_association
	StrCpy $user_install_options "$user_install_options /ico"
	Goto skip_ico_association
no_ico_association:
	StrCpy $user_install_options "$user_install_options /noico"
skip_ico_association:

	; JPEG Associations
	ReadINIStr $R0 "$PLUGINSDIR\$io_file2" "Field 6" "State"
	StrCmp $R0 "0" no_jpeg_association
	StrCpy $user_install_options "$user_install_options /jpeg"
	Goto skip_jpeg_association
no_jpeg_association:
	StrCpy $user_install_options "$user_install_options /nojpeg"
skip_jpeg_association:

	; JPG Associations
	ReadINIStr $R0 "$PLUGINSDIR\$io_file2" "Field 7" "State"
	StrCmp $R0 "0" no_jpg_association
	StrCpy $user_install_options "$user_install_options /jpg"
	Goto skip_jpg_association
no_jpg_association:
	StrCpy $user_install_options "$user_install_options /nojpg"
skip_jpg_association:

	; PNG Associations
	ReadINIStr $R0 "$PLUGINSDIR\$io_file2" "Field 8" "State"
	StrCmp $R0 "0" no_png_association
	StrCpy $user_install_options "$user_install_options /png"
	Goto skip_png_association
no_png_association:
	StrCpy $user_install_options "$user_install_options /nopng"
skip_png_association:

	; TIF Associations
	ReadINIStr $R0 "$PLUGINSDIR\$io_file2" "Field 9" "State"
	StrCmp $R0 "0" no_tif_association
	StrCpy $user_install_options "$user_install_options /tif"
	Goto skip_tif_association
no_tif_association:
	StrCpy $user_install_options "$user_install_options /notif"
skip_tif_association:

	; TIFF Associations
	ReadINIStr $R0 "$PLUGINSDIR\$io_file2" "Field 10" "State"
	StrCmp $R0 "0" no_tiff_association
	StrCpy $user_install_options "$user_install_options /tiff"
	Goto skip_tiff_association
no_tiff_association:
	StrCpy $user_install_options "$user_install_options /notiff"
skip_tiff_association:

	; WEBP Associations
	ReadINIStr $R0 "$PLUGINSDIR\$io_file2" "Field 11" "State"
	StrCmp $R0 "0" no_webp_association
	StrCpy $user_install_options "$user_install_options /webp"
	Goto skip_webp_association
no_webp_association:
	StrCpy $user_install_options "$user_install_options /nowebp"
skip_webp_association:

	; HEIC Associations
	ReadINIStr $R0 "$PLUGINSDIR\$io_file2" "Field 12" "State"
	StrCmp $R0 "0" no_heic_association
	StrCpy $user_install_options "$user_install_options /heic"
	Goto skip_heic_association
no_heic_association:
	StrCpy $user_install_options "$user_install_options /noheic"
skip_heic_association:

	; HEIF Associations
	ReadINIStr $R0 "$PLUGINSDIR\$io_file2" "Field 13" "State"
	StrCmp $R0 "0" no_heif_association
	StrCpy $user_install_options "$user_install_options /heif"
	Goto skip_heif_association
no_heif_association:
	StrCpy $user_install_options "$user_install_options /noheif"
skip_heif_association:

	SectionIn RO

	InitPluginsDir
	SetOutPath "$pluginsdir\voidImageViewer"

	File "..\${VS_VERSION}\x64\${BUILD_CONFIG}\voidImageViewer.exe"
	WriteUninstaller "$pluginsdir\voidImageViewer\Uninstall.exe"

	${GetOptions} $CMDLINE "/install-options" $0
	IfErrors +2
	StrCpy $admin_install_options "$admin_install_options $0"

	ClearErrors
	ExecWait '"$pluginsdir\voidImageViewer\voidImageViewer.exe" /install "$INSTDIR" /install-options "$admin_install_options"' $0
	IfErrors exec_admin_error
	IntCmp $0 0 exec_admin_ok

exec_admin_error:
	MessageBox MB_OK|MB_ICONSTOP "$(MSG_ADMIN_FAIL)"
	Abort

exec_admin_ok:
	ClearErrors
	ExecWait '"$INSTDIR\voidImageViewer.exe" $user_install_options' $0
	IfErrors exec_install_options_error
	IntCmp $0 0 exec_install_options_ok

exec_install_options_error:
	MessageBox MB_OK|MB_ICONSTOP "$(MSG_OPTS_FAIL)"
	Abort

exec_install_options_ok:

SectionEnd

Section "Uninstall"

	InitPluginsDir
	SetOutPath $Temp

	CopyFiles /SILENT "$INSTDIR\voidImageViewer.exe" "$PLUGINSDIR\voidImageViewer.exe"
	ExecWait '"$PLUGINSDIR\voidImageViewer.exe" /uninstall "$INSTDIR"'
	Delete "$PLUGINSDIR\voidImageViewer.exe"

SectionEnd

Function InstallOptions

	InstallOptions::initDialog "$PLUGINSDIR\$io_file1"
	Pop $0
	!insertmacro MUI_HEADER_TEXT "$(HDR_OPTS_TITLE)" "$(HDR_OPTS_SUB)"
	InstallOptions::show
	Pop $0

FunctionEnd

Function InstallOptions2

	InstallOptions::initDialog "$PLUGINSDIR\$io_file2"
	Pop $0
	!insertmacro MUI_HEADER_TEXT "$(HDR_OPTS_TITLE)" "$(HDR_OPTS_SUB)"
	InstallOptions::show
	Pop $0

FunctionEnd
