// This file is part of Notepad5.
// See License.txt for details about distribution and modification.
#pragma once

//! Enable customize toolbar labels
// When enabled, user can change toolbar button tooltip text
// inside [Toolbar Labels] section in Notepad5.ini
#define NP2_ENABLE_CUSTOMIZE_TOOLBAR_LABELS		0

//! Enable building with Hi-DPI image resources.
// When disabled, only build with image resources at 100% scaling.
#define NP2_ENABLE_HIDPI_IMAGE_RESOURCE			1

//! Enable the .LOG feature
// When enabled and Notepad5 opens a file starts with .LOG,
// Notepad5 will append current time to the file.
// This is a hidden feature in Windows Notepad.
#define NP2_ENABLE_DOT_LOG_FEATURE				0

//! Enable localization with satellite resource DLLs.
// The release build compiles English resources into the exe and carries the
// Chinese resource DLL inside it (NP2_ENABLE_EMBED_LOCALE_DLL), so the UI
// language can be switched at runtime without extra files on disk.
#define NP2_ENABLE_APP_LOCALIZATION_DLL			1

//! Embed matepath.exe into Notepad5.exe and unpack it on first use.
// The bundled file browser then needs no matepath.exe next to Notepad5.exe.
// Overridable from the build: the folder build passes 0 and ships matepath.exe
// beside the exe instead.
#ifndef NP2_ENABLE_EMBED_MATEPATH
#define NP2_ENABLE_EMBED_MATEPATH				1
#endif

//! Embed the localized resource DLLs (locale\zh-Hans\Notepad5.dll and matepath.dll)
// into Notepad5.exe and unpack them on startup to %LOCALAPPDATA%\Notepad5\<version>\locale\zh-Hans\.
// Overridable from the build: the folder build passes 0 and reads them from
// locale\<lang>\ next to the exe.
#ifndef NP2_ENABLE_EMBED_LOCALE_DLL
#define NP2_ENABLE_EMBED_LOCALE_DLL				1
#endif
//! Folder name of the only embedded localization: Simplified Chinese.
#define NP2_EMBEDDED_LOCALE_FOLDER				L"zh-Hans"

//! UI language used when the ini has no [Settings2] UILanguage key.
// 1024 = LANG_USER_DEFAULT, i.e. follow the Windows UI language (the default).
// The per-language packages pass 1033 (English) or 2052 (Simplified Chinese) so
// that a package labelled "Chinese" really opens in Chinese on any Windows.
#ifndef NP2_DEFAULT_UILANGUAGE
#define NP2_DEFAULT_UILANGUAGE					1024
#endif
//! Enable test localization dialog layout with default UI font for target locale.
#define NP2_ENABLE_TEST_LOCALIZATION_LAYOUT		0

//! Enable localization for scheme/lexer names.
#define NP2_ENABLE_LOCALIZE_LEXER_NAME			1
//! Enable localization for scheme/lexer style names.
#define NP2_ENABLE_LOCALIZE_STYLE_NAME			1

// scintilla\include\LaTeXInput.h defined NP2_ENABLE_LATEX_LIKE_EMOJI_INPUT
