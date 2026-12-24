/******************************************************************************
*
*
* Notepad5
*
* Notepad4.cpp
*   Main application window functionality
*
* See Readme.txt for more information about this source code.
* Please send me your comments to this work.
*
* See License.txt for details about distribution and modification.
*
*                                              (c) Florian Balmer 1996-2011
*                                                  florian.balmer@gmail.com
*                                              https://www.flos-freeware.ch
*
*
******************************************************************************/

#include <windows.h>
#include <windowsx.h>
#include <shlwapi.h>
#include <shlobj.h>
#include <shellapi.h>
#include <commctrl.h>
#include <commdlg.h>
#include <uxtheme.h>
// #include <dbghelp.h>
#include <cstdio>
#include <cinttypes>
#include <cmath>
#include "SciCall.h"
#include "VectorISA.h"
#include "config.h"
#include "Helpers.h"
#include "DarkMode.h"
#include "Notepad4.h"
#include "Edit.h"
#include "Styles.h"
#include "Dialogs.h"
#include "resource.h"
#include "VimMode.h"
#include "MarkdownPreview.h"
#include "UpdateChecker.h"

//! show code folding level and state on line number margin
#define NP2_DEBUG_CODE_FOLDING		0
// style both before and after the visible text in the background
#define NP2_LEXER_IDLE_STYLING		SC_IDLESTYLING_ALL
// profile lexer performance inside Style_SetLexer()
// #define NP2_LEXER_IDLE_STYLING		SC_IDLESTYLING_NONE

/******************************************************************************
*
* Local and global Variables for Notepad4.cpp
*
*/
HWND	hwndStatus;
static HWND hwndToolbar;
static HWND hwndReBar;
static HMONITOR hCurrentMonitor = nullptr;
HWND	hwndEdit;
HWND	hwndMain;
static HMENU hmenuMain;
HTHEME hThemeMenu = nullptr;
HWND	hDlgFindReplace = nullptr;
HWND	hDlgWarnLineEnding = nullptr;
static bool bInitDone = false;
static HACCEL hAccMain;
static HACCEL hAccFindReplace;
static HICON hTrayIcon = nullptr;
static UINT uTrayIconDPI = 0;

#define TOOLBAR_COMMAND_BASE	IDT_FILE_NEW
#define DefaultToolbarButtons	L"1 2 3 4 31 18 19 0 5 6 0 7 8 9 20 0 10 11 0 12 13 14 0 15 16 0 24 0 29 28 30 0 27 22 0 17"
// NOLINTBEGIN(readability-redundant-zero-initializer)
#if NP2_ENABLE_CUSTOMIZE_TOOLBAR_LABELS
static TBBUTTON tbbMainWnd[] =
#else
static const TBBUTTON tbbMainWnd[] =
#endif
{
	{0, 	0, 					0, 				 TBSTYLE_SEP, {0}, 0, 0},
	{0, 	IDT_FILE_NEW, 		TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
	{1, 	IDT_FILE_OPEN, 		TBSTATE_ENABLED, BTNS_DROPDOWN, {0}, 0, 0},
	{2, 	IDT_FILE_BROWSE, 	TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
	{3, 	IDT_FILE_SAVE, 		TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
	{4, 	IDT_EDIT_UNDO, 		TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
	{5, 	IDT_EDIT_REDO, 		TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
	{6, 	IDT_EDIT_CUT, 		TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
	{7, 	IDT_EDIT_COPY, 		TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
	{8, 	IDT_EDIT_PASTE, 	TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
	{9, 	IDT_EDIT_FIND, 		TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
	{10, 	IDT_EDIT_REPLACE, 	TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
	{11, 	IDT_VIEW_WORDWRAP, 	TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
	{12, 	IDT_VIEW_ZOOMIN, 	TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
	{13, 	IDT_VIEW_ZOOMOUT, 	TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
	{14, 	IDT_VIEW_SCHEME, 	TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
	{15, 	IDT_VIEW_SCHEMECONFIG, 	TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
	{16, 	IDT_FILE_EXIT, 		TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
	{17, 	IDT_FILE_SAVEAS, 	TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
	{18, 	IDT_FILE_SAVECOPY, 	TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
	{19, 	IDT_EDIT_DELETE, 	TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
	{20, 	IDT_FILE_PRINT, 	TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
	{21, 	IDT_FILE_OPENFAV, 	TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
	{22, 	IDT_FILE_ADDTOFAV, 	TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
	{23, 	IDT_VIEW_TOGGLEFOLDS, 	TBSTATE_ENABLED, BTNS_DROPDOWN, {0}, 0, 0},
	{24, 	IDT_FILE_LAUNCH, 	TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
	{25, 	IDT_VIEW_ALWAYSONTOP, 	TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
	{26, 	IDT_FILE_NEWWINDOW, 	TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
	{27, 	IDT_VIEW_PREVIEW, 	TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
	{28, 	IDT_VIEW_SIDEBAR, 	TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
	{29, 	IDT_VIEW_VIM_MODE, 	TBSTATE_ENABLED, TBSTYLE_CHECK, {0}, 0, 0},
	{30, 	IDT_FILE_SAVEALL, 	TBSTATE_ENABLED, TBSTYLE_BUTTON, {0}, 0, 0},
};
// NOLINTEND(readability-redundant-zero-initializer)

WCHAR	szIniFile[MAX_PATH];
WCHAR szExeRealPath[MAX_PATH];
static bool bSaveSettings;
bool	bSaveRecentFiles;
int iMaxRecentFiles;
bool bSaveFindReplace;
// "Search in all tabs" is a setting, not search history: keep it across
// restarts together with the other Find/Replace options.
bool bFindReplaceAllTabs;
static WCHAR tchLastSaveCopyDir[MAX_PATH];
WCHAR	tchOpenWithDir[MAX_PATH];
WCHAR	tchFavoritesDir[MAX_PATH];
static WCHAR tchDefaultDir[MAX_PATH];
static WCHAR tchToolbarButtons[MAX_TOOLBAR_BUTTON_CONFIG_BUFFER_SIZE];
static LPWSTR tchToolbarBitmap = nullptr;
static TitlePathNameFormat iPathNameFormat;
bool	fWordWrapG;
int		iWordWrapMode;
int		iWordWrapIndent;
int		iWordWrapSymbols;
bool	bShowWordWrapSymbols;
bool	bWordWrapSelectSubLine;
static bool bShowUnicodeControlCharacter;
static bool bMatchBraces;
static bool bShowIndentGuides;
static bool bHighlightCurrentBlock;
bool	bHighlightCurrentSubLine;
LineHighlightMode iHighlightCurrentLine;
EditTabSettings tabSettings;
static bool bMarkLongLines;
int		iLongLinesLimitG;
int		iLongLineMode;
int		iWrapColumn = 0;
int		iZoomLevel = 100;
bool	bShowBookmarkMargin;
static bool bShowLineNumbers;
static int bMarkOccurrences;
int	iChangeHistoryMarker;
EditAutoCompletionConfig autoCompletionConfig;
int iSelectOption;
static int iLineSelectionMode;
bool bShowCodeFolding;
extern CallTipInfo callTipInfo;
static bool bViewWhiteSpace;
static bool bViewEOLs;
// restore the documents of the last run, including unsaved content
// (Settings > Other Settings). On by default: closing the window keeps unsaved
// tabs in the session and they come back on the next start, like Sublime Text.
static bool bRestoreSession = true;

// DBCS code page
int		iDefaultCodePage;
int		iDefaultCharSet;
int		iDefaultEncoding;
int		iCurrentEncoding;
static int iOriginalEncoding;
int		iSrcEncoding = CPI_NONE;
int		iWeakSrcEncoding = CPI_NONE;
bool	bSkipUnicodeDetection;
bool	bLoadANSIasUTF8;
bool	bLoadASCIIasUTF8;
bool	bLoadNFOasOEM;
bool	bNoEncodingTags;
extern int g_DOSEncoding;

#if defined(_WIN64)
bool	bLargeFileMode = false;
#endif
int		iDefaultEOLMode;
int		iCurrentEOLMode;
bool	bWarnLineEndings;
bool	bFixLineEndings;
bool	bAutoStripBlanks;
PrintHeaderOption iPrintHeader;
PrintFooterOption iPrintFooter;
int		iPrintColor;
int		iPrintZoom = 100;
RECT	pageSetupMargin;
static bool bSaveBeforeRunningTools;
bool bOpenFolderWithMatepath;
FileWatchingMode iFileWatchingMode;
int iFileWatchingOption;
bool	bResetFileWatching;
static DWORD dwFileCheckInterval;
static DWORD dwAutoReloadTimeout;
unsigned int dwUrlThreshold;
static EscFunction iEscFunction;
static bool bAlwaysOnTop;
static bool bMinimizeToTray;
static TransparentMode bTransparentMode;
static int	iEndAtLastLine;
int iFindReplaceOption;
static bool bEditLayoutRTL;
bool	bWindowLayoutRTL;
static int iRenderingTechnology;
static bool bUseInlineIME;
static int iBidirectional;
static bool bShowMenu;
static bool bShowToolbar;
static int iAutoScaleToolbar;
static bool bShowStatusbar;
static bool bInFullScreenMode;
static int iFullScreenMode;

struct WININFO {
	int x;
	int y;
	int cx;
	int cy;
	BOOL max;
};

static WININFO wi;

static int cyReBar;
static int cyReBarFrame;
// height of one toolbar row: the band cannot be made shorter than this
static int cyToolbarRow;
WindowPositionRecord positionRecord;

static LPWSTR lpFileList[32];
static int cFileList = 0;
static int cchiFileList = 0;
static LPWSTR lpFileArg = nullptr;
static LPWSTR lpSchemeArg = nullptr;
static LPWSTR lpMatchArg = nullptr;
static LPWSTR lpEncodingArg = nullptr;
MRUList mruFile;
MRUList mruFind;
MRUList mruReplace;
static BitmapCache bitmapCache;

DWORD	dwLastIOError;
WCHAR	szCurFile[MAX_PATH + 40];
EditFileVars fvCurFile;
static bool bDocumentModified = false;
static bool bReadOnlyFile = false;
bool bReadOnlyMode = false; // save call to SciCall_GetReadOnly()

// AutoSave
int iAutoSaveOption;
DWORD dwAutoSavePeriod;
static DWORD dwCurrentDocReversion = 0;
static DWORD dwLastSavedDocReversion = 0;
static bool bAutoSaveTimerSet = false;
#define MaxAutoSaveCount	6	// normal
#define AllAutoSaveCount	(MaxAutoSaveCount + 2) // suspend, shutdown
static LPWSTR autoSavePathList[AllAutoSaveCount];
static int autoSaveCount = 0;
static WCHAR szAutoSaveFolder[MAX_PATH];

// Crash recovery (P0-4): snapshots of dirty tabs plus a per process marker file
void Recover_StartSession() noexcept;
void Recover_EndSession() noexcept;
void Recover_SnapshotActive() noexcept;
void Recover_RestoreSession() noexcept;
// Session restore (P0-3): the open documents and the active tab of the last run
void Session_Save() noexcept;
void Session_Restore() noexcept;
// tab helpers used before their definition in the tab section
static bool TabActivateByPath(LPCWSTR pszPath) noexcept;
// docked panes, defined with the tab code further down
static bool bSidebarVisibleInit;
static bool bPreviewVisibleInit;
static bool bPreviewOnlyInit;
static bool bVimModeInit;
static void SidebarShow(bool bShow) noexcept;
static void PreviewShow(bool bShow, bool bPersist = true) noexcept;
static void PreviewOnlySet(bool bOnly) noexcept;
static void PreviewUpdateForDocument() noexcept;

static Sci_Line iInitialLine;
static Sci_Position iInitialColumn;
static int iInitialLexer;

static bool bLastCopyFromMe = false;
static DWORD dwLastCopyTime;
static DWORD dwClipboardSequenceNumber;

bool bFreezeAppTitle = false;
static WCHAR szTitleExcerpt[128] = L"";
static bool fKeepTitleExcerpt = false;

static HANDLE hChangeHandle = nullptr;
static bool bRunningWatch = false;
static DWORD dwChangeNotifyTime = 0;

static UINT msgTaskbarCreated = 0;

static struct WatchFileInformation {
	FILETIME	ftLastWriteTime;
	DWORD		nFileSizeHigh;
	DWORD		nFileSizeLow;
} fdCurFile;

static EditFindReplace efrData;
EditMarkAll editMarkAll;
HANDLE idleTaskTimer;

static EditSortFlag iSortOptions = EditSortFlag_Ascending;
static EditAlignMode iAlignMode	= EditAlignMode_Left;
extern int iFontQuality;
extern CaretStyle iCaretStyle;
extern bool bBlockCaretForOVRMode;
extern bool bBlockCaretOutSelection;
extern int iCaretBlinkPeriod;

bool fIsElevated = false;
static WCHAR wchWndClass[16] = WC_Notepad5;

// rarely changed statusbar items
struct CachedStatusItem {
	UINT updateMask;
	BOOL overType;

	Sci_Line iLine;
	Sci_Position iLineChar;
	Sci_Position iLineColumn;

	LPCWSTR pszLexerName;
	LPCWSTR pszEncoding;
	LPCWSTR pszEolMode;
	LPCWSTR pszOvrMode;
	WCHAR tchZoom[8];

	WCHAR tchItemFormat[128]; // IDS_STATUSITEM_FORMAT
	WCHAR tchLexerName[MAX_EDITLEXER_NAME_SIZE];
};
static CachedStatusItem cachedStatusItem;

#define UpdateStatusBarCacheLineColumn()	cachedStatusItem.updateMask |= (((1 << StatusItem_Find) - 1) | (1 << StatusItem_DocSize))
#define DisableDelayedStatusBarRedraw()		cachedStatusItem.updateMask |= (1 << StatusItem_ItemCount)

HINSTANCE	g_hInstance;
#if NP2_ENABLE_APP_LOCALIZATION_DLL
HINSTANCE	g_exeInstance;
#endif
HANDLE		g_hDefaultHeap;
HANDLE		g_hScintilla;
#if _WIN32_WINNT < _WIN32_WINNT_WIN8
DWORD		g_uWinVer;
#endif
#if _WIN32_WINNT < _WIN32_WINNT_WIN8
DWORD		kSystemLibraryLoadFlags = 0;
#endif
UINT		g_uCurrentDPI = USER_DEFAULT_SCREEN_DPI;
UINT		g_uSystemDPI = USER_DEFAULT_SCREEN_DPI;
WCHAR 		g_wchAppUserModelID[64] = L"";
static WCHAR g_wchWorkingDirectory[MAX_PATH] = L"";
#if NP2_ENABLE_APP_LOCALIZATION_DLL
static HMODULE hResDLL;
LANGID uiLanguage;
static UINT languageMenu;
#endif

//=============================================================================
//
// Flags
//
enum {
	DefaultPositionFlag_None = 0,
	DefaultPositionFlag_SystemDefault = 1,
	DefaultPositionFlag_DefaultLeft = 2,
	DefaultPositionFlag_DefaultRight = 3,
	DefaultPositionFlag_Custom = 4,
	DefaultPositionFlag_AlignLeft = 4,
	DefaultPositionFlag_AlignRight = 8,
	DefaultPositionFlag_AlignTop = 16,
	DefaultPositionFlag_AlignBottom = 32,
	DefaultPositionFlag_FullArea = 64,
	DefaultPositionFlag_Margin = 128,
};

enum NotepadReplacementAction {
	NotepadReplacementAction_None,
	NotepadReplacementAction_Default,
	NotepadReplacementAction_PrintDialog,
	NotepadReplacementAction_PrintDefault,
};

enum RelaunchElevatedFlag {
	RelaunchElevatedFlag_None = 0,
	RelaunchElevatedFlag_Startup,
	RelaunchElevatedFlag_Manual,
};

static NotepadReplacementAction notepadAction = NotepadReplacementAction_None;
static bool	flagNoReuseWindow		= false;
static bool	flagReuseWindow			= false;
static bool bSingleFileInstance		= true;
static bool bReuseWindow			= false;
// open files launched from Explorer/command line as a new tab in the running window
static bool bOpenInNewTab			= true;
// double click on the empty part of the tab bar opens a blank document
static bool bTabBarDoubleClickNew	= true;
// remember caret and scroll position of every tab across switches
static bool bRememberCaretPos		= true;
static bool bStickyWindowPosition	= false;
static int flagReadOnlyMode			= ReadOnlyMode_None;
static TripleBoolean flagMultiFileArg = TripleBoolean_NotSet;
static bool	flagSingleFileInstance	= true;
static bool	flagStartAsTrayIcon		= false;
static TripleBoolean flagAlwaysOnTop= TripleBoolean_NotSet;
static bool	flagRelativeFileMRU		= false;
static bool	flagPortableMyDocs		= false;
bool		flagNoFadeHidden		= false;
static int	iOpacityLevel			= 75;
int			iFindReplaceOpacityLevel= 75;
bool		flagSimpleIndentGuides	= false;
bool 		fNoHTMLGuess			= false;
bool 		fNoCGIGuess				= false;
bool 		fNoAutoDetection		= false;
bool		fNoFileVariables		= false;
static bool	flagPosParam			= false;
static int	flagDefaultPos			= DefaultPositionFlag_None;
static bool	flagNewFromClipboard	= false;
static bool	flagPasteBoard			= false;
static int	flagSetEncoding			= 0;
static int	flagSetEOLMode			= 0;
static unsigned	flagJumpTo			= FALSE;
static MatchTextFlag flagMatchText	= MatchTextFlag_None;
static TripleBoolean flagChangeNotify = TripleBoolean_NotSet;
static bool	flagLexerSpecified		= false;
static bool	flagQuietCreate			= false;
TripleBoolean flagUseSystemMRU		= TripleBoolean_NotSet;
static RelaunchElevatedFlag flagRelaunchElevated = RelaunchElevatedFlag_None;
static bool	flagDisplayHelp			= false;

static inline bool IsDocumentModified() noexcept {
	return bDocumentModified || iCurrentEncoding != iOriginalEncoding;
}

static inline bool IsTopMost() noexcept {
	return (bAlwaysOnTop || flagAlwaysOnTop == TripleBoolean_True) && flagAlwaysOnTop != TripleBoolean_False;
}

// temporary fix for https://github.com/zufuliu/notepad4/issues/77: force InvalidateStyleRedraw().
static inline void InvalidateStyleRedraw() noexcept {
	SciCall_SetCaretLineVisibleAlways(true);
}

//=============================================================================
//
// WinMain()
//
//
static void CleanUpResources(bool initialized) noexcept {
	NP2HeapFree(tchToolbarBitmap);
	NP2HeapFree(lpSchemeArg);
	NP2HeapFree(lpEncodingArg);
	NP2HeapFree(efrData.wszFind);
	NP2HeapFree(efrData.wszReplace);
	NP2HeapFree(efrData.szFind);
	NP2HeapFree(efrData.szReplace);

	Encoding_ReleaseResources();
	Style_ReleaseResources();
	Edit_ReleaseResources();
	Scintilla_ReleaseResources();
	DarkMode_Cleanup();

	if (hThemeMenu) {
		CloseThemeData(hThemeMenu);
	}
	if (hTrayIcon) {
		DestroyIcon(hTrayIcon);
	}
	if (initialized) {
		UnregisterClass(wchWndClass, g_hInstance);
	}
#if NP2_ENABLE_APP_LOCALIZATION_DLL
	if (hResDLL) {
		FreeLibrary(hResDLL);
	}
#endif
	OleUninitialize();
}

static void DispatchMessageMain(MSG *msg) noexcept {
	if (hDlgFindReplace != nullptr && (msg->hwnd == hDlgFindReplace || IsChild(hDlgFindReplace, msg->hwnd))) {
		if (TranslateAccelerator(hDlgFindReplace, hAccFindReplace, msg) || IsDialogMessage(hDlgFindReplace, msg)) {
			return;
		}
	}

	if (!TranslateAccelerator(hwndMain, hAccMain, msg)) {
		TranslateMessage(msg);
		DispatchMessage(msg);
	}
}

BOOL WINAPI ConsoleHandlerRoutine(DWORD dwCtrlType) noexcept {
	if (dwCtrlType == CTRL_C_EVENT) {
		SendWMCommand(hwndMain, IDM_FILE_EXIT);
		return TRUE;
	}
	return FALSE;
}

static LPTOP_LEVEL_EXCEPTION_FILTER lpTopLevelExceptionFilter = nullptr;
static SRWLOCK srwTopLevelHandlerLock = SRWLOCK_INIT;
static LONG WINAPI TopLevelHandler(EXCEPTION_POINTERS *ep) {
	// printf("unhandled exception: 0x%08X\n", static_cast<unsigned>(ep->ExceptionRecord->ExceptionCode));
	AcquireSRWLockExclusive(&srwTopLevelHandlerLock);
	AutoSave_DoWork(FileSaveFlag_SaveAs);
#if 0
	using MiniDumpWriteDumpSig = BOOL (WINAPI *)(HANDLE hProcess, DWORD ProcessId, HANDLE hFile, MINIDUMP_TYPE DumpType,
	LPVOID ExceptionParam, LPVOID UserStreamParam, LPVOID CallbackParam) noexcept;
	if (HMODULE hDLL = LoadLibraryExW(L"dbghelp.dll", nullptr, kSystemLibraryLoadFlags)) {
		if (auto fnMiniDumpWriteDump = DLLFunction<MiniDumpWriteDumpSig>(hDLL, "MiniDumpWriteDump")) {
			WCHAR tchPath[64];
			const UINT pid = GetCurrentProcessId();
			const UINT tid = GetCurrentThreadId();
			wsprintf(tchPath, L"%s %u %u.dmp", WC_Notepad5, pid, tid);
			HANDLE hFile = CreateFile(tchPath, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
				nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
			if (hFile != INVALID_HANDLE_VALUE) {
				MINIDUMP_EXCEPTION_INFORMATION dumpInfo;
				dumpInfo.ThreadId = tid;
				dumpInfo.ExceptionPointers = ep;
				dumpInfo.ClientPointers = FALSE;
				fnMiniDumpWriteDump(GetCurrentProcess(), pid, hFile, MiniDumpNormal, &dumpInfo, nullptr, nullptr);
				CloseHandle(hFile);
			}
		}
	}
#endif
	ReleaseSRWLockExclusive(&srwTopLevelHandlerLock);
	return lpTopLevelExceptionFilter(ep);// C++ runtime unhandled exception filter
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPWSTR lpCmdLine, int nShowCmd) {
	UNREFERENCED_PARAMETER(hPrevInstance);
	UNREFERENCED_PARAMETER(lpCmdLine);
	// HANDLE startEvent = OpenEventW(EVENT_MODIFY_STATE, TRUE, L"startup-time-event");
	// SetEvent(startEvent);
	// CloseHandle(startEvent);
	// RestrictDLLPath() from SciTEWin.cxx, only load system or full path DLL
#if _WIN32_WINNT >= _WIN32_WINNT_WIN8
	SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);
#else
	using SetDefaultDllDirectoriesSig = BOOL (WINAPI *)(DWORD DirectoryFlags) noexcept;
	if (auto fnSetDefaultDllDirectories = DLLFunctionEx<SetDefaultDllDirectoriesSig>(L"kernel32.dll", "SetDefaultDllDirectories")) {
		kSystemLibraryLoadFlags = LOAD_LIBRARY_SEARCH_SYSTEM32;
		fnSetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);
	} else {
		SetDllDirectory(L""); // remove current directory from the DLL search path
	}
#endif

#if 0 // used for Clang UBSan or printing debug message on console.
	if (AttachConsole(ATTACH_PARENT_PROCESS)) {
		SetConsoleCtrlHandler(ConsoleHandlerRoutine, TRUE);
		freopen("CONOUT$", "w", stdout);
		freopen("CONOUT$", "w", stderr);
		fprintf(stdout, "\n%s:%d %s\n", __FILE__, __LINE__, __FUNCTION__);
	}
#endif
#if 0 && defined(__clang__)
	SetEnvironmentVariable(L"UBSAN_OPTIONS", L"log_path=" WC_Notepad5 L"-UBSan.log");
#endif

	// Set global variable g_hInstance
	g_hInstance = hInstance;
#if NP2_ENABLE_APP_LOCALIZATION_DLL
	g_exeInstance = hInstance;
#endif
	// Set the Windows version global variable
	OSVERSIONINFOW version;
	version.dwOSVersionInfoSize = sizeof(version);
	version.dwMajorVersion = 0;
	version.dwMinorVersion = 0;
	version.dwBuildNumber = 0;
	NP2_COMPILER_WARNING_PUSH
	NP2_IGNORE_WARNING_DEPRECATED_DECLARATIONS
	GetVersionEx(&version);
	NP2_COMPILER_WARNING_POP
#if _WIN32_WINNT < _WIN32_WINNT_WIN8
	g_uWinVer = (version.dwMajorVersion << 8) | version.dwMinorVersion;
#endif

	g_hDefaultHeap = GetProcessHeap();
	SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX);
	lpTopLevelExceptionFilter = SetUnhandledExceptionFilter(TopLevelHandler);

	// Don't keep working directory locked
	WCHAR wchWorkingDirectory[MAX_PATH];
	GetCurrentDirectory(COUNTOF(g_wchWorkingDirectory), g_wchWorkingDirectory);
	GetModuleFileName(nullptr, wchWorkingDirectory, COUNTOF(wchWorkingDirectory));
	// inline GetProgramRealPath()
	lstrcpy(szExeRealPath, wchWorkingDirectory);
	if (PathIsSymbolicLink(wchWorkingDirectory)) {
		PathGetRealPath(nullptr, szExeRealPath, szExeRealPath);
	}
	PathRemoveFileSpec(wchWorkingDirectory);
	SetCurrentDirectory(wchWorkingDirectory);

	// Check if running with elevated privileges
	fIsElevated = IsElevated();

	// Default Encodings (may already be used for command line parsing)
	Encoding_InitDefaults();

	// Command Line, Ini File and Flags
	ParseCommandLine();
	FindIniFile();
	LoadFlags();

	// Unpack the embedded Chinese resources before the loader looks for them.
#if NP2_ENABLE_EMBED_LOCALE_DLL
	ExtractEmbeddedLocaleDLLs();
#endif

	// set AppUserModelID
	PrivateSetCurrentProcessExplicitAppUserModelID(g_wchAppUserModelID);

	// Command Line Help Dialog
	if (flagDisplayHelp) {
#if NP2_ENABLE_APP_LOCALIZATION_DLL
		hResDLL = LoadLocalizedResourceDLL(uiLanguage, WC_Notepad5 L".dll");
		if (hResDLL) {
			g_hInstance = hResDLL;
		}
#endif
		DisplayCmdLineHelp(nullptr);
#if NP2_ENABLE_APP_LOCALIZATION_DLL
		if (hResDLL) {
			FreeLibrary(hResDLL);
		}
#endif
		return 0;
	}

	// Adapt window class name
	if (fIsElevated) {
		lstrcat(wchWndClass, L"U");
	}
	if (flagPasteBoard) {
		lstrcat(wchWndClass, L"B");
	}

	// Relaunch with elevated privileges
	if (RelaunchElevated()) {
		return 0;
	}

	// Try to run multiple instances
	if (RelaunchMultiInst()) {
		return 0;
	}

	// Try to activate another window
	if (ActivatePrevInst()) {
		return 0;
	}

	// Init OLE and Common Controls
	OleInitialize(nullptr);

	INITCOMMONCONTROLSEX icex;
	icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
	icex.dwICC	= ICC_WIN95_CLASSES | ICC_COOL_CLASSES | ICC_BAR_CLASSES | ICC_USEREX_CLASSES;
	InitCommonControlsEx(&icex);

	msgTaskbarCreated = RegisterWindowMessage(L"TaskbarCreated");

#if NP2_ENABLE_APP_LOCALIZATION_DLL
	hResDLL = LoadLocalizedResourceDLL(uiLanguage, WC_Notepad5 L".dll");
	if (hResDLL) {
		g_hInstance = hInstance = hResDLL;
	}
#endif

	// we need DPI-related functions before create Scintilla window.
#if _WIN32_WINNT >= _WIN32_WINNT_WIN10
	g_uSystemDPI = GetDpiForSystem();
#else
	Scintilla_LoadDpiForWindow();
#endif
	Scintilla_RegisterClasses(hInstance);

	DarkMode_Init(version);
	// Load Settings
	LoadSettings();
	if (DarkMode_IsActive()) {
		DarkMode_SetAppDarkMode(TRUE);
	}

	if (!InitApplication(hInstance)) {
		CleanUpResources(false);
		return FALSE;
	}

	// create the timer first, to make flagMatchText working.
	HANDLE timer = idleTaskTimer = WaitableTimer_Create();
	QueryPerformanceFrequency(&editMarkAll.watch.freq);
	InitInstance(hInstance, nShowCmd);
	hAccMain = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDR_MAINWND));
	hAccFindReplace = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDR_ACCFINDREPLACE));
	MSG msg;

	while (true) {
		if (editMarkAll.pending) {
			while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
				DispatchMessageMain(&msg);
			}
			if (editMarkAll.pending) {
				editMarkAll.Continue(timer);
			}
		}
		if (GetMessage(&msg, nullptr, 0, 0)) {
			DispatchMessageMain(&msg);
		} else {
			break;
		}
	}

	WaitableTimer_Destroy(timer);
	CleanUpResources(true);
	return static_cast<int>(msg.wParam);
}

//=============================================================================
//
// InitApplication()
//
//
BOOL InitApplication(HINSTANCE hInstance) noexcept {
	WNDCLASSEX wc;
	wc.cbSize        = sizeof(WNDCLASSEX);
	wc.style		 = CS_BYTEALIGNWINDOW | CS_DBLCLKS;
	wc.lpfnWndProc	 = MainWndProc;
	wc.cbClsExtra	 = 0;
	wc.cbWndExtra	 = 0;
	wc.hInstance	 = hInstance;
	wc.hIcon		 = LoadIcon(hInstance, MAKEINTRESOURCE(IDR_MAINWND));
	wc.hCursor		 = LoadCursor(nullptr, IDC_ARROW);
	wc.hbrBackground = DarkMode_GetBackgroundBrush();
	wc.lpszMenuName	 = MAKEINTRESOURCE(IDR_MAINWND);
	wc.lpszClassName = wchWndClass;
	wc.hIconSm       = nullptr;

	return RegisterClassEx(&wc);
}

NP2_noinline
static void HandleMatchText(MatchTextFlag flag, LPCWSTR lpszText, BOOL jumpTo) noexcept {
	if (StrNotEmpty(lpszText) && SciCall_GetLength()) {
		efrData.wszFind = HeapStrDupW(lpszText);
		efrData.status |= FindReplaceStatus_HasFindText | FindReplaceStatus_FindUpdated | FindReplaceStatus_ReplaceUpdated;

		if (flag & MatchTextFlag_Regex) {
			efrData.fuFlags |= (iFindReplaceOption & FindReplaceOption_UseCxxRegex) ? (SCFIND_REGEXP | SCFIND_CXX11REGEX) : (SCFIND_REGEXP | SCFIND_POSIX);
		} else {
			efrData.fuFlags &= SCFIND_REGEXP - 1; // clear all regex flags
			if (flag & MatchTextFlag_TransformBS) {
				efrData.option |= FindReplaceOption_TransformBackslash;
			}
		}

		if (flag & MatchTextFlag_FindUp) {
			if (!jumpTo) {
				SciCall_DocumentEnd();
			}
			EditFindPrev(efrData, false);
		} else {
			if (!jumpTo) {
				SciCall_DocumentStart();
			}
			EditFindNext(efrData, false);
		}
		EditEnsureSelectionVisible();
	}
}

//=============================================================================
//
// InitInstance()
//
//
void InitInstance(HINSTANCE hInstance, int nCmdShow) {
#if 0
	StopWatch watch;
	watch.Start();
#endif
	const bool defaultPos = (wi.x == CW_USEDEFAULT || wi.y == CW_USEDEFAULT || wi.cx == CW_USEDEFAULT || wi.cy == CW_USEDEFAULT);
	RECT rc = { wi.x, wi.y, (defaultPos ? CW_USEDEFAULT : (wi.x + wi.cx)), (defaultPos ? CW_USEDEFAULT : (wi.y + wi.cy)) };

	if (flagDefaultPos == DefaultPositionFlag_SystemDefault) {
		wi.x = wi.y = wi.cx = wi.cy = CW_USEDEFAULT;
		wi.max = 0;
	} else if (flagDefaultPos >= DefaultPositionFlag_Custom) {
		SystemParametersInfo(SPI_GETWORKAREA, 0, &rc, 0);
		const int width = rc.right - rc.left;
		const int height = rc.bottom - rc.top;
		if (flagDefaultPos & DefaultPositionFlag_AlignRight) {
			wi.x = width / 2;
		} else {
			wi.x = rc.left;
		}
		wi.cx = width;
		if (flagDefaultPos & (DefaultPositionFlag_AlignLeft | DefaultPositionFlag_AlignRight)) {
			wi.cx = width / 2;
		}
		if (flagDefaultPos & DefaultPositionFlag_AlignBottom) {
			wi.y = height / 2;
		} else {
			wi.y = rc.top;
		}
		wi.cy = height;
		if (flagDefaultPos & (DefaultPositionFlag_AlignTop | DefaultPositionFlag_AlignBottom)) {
			wi.cy = height / 2;
		}
		if (flagDefaultPos & DefaultPositionFlag_FullArea) {
			wi.x = rc.left;
			wi.y = rc.top;
			wi.cx = width;
			wi.cy = height;
		}
		if (flagDefaultPos & DefaultPositionFlag_Margin) {
			wi.x += (flagDefaultPos & DefaultPositionFlag_AlignRight) ? 4 : 8;
			wi.cx -= (flagDefaultPos & (DefaultPositionFlag_AlignLeft | DefaultPositionFlag_AlignRight)) ? 12 : 16;
			wi.y += (flagDefaultPos & DefaultPositionFlag_AlignBottom) ? 4 : 8;
			wi.cy -= (flagDefaultPos & (DefaultPositionFlag_AlignTop | DefaultPositionFlag_AlignBottom)) ? 12 : 16;
		}
	} else if (flagDefaultPos == DefaultPositionFlag_DefaultLeft || flagDefaultPos == DefaultPositionFlag_DefaultRight || defaultPos) {
		// default window position
		SystemParametersInfo(SPI_GETWORKAREA, 0, &rc, 0);
		wi.y = rc.top + 16;
		wi.cy = rc.bottom - rc.top - 32;
		wi.cx = min<int>(rc.right - rc.left - 32, wi.cy);
		wi.x = (flagDefaultPos == DefaultPositionFlag_DefaultLeft) ? rc.left + 16 : rc.right - wi.cx - 16;
	} else {
		// fit window into working area of current monitor
		HMONITOR hMonitor = MonitorFromRect(&rc, MONITOR_DEFAULTTONEAREST);
		MONITORINFO mi;
		mi.cbSize = sizeof(mi);
		GetMonitorInfo(hMonitor, &mi);

		wi.x += (mi.rcWork.left - mi.rcMonitor.left);
		wi.y += (mi.rcWork.top - mi.rcMonitor.top);
		if (wi.x < mi.rcWork.left) {
			wi.x = mi.rcWork.left;
		}
		if (wi.y < mi.rcWork.top) {
			wi.y = mi.rcWork.top;
		}
		if (wi.x + wi.cx > mi.rcWork.right) {
			wi.x -= (wi.x + wi.cx - mi.rcWork.right);
			if (wi.x < mi.rcWork.left) {
				wi.x = mi.rcWork.left;
			}
			if (wi.x + wi.cx > mi.rcWork.right) {
				wi.cx = mi.rcWork.right - wi.x;
			}
		}
		if (wi.y + wi.cy > mi.rcWork.bottom) {
			wi.y -= (wi.y + wi.cy - mi.rcWork.bottom);
			if (wi.y < mi.rcWork.top) {
				wi.y = mi.rcWork.top;
			}
			if (wi.y + wi.cy > mi.rcWork.bottom) {
				wi.cy = mi.rcWork.bottom - wi.y;
			}
		}
		SetRect(&rc, wi.x, wi.y, wi.x + wi.cx, wi.y + wi.cy);
		RECT rc2;
		if (!IntersectRect(&rc2, &rc, &mi.rcWork)) {
			wi.y = mi.rcWork.top + 16;
			wi.cy = mi.rcWork.bottom - mi.rcWork.top - 32;
			wi.cx = min<int>(mi.rcWork.right - mi.rcWork.left - 32, wi.cy);
			wi.x = mi.rcWork.right - wi.cx - 16;
		}
	}

	HWND hwnd = CreateWindowEx(
				   WS_EX_ACCEPTFILES,
				   wchWndClass,
				   WC_Notepad5,
				   WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
				   wi.x,
				   wi.y,
				   wi.cx,
				   wi.cy,
				   nullptr,
				   nullptr,
				   hInstance,
				   nullptr);
	if (IsTopMost()) {
		SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
	}
	if (bTransparentMode == TransparentMode_Always) {
		SetWindowTransparentMode(hwnd, true, iOpacityLevel);
	}
	if (!bShowMenu) {
		SetMenu(hwnd, nullptr);
	}
	if (!flagStartAsTrayIcon) {
		ShowWindow(hwnd, wi.max ? SW_SHOWMAXIMIZED : nCmdShow);
	} else {
		ShowWindow(hwnd, SW_HIDE); // trick ShowWindow()
		ShowNotifyIcon(hwnd, true);
	}

	// Source Encoding
	if (lpEncodingArg) {
		iSrcEncoding = Encoding_Match(lpEncodingArg);
	}

	UpdateStatusBarCache(StatusItem_OvrMode);
	UpdateStatusBarCache(StatusItem_Zoom);
	bool bOpened = false;
	bool bFileLoadCalled = false;
	// Pathname parameter
	if (lpFileArg /*&& !flagNewFromClipboard*/) {
		// paint main window to avoid blank window while loading large file
		UpdateWindow(hwnd);

		// Open from Directory
		if (PathIsDirectory(lpFileArg)) {
			WCHAR tchFile[MAX_PATH];
			if (OpenFileDlg(tchFile, COUNTOF(tchFile), lpFileArg)) {
				bOpened = FileLoad(FileLoadFlag_Default, tchFile);
				bFileLoadCalled = true;
			}
		} else {
			bOpened = FileLoad(FileLoadFlag_Default, lpFileArg);
			bFileLoadCalled = bOpened;
		}
		NP2HeapFree(lpFileArg);

		if (bOpened) {
			if (flagJumpTo) { // Jump to position
				EditJumpTo(iInitialLine, iInitialColumn, flagJumpTo - TRUE);
			}
			if (flagChangeNotify != TripleBoolean_NotSet) {
				iFileWatchingMode = (flagChangeNotify == TripleBoolean_False) ? FileWatchingMode_None : FileWatchingMode_AutoReload;
				bResetFileWatching = true;
				InstallFileWatching(false);
			}
		}
	} else {
		if (iSrcEncoding >= CPI_FIRST) {
			iCurrentEncoding = iSrcEncoding;
			iOriginalEncoding = iSrcEncoding;
			SciCall_SetCodePage((iSrcEncoding == CPI_DEFAULT) ? iDefaultCodePage : SC_CP_UTF8);
		}
	}

	if (!bFileLoadCalled) {
		bOpened = FileLoad(static_cast<FileLoadFlag>(FileLoadFlag_DontSave | FileLoadFlag_New), L"");
	}
	if (!bOpened) {
		UpdateStatusBarCache(StatusItem_Encoding);
		UpdateStatusBarCache(StatusItem_EolMode);
		UpdateStatusBarCacheLineColumn();
	}

	// reset
	iSrcEncoding = CPI_NONE;
	flagQuietCreate = false;
	fKeepTitleExcerpt = false;

	// Check for /c [if no file is specified] -- even if a file is specified
	if (flagNewFromClipboard) {
		if (SciCall_CanPaste()) {
			const bool back = autoCompletionConfig.bIndentText;
			autoCompletionConfig.bIndentText = false;
			SciCall_DocumentEnd();
			SciCall_BeginUndoAction();
			if (SciCall_GetLength() != 0) {
				SciCall_NewLine();
			}
			SciCall_Paste(false);
			SciCall_NewLine();
			SciCall_EndUndoAction();
			autoCompletionConfig.bIndentText = back;
			if (flagJumpTo) {
				EditJumpTo(iInitialLine, iInitialColumn, flagJumpTo - TRUE);
			} else {
				EditEnsureSelectionVisible();
			}
		}
	}

	// Encoding
	if (0 != flagSetEncoding) {
		SendWMCommand(hwnd, IDM_ENCODING_ANSI - 1 + flagSetEncoding);
		flagSetEncoding = 0;
	}

	// EOL mode
	if (0 != flagSetEOLMode) {
		SendWMCommand(hwnd, IDM_LINEENDINGS_CRLF - 1 + flagSetEOLMode);
		flagSetEOLMode = 0;
	}

	// Match Text
	if (lpMatchArg) {
		HandleMatchText(flagMatchText, lpMatchArg, flagJumpTo);
		NP2HeapFree(lpMatchArg);
	}

	// Check for Paste Board option -- after loading files
	if (flagPasteBoard) {
		bLastCopyFromMe = true;
		AddClipboardFormatListener(hwnd);
		UpdateWindowTitle();
		bLastCopyFromMe = false;
		dwLastCopyTime = 0;
		dwClipboardSequenceNumber = GetClipboardSequenceNumber();
		SetTimer(hwnd, ID_PASTEBOARDTIMER, 100, PasteBoardTimer);
	}

	// check if a lexer was specified from the command line
	if (flagLexerSpecified) {
		flagLexerSpecified = false;
		if (lpSchemeArg) {
			Style_SetLexerFromName(szCurFile, lpSchemeArg);
			NP2HeapFree(lpSchemeArg);
			lpSchemeArg = nullptr;
		} else {
			Style_SetLexerFromID(iInitialLexer);
		}
	}

	// If start as tray icon, set current filename as tooltip
	if (flagStartAsTrayIcon) {
		SetNotifyIconTitle(hwnd);
	} else if (bInFullScreenMode) {
		ToggleFullScreenMode();
	}

	// bring back the docked panes and the documents of the last session before
	// the crash recovery prompt gets a chance to add tabs of its own
	if (bSidebarVisibleInit) {
		SidebarShow(true);
	}
	if (bPreviewVisibleInit) {
		PreviewShow(true);
		// the pane only belongs to Markdown documents: a session restored on a
		// script keeps it out of the way instead of greeting with a wall of source
		PreviewUpdateForDocument();
		if (bPreviewOnlyInit) {
			PreviewOnlySet(true);
		}
	}
	Session_Restore();
	// offer the snapshots left behind by an unclean exit, then start the session
	// marker that makes the next unclean exit detectable
	Recover_RestoreSession();
	Recover_StartSession();

	bInitDone = true;
	if (SciCall_GetLength() == 0) {
		UpdateToolbar();
		UpdateStatusbar();
	}
	if (notepadAction > NotepadReplacementAction_Default) {
		PostMessage(hwnd, WM_COMMAND, MAKEWPARAM(IDM_FILE_PRINT, 1), notepadAction);
	}

#if 0
	watch.Stop();
	watch.ShowLog("InitInstance() time");
#endif
}

static inline void NP2MinimizeWind(HWND hwnd) noexcept {
	MinimizeWndToTray(hwnd);
	ShowNotifyIcon(hwnd, true);
	SetNotifyIconTitle(hwnd);
}

static inline void NP2RestoreWind(HWND hwnd) noexcept {
	ShowNotifyIcon(hwnd, false);
	RestoreWndFromTray(hwnd);
	if (flagJumpTo) {
		// scroll caret to view for `Notepad5.exe /i /g -1`
		EditEnsureSelectionVisible();
	}
	ShowOwnedPopups(hwnd, TRUE);
}

static bool TabsSaveAll(bool bAsk) noexcept;
static bool TabsAnyModified() noexcept;

static inline void ExitApplication(HWND hwnd) {
	// with "restore last session" on, closing the window does not prompt to save
	// every modified tab: Session_Save() in WM_DESTROY keeps their content and
	// the next start brings them back, like Sublime Text
	if (bRestoreSession) {
		DestroyWindow(hwnd);
		return;
	}
	// TabsSaveAll() already prompts to save every modified tab, including the
	// active one. Calling FileSave(FileSaveFlag_Ask) again here makes the
	// active document prompt twice (e.g. answering No leaves it modified).
	if (TabsSaveAll(true)) {
		DestroyWindow(hwnd);
	}
}

void MsgDropFiles(HWND hwnd, UINT umsg, WPARAM wParam) {
	UNREFERENCED_PARAMETER(umsg);
	HDROP hDrop = AsPointer<HDROP>(wParam);
	// fix drag & drop file from 32-bit app to 64-bit Notepad5 prior Win 10
#if defined(_WIN64) && (_WIN32_WINNT < _WIN32_WINNT_WIN10)
	if (umsg == WM_DROPFILES && !bReadOnlyMode) {
		POINT pt;
		if (DragQueryPoint(hDrop, &pt)) { // client area
			RECT rc;
			ClientToScreen(hwnd, &pt);
			GetWindowRect(hwndEdit, &rc);
			if (PtInRect(&rc, pt)) { // already processed APPM_DROPFILES
				DragFinish(hDrop);
				return;
			}
		}
	}
#endif
	// every dropped file is loaded, each into its own tab: FileLoad() asks
	// TabPrepareForLoad() for a fresh tab once the current one is taken
	const UINT cFiles = DragQueryFile(hDrop, UINT_MAX, nullptr, 0);
	if (cFiles == 0) {
		DragFinish(hDrop);
		return;
	}
	// Reset Change Notify
	//bPendingChangeNotify = false;
	if (IsIconic(hwnd)) {
		ShowWindow(hwnd, SW_RESTORE);
	}
	//SetForegroundWindow(hwnd);

	WCHAR szBuf[MAX_PATH + 40];
	for (UINT i = 0; i < cFiles; i++) {
		// refuse a path the editor cannot hold instead of truncating it
		const UINT cchFile = DragQueryFile(hDrop, i, nullptr, 0);
		if (cchFile == 0 || cchFile >= COUNTOF(szBuf)) {
			continue;
		}
		if (DragQueryFile(hDrop, i, szBuf, COUNTOF(szBuf)) == 0) {
			continue;
		}
		LPCWSTR path = szBuf;
		// Visual Studio: {UUID}|Solution\Project.[xx]proj|path
		LPCWSTR t = StrRChrW(path, nullptr, L'|');
		if (t) {
			path = t + 1;
		}
		if (PathIsDirectory(path)) {
			// a folder cannot be opened as a document: ask for a file inside
			// it, but only when it is the single item dropped
			WCHAR tchFile[MAX_PATH];
			if (cFiles == 1 && OpenFileDlg(tchFile, COUNTOF(tchFile), path)) {
				FileLoad(FileLoadFlag_Default, tchFile);
			}
		} else {
			FileLoad(FileLoadFlag_Default, path);
		}
	}
	DragFinish(hDrop);
}

#if NP2_ENABLE_DOT_LOG_FEATURE
static inline bool IsFileStartsWithDotLog() noexcept {
	char tch[5] = "";
	const Sci_Position len = SciCall_GetText(COUNTOF(tch) - 1, tch);
	// upper case
	return len == 4 && StrEqualEx(tch, ".LOG");
}
#endif

static void SaveAllSettings(bool destroy) noexcept {
	SaveSettings(false);
	mruFile.MergeSave(bSaveRecentFiles, destroy);
	mruFind.MergeSave(bSaveFindReplace, destroy);
	mruReplace.MergeSave(bSaveFindReplace, destroy);
}

static void TabDrawItem(const DRAWITEMSTRUCT *dis) noexcept;
static void PreviewRender() noexcept;
static void PreviewSetupStyles() noexcept;
static void PreviewUpdateForDocument() noexcept;
static HWND PreviewFocusTarget() noexcept;
static void SidebarApplyTheme() noexcept;
static void SidebarRefresh() noexcept;
static int cyTabStrip;
static int cxTabItem;

//=============================================================================
//
// MainWndProc()
//
// Messages are distributed to the MsgXXX-handlers
//
//
LRESULT CALLBACK MainWndProc(HWND hwnd, UINT umsg, WPARAM wParam, LPARAM lParam) {
	static bool bShutdownOK;

	switch (umsg) {
	// Quickly handle painting and sizing messages, found in ScintillaWin.cxx
	// Cool idea, don't know if this has any effect... ;-)
	case WM_MOVE:
	case WM_MOUSEACTIVATE:
	case WM_NCHITTEST:
	case WM_NCCALCSIZE:
	case WM_PAINT:
	case WM_ERASEBKGND:
	case WM_NCMOUSEMOVE:
	case WM_NCLBUTTONDOWN:
	case WM_WINDOWPOSCHANGING:
		return DefWindowProc(hwnd, umsg, wParam, lParam);

	case WM_NCACTIVATE:
	case WM_NCPAINT: {
		const LRESULT result = DefWindowProc(hwnd, umsg, wParam, lParam);
		DarkMode_DrawUAHMenuNCBottomLine(hwnd);
		return result;
	}

	case WM_WINDOWPOSCHANGED: {
		HMONITOR monitor = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
		if (monitor != hCurrentMonitor) {
			hCurrentMonitor = monitor;
			// Direct2D: render Scintilla window with parameters for current monitor
			SendMessage(hwndEdit, WM_SETTINGCHANGE, 0, 0);
			Style_SetLexer(pLexCurrent, false); // override base elements
		}
		return DefWindowProc(hwnd, umsg, wParam, lParam);
	}

	case WM_CREATE:
		return MsgCreate(hwnd, wParam, lParam);

	case WM_DESTROY:
	case WM_ENDSESSION:
		if (!bShutdownOK) {
			editMarkAll.Stop();
			AutoSave_Stop(TRUE);
			// a normal exit drops the crash recovery marker and the snapshots
			Recover_EndSession();
			// remember the open documents before the tabs go away
			Session_Save();
			// Terminate file watching
			InstallFileWatching(true);

			// Terminate clipboard watching
			if (flagPasteBoard) {
				KillTimer(hwnd, ID_PASTEBOARDTIMER);
				RemoveClipboardFormatListener(hwnd);
			}

			// Destroy find / replace dialog
			if (hDlgFindReplace != nullptr) {
				DestroyWindow(hDlgFindReplace);
			}

			// call SaveSettings() when hwndToolbar is still valid
			SaveAllSettings(true);
			bitmapCache.Empty();

			// Remove tray icon if necessary
			ShowNotifyIcon(hwnd, false);

			bShutdownOK = true;
		}
		if (umsg == WM_DESTROY) {
			PostQuitMessage(0);
		}
		break;

	case WM_CLOSE:
		if (bMinimizeToTray) {
			NP2MinimizeWind(hwnd);
		} else {
			ExitApplication(hwnd);
		}
		break;

	case WM_QUERYENDSESSION:
		// we only have 5 seconds to save current file
		if (iAutoSaveOption & AutoSaveOption_Shutdown) {
			AutoSave_DoWork(FileSaveFlag_SaveCopy);
		}
		// the session written on shutdown keeps every tab, unsaved content included
		if (bRestoreSession) {
			return TRUE;
		}
		if (FileSave(static_cast<FileSaveFlag>(FileSaveFlag_Ask | FileSaveFlag_EndSession))) {
			return TRUE;
		}
		return FALSE;

	case WM_POWERBROADCAST:
		if (wParam == PBT_APMSUSPEND) {
			// we only have 2 seconds to save current file
			if (iAutoSaveOption & AutoSaveOption_Suspend) {
				AutoSave_DoWork(FileSaveFlag_SaveCopy);
			}
		}
		break;

	case WM_THEMECHANGED:
		// Reinitialize theme-dependent values and resize windows
		MsgThemeChanged(hwnd, wParam, lParam);
		break;

	case WM_DPICHANGED:
		MsgDPIChanged(hwnd, wParam, lParam);
		break;

	case WM_SETTINGCHANGE:
		bitmapCache.Invalidate();
		DarkMode_HandleSettingChange(hwnd, lParam);
		SendMessage(hwndEdit, WM_SETTINGCHANGE, wParam, lParam);
		Style_SetLexer(pLexCurrent, false); // override base elements
		// the system font or theme may have changed: the panes build their own
		// style tables and colours, so they have to be rebuilt as well
		SidebarApplyTheme();
		PreviewSetupStyles();
		PreviewRender();
		break;

	case WM_SYSCOLORCHANGE:
		bitmapCache.Invalidate();
		SendMessage(hwndToolbar, WM_SYSCOLORCHANGE, wParam, lParam);
		SendMessage(hwndEdit, WM_SYSCOLORCHANGE, wParam, lParam);
		Style_SetLexer(pLexCurrent, false); // override base elements
		break;

	case WM_TIMER:
		if (wParam == ID_AUTOSAVETIMER) {
			AutoSave_DoWork(FileSaveFlag_Default);
		} else if (wParam == ID_PREVIEWTIMER) {
			KillTimer(hwndMain, ID_PREVIEWTIMER);
			PreviewRender();
		} else if (wParam == ID_RECOVERTIMER) {
			Recover_SnapshotActive();
		}
		break;

	case WM_SIZE:
		MsgSize(hwnd, wParam, lParam);
		break;

	case WM_GETMINMAXINFO:
		if (bInFullScreenMode) {
			MONITORINFO mi;
			mi.cbSize = sizeof(mi);
			GetMonitorInfo(hCurrentMonitor, &mi);

			const int w = mi.rcMonitor.right - mi.rcMonitor.left;
			const int h = mi.rcMonitor.bottom - mi.rcMonitor.top;
			const UINT dpi = g_uCurrentDPI;

			LPMINMAXINFO pmmi = AsPointer<LPMINMAXINFO>(lParam);
			const int padding = 2*SystemMetricsForDpi(SM_CXPADDEDBORDER, dpi);
			pmmi->ptMaxSize.x = w + padding + 2*SystemMetricsForDpi(SM_CXSIZEFRAME, dpi);
			pmmi->ptMaxSize.y = h + padding + SystemMetricsForDpi(SM_CYCAPTION, dpi) + 2*SystemMetricsForDpi(SM_CYSIZEFRAME, dpi);
			pmmi->ptMaxTrackSize = pmmi->ptMaxSize;
			return 0;
		}
		return DefWindowProc(hwnd, umsg, wParam, lParam);

	case WM_SETFOCUS:
		// in preview only mode the editor is hidden: giving it the focus would leave
		// the window with no focused child at all
		SetFocus(PreviewFocusTarget());
		//if (bPendingChangeNotify)
		//	PostMessage(hwnd, APPM_CHANGENOTIFY, 0, 0);
		break;

	case WM_ACTIVATE:
		if (bTransparentMode == TransparentMode_Inactive) {
			SetWindowTransparentMode(hwnd, LOWORD(wParam) == WA_INACTIVE, iOpacityLevel);
		}
		break;

	case WM_DROPFILES:
	case APPM_DROPFILES:
		MsgDropFiles(hwnd, umsg, wParam);
		break;

	case WM_COPYDATA: {
		PCOPYDATASTRUCT pcds = AsPointer<PCOPYDATASTRUCT>(lParam);

		// Reset Change Notify
		//bPendingChangeNotify = false;

		if (pcds->dwData == DATA_Notepad5_PARAMS && pcds->cbData >= sizeof(NP2PARAMS)) {
			const NP2PARAMS * const params = static_cast<NP2PARAMS *>(pcds->lpData);

			if (params->flagReadOnlyMode) {
				flagReadOnlyMode |= ReadOnlyMode_Current;
			}
			if (params->flagLexerSpecified) {
				flagLexerSpecified = true;
			}
			if (params->flagQuietCreate) {
				flagQuietCreate = true;
			}

			bool bOpened = true;
			LPCWSTR lpsz = &params->wchData;
			if (params->flagFileSpecified) {
				iSrcEncoding = params->iSrcEncoding;

				if (PathIsDirectory(lpsz)) {
					WCHAR tchFile[MAX_PATH];
					bOpened = false;
					if (OpenFileDlg(tchFile, COUNTOF(tchFile), lpsz)) {
						bOpened = FileLoad(FileLoadFlag_Default, tchFile);
					}
				} else {
					// a file already open in a tab is brought to front instead of
					// opening a duplicate copy of the same document
					if (!TabActivateByPath(lpsz)) {
						bOpened = FileLoad(FileLoadFlag_Default, lpsz);
					} else {
						bOpened = true;
					}
				}

				if (bOpened) {
					if (params->flagChangeNotify != TripleBoolean_NotSet) {
						iFileWatchingMode = (params->flagChangeNotify == TripleBoolean_False) ? FileWatchingMode_None : FileWatchingMode_AutoReload;
						bResetFileWatching = true;
						InstallFileWatching(false);
					}

					if (0 != params->flagSetEncoding) {
						flagSetEncoding = params->flagSetEncoding;
						SendWMCommand(hwnd, IDM_ENCODING_ANSI - 1 + flagSetEncoding);
						flagSetEncoding = 0;
					}

					if (0 != params->flagSetEOLMode) {
						flagSetEOLMode = params->flagSetEOLMode;
						SendWMCommand(hwnd, IDM_LINEENDINGS_CRLF - 1 + flagSetEOLMode);
						flagSetEOLMode = 0;
					}

					if (params->flagLexerSpecified) {
						if (params->iInitialLexer <= 0) {
							WCHAR wchExt[32] = L".";
							lpsz = StrEnd(lpsz) + 1;
							lstrcpyn(wchExt + 1, lpsz, COUNTOF(wchExt) - 1);
							Style_SetLexerFromName(&params->wchData, wchExt);
						} else {
							Style_SetLexerFromID(params->iInitialLexer);
						}
					}

					if (params->flagTitleExcerpt) {
						lpsz = StrEnd(lpsz) + 1;
						lstrcpyn(szTitleExcerpt, lpsz, COUNTOF(szTitleExcerpt));
						UpdateWindowTitle();
					}
					if (params->flagMatchText != MatchTextFlag_None) {
						lpsz = StrEnd(lpsz) + 1;
					}
				}
				// reset
				iSrcEncoding = CPI_NONE;
			}

			if (params->flagJumpTo) {
				EditJumpTo(params->iInitialLine, params->iInitialColumn, params->flagJumpTo - TRUE);
			}
			if (bOpened && params->flagMatchText != MatchTextFlag_None) {
				HandleMatchText(params->flagMatchText, lpsz, params->flagJumpTo);
			}

			flagLexerSpecified = false;
			flagQuietCreate = false;
			flagReadOnlyMode &= ReadOnlyMode_AllFile;
		}
	}
	return TRUE;

	case WM_CONTEXTMENU: {
		const int nID = GetWinCtrlID(AsPointer<HWND>(wParam));

		if (!(nID == IDC_EDIT || nID == IDC_STATUSBAR || nID == IDC_REBAR || nID == IDC_TOOLBAR)) {
			return DefWindowProc(hwnd, umsg, wParam, lParam);
		}

		HMENU hmenu = LoadMenu(g_hInstance, MAKEINTRESOURCE(IDR_POPUPMENU));
		//SetMenuDefaultItem(GetSubMenu(hmenu, IDP_POPUP_SUBMENU_BAR), 0, FALSE);
		POINT pt = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };

		int imenu = 0;
		switch (nID) {
		case IDC_EDIT: {
			if (SciCall_IsSelectionEmpty() && pt.x != -1 && pt.y != -1) {
				POINT ptc = pt;
				ScreenToClient(hwndEdit, &ptc);
				const Sci_Position iNewPos = SciCall_PositionFromPoint(ptc.x, ptc.y);
				SciCall_GotoPos(iNewPos);
			}

			if (pt.x == -1 && pt.y == -1) {
				const Sci_Position iCurrentPos = SciCall_GetCurrentPos();
				pt.x = SciCall_PointXFromPosition(iCurrentPos);
				pt.y = SciCall_PointYFromPosition(iCurrentPos);
				ClientToScreen(hwndEdit, &pt);
			}
			imenu = IDP_POPUP_SUBMENU_EDIT;
			if (!EditCanOpenPathOrLink()) {
				// nothing to open under the caret: drop the item and the separator it left
				HMENU hsub = GetSubMenu(hmenu, imenu);
				DeleteMenu(hsub, CMD_OPEN_PATH_OR_LINK, MF_BYCOMMAND);
				while (GetMenuItemCount(hsub) > 0) {
					const UINT state = GetMenuState(hsub, 0, MF_BYPOSITION);
					if (state == static_cast<UINT>(-1) || !(state & MF_SEPARATOR)) {
						break;
					}
					DeleteMenu(hsub, 0, MF_BYPOSITION);
				}
			}
		}
		break;

		case IDC_TOOLBAR:
		case IDC_STATUSBAR:
		case IDC_REBAR:
			if (pt.x == -1 && pt.y == -1) {
				GetCursorPos(&pt);
			}
			imenu = IDP_POPUP_SUBMENU_BAR;
			break;
		}

		TrackPopupMenuEx(GetSubMenu(hmenu, imenu),
						 TPM_LEFTBUTTON | TPM_RIGHTBUTTON, pt.x + 1, pt.y + 1, hwnd, nullptr);

		DestroyMenu(hmenu);
	}
	break;

	case WM_INITMENU:
		MsgInitMenu(hwnd, wParam, lParam);
		break;

	case WM_ENTERMENULOOP:
	case WM_EXITMENULOOP:
		if (wParam == FALSE && !bShowMenu) { // main menu
			const bool enter = umsg == WM_ENTERMENULOOP;
			// printf("enter %d: menu: %p\n", enter, GetMenu(hwnd));
			SetMenu(hwnd, enter ? hmenuMain : nullptr);
		}
		return wParam;

	case WM_UAHDRAWMENU:
	case WM_UAHDRAWMENUITEM:
		return DarkMode_DrawUAHMenu(hwnd, umsg, wParam, lParam);

	case WM_NOTIFY:
		return MsgNotify(hwnd, wParam, lParam);

	case WM_DRAWITEM: {
		const DRAWITEMSTRUCT *dis = AsPointer<LPDRAWITEMSTRUCT>(lParam);
		if (dis->CtlID == IDC_TABS) {
			TabDrawItem(dis);
			return TRUE;
		}
	} break;

	case WM_COMMAND:
		return MsgCommand(hwnd, wParam, lParam);

	case WM_SYSCOMMAND:
		switch (wParam) {
		case SC_MINIMIZE:
			ShowOwnedPopups(hwnd, FALSE);
			if (bMinimizeToTray) {
				NP2MinimizeWind(hwnd);
				return 0;
			}
			return DefWindowProc(hwnd, umsg, wParam, lParam);

		case SC_RESTORE: {
			const LRESULT lrv = DefWindowProc(hwnd, umsg, wParam, lParam);
			if (flagJumpTo) {
				// scroll caret to view for `start /min Notepad5.exe /g -1`
				EditEnsureSelectionVisible();
			}
			ShowOwnedPopups(hwnd, TRUE);
			return lrv;
		}
		}
		return DefWindowProc(hwnd, umsg, wParam, lParam);

	case APPM_CHANGENOTIFY: {
		if (iFileWatchingMode == FileWatchingMode_ShowMessage || IsDocumentModified()) {
			SetForegroundWindow(hwnd);
		}

		bool terminate = false;
		if (PathIsFile(szCurFile)) {
			if ((iFileWatchingMode == FileWatchingMode_AutoReload && !IsDocumentModified())
				|| MsgBoxWarn(MB_YESNO, IDS_FILECHANGENOTIFY) == IDYES) {
				const bool bIsTail = (iFileWatchingMode == FileWatchingMode_AutoReload)
					&& ((iFileWatchingOption & FileWatchingOption_KeepAtEnd) || (SciCall_LineFromPosition(SciCall_GetCurrentPos()) + 1 == SciCall_GetLineCount()));

				iWeakSrcEncoding = iCurrentEncoding;
				if (FileLoad(static_cast<FileLoadFlag>(FileLoadFlag_DontSave | FileLoadFlag_Reload), szCurFile)) {
					if (bIsTail) {
						EditJumpTo(INVALID_POSITION, 0);
					}
				}
			}
		} else {
			const int result = MsgBoxWarn(MB_YESNOCANCEL, IDS_FILECHANGENOTIFY2);
			terminate = result == IDCANCEL;
			if (result == IDYES) {
				FileSave(FileSaveFlag_SaveAlways);
			}
		}

		if (!bRunningWatch || terminate) {
			InstallFileWatching(terminate);
		}
	} break;

	//// This message is posted before Notepad5 reactivates itself
	//case APPM_CHANGENOTIFYCLEAR:
	//	bPendingChangeNotify = false;
	//	break;

	case WM_CLIPBOARDUPDATE:
		if (!bLastCopyFromMe) {
			dwLastCopyTime = GetTickCount();
		} else {
			bLastCopyFromMe = false;
		}
		break;

#if 0
	case WM_KEYDOWN: {
		//printf("%s:%d WM_KEYDOWN %u\n", __func__, __LINE__, (UINT)wParam);
		MSG msg;
		memset(&msg, 0, sizeof(msg));
		msg.hwnd = hwnd;
		msg.message = WM_KEYDOWN;
		msg.wParam = wParam;
		msg.lParam = lParam;
		return TranslateAccelerator(hwnd, hAccMain, &msg);
	}
#endif

	case WM_CHAR: {
		// handle control characters generated by Ctrl + letters
		//printf("%s:%d WM_CHAR %u\n", __func__, __LINE__, (UINT)wParam);
		MSG msg;
		memset(&msg, 0, sizeof(msg));
		msg.hwnd = hwnd;
		msg.message = WM_KEYDOWN;
		msg.lParam = lParam;
		msg.wParam = MapVirtualKey((lParam >> 16) & 0xff, MAPVK_VSC_TO_VK);
		return TranslateAccelerator(hwnd, hAccMain, &msg);
	}

	case APPM_TRAYMESSAGE:
		switch (lParam) {
		case WM_RBUTTONUP: {
			HMENU hMenu = LoadMenu(g_hInstance, MAKEINTRESOURCE(IDR_POPUPMENU));
			HMENU hMenuPopup = GetSubMenu(hMenu, IDP_POPUP_SUBMENU_TRAY);

			SetForegroundWindow(hwnd);

			POINT pt;
			GetCursorPos(&pt);
			SetMenuDefaultItem(hMenuPopup, IDM_TRAY_RESTORE, FALSE);
			const int iCmd = TrackPopupMenu(hMenuPopup,
								  TPM_NONOTIFY | TPM_RETURNCMD | TPM_LEFTBUTTON | TPM_RIGHTBUTTON,
								  pt.x, pt.y, 0, hwnd, nullptr);

			PostMessage(hwnd, WM_NULL, 0, 0);
			DestroyMenu(hMenu);

			if (iCmd == IDM_TRAY_RESTORE) {
				NP2RestoreWind(hwnd);
			} else if (iCmd == IDM_TRAY_EXIT) {
				ExitApplication(hwnd);
			}
		}
		return TRUE;

		case WM_LBUTTONUP:
			NP2RestoreWind(hwnd);
			return TRUE;
		}
		break;

	case APPM_POST_HOTSPOTCLICK: {
		// release mouse capture and restore selection
		const int x = SciCall_PointXFromPosition(lParam);
		const int y = SciCall_PointYFromPosition(lParam);
		SendMessage(hwndEdit, WM_LBUTTONUP, MAKELPARAM(x, y), MK_CONTROL);
		EditSelectEx(wParam, lParam);
		SciCall_SetMultipleSelection((iSelectOption & SelectOption_EnableMultipleSelection));
	} break;

	default:
		if (umsg == msgTaskbarCreated) {
			if (!IsWindowVisible(hwnd)) {
				ShowNotifyIcon(hwnd, true);
			}
			SetNotifyIconTitle(hwnd);
			return 0;
		}

		return DefWindowProc(hwnd, umsg, wParam, lParam);

	}
	return 0;
}

static void TabUpdateLabels() noexcept;
static void TabDrawItem(const DRAWITEMSTRUCT *dis) noexcept;

void UpdateWindowTitle() noexcept {
	static WCHAR szCachedFile[MAX_PATH] = L"";
	static WCHAR szCachedDisplayName[MAX_PATH] = L"";

	if (bFreezeAppTitle) {
		return;
	}

	WCHAR szAppName[128];
	static_assert(IDS_APPTITLE + 1 == IDS_APPTITLE_PASTEBOARD);
	GetString(IDS_APPTITLE + static_cast<UINT>(flagPasteBoard), szAppName, COUNTOF(szAppName));

	if (fIsElevated) {
		WCHAR szElevatedAppName[128];
		WCHAR fmt[64];
		FormatString(szElevatedAppName, fmt, IDS_APPTITLE_ELEVATED, szAppName);
		lstrcpyn(szAppName, szElevatedAppName, COUNTOF(szAppName));
	}

	WCHAR szTitle[512];
	if (IsDocumentModified()) {
		StrCpyEx(szTitle, L"* ");
	} else {
		szTitle[0] = L'\0';
	}

	if (StrNotEmpty(szTitleExcerpt)) {
		WCHAR szExcerptQuote[256];
		WCHAR szExcerptFmt[32];
		FormatString(szExcerptQuote, szExcerptFmt, IDS_TITLEEXCERPT, szTitleExcerpt);
		lstrcat(szTitle, szExcerptQuote);
	} else if (StrNotEmpty(szCurFile)) {
		if (iPathNameFormat != TitlePathNameFormat_FullPath && !PathIsRoot(szCurFile)) {
			if (!StrEqual(szCachedFile, szCurFile)) {
				SHFILEINFO shfi;
				lstrcpy(szCachedFile, szCurFile);
				if (SHGetFileInfo2(szCurFile, 0, &shfi, sizeof(SHFILEINFO), SHGFI_DISPLAYNAME)) {
					lstrcpy(szCachedDisplayName, shfi.szDisplayName);
				} else {
					lstrcpy(szCachedDisplayName, PathFindFileName(szCurFile));
				}
			}
			lstrcat(szTitle, szCachedDisplayName);
			if (iPathNameFormat == TitlePathNameFormat_NameFirst) {
				WCHAR tchPath[MAX_PATH];
				lstrcpyn(tchPath, szCurFile, COUNTOF(tchPath));
				PathRemoveFileSpec(tchPath);
				lstrcat(szTitle, L" [");
				lstrcat(szTitle, tchPath);
				lstrcat(szTitle, L"]");
			}
		} else {
			lstrcat(szTitle, szCurFile);
		}
	} else {
		StrCpyEx(szCachedFile, L"");
		StrCpyEx(szCachedDisplayName, L"");
		WCHAR szUntitled[128];
		GetString(IDS_UNTITLED, szUntitled, COUNTOF(szUntitled));
		lstrcat(szTitle, szUntitled);
	}

	if (bReadOnlyFile) {
		WCHAR szReadOnly[32];
		GetString(IDS_READONLY_FILE, szReadOnly, COUNTOF(szReadOnly));
		lstrcat(szTitle, L" ");
		lstrcat(szTitle, szReadOnly);
	}
	else if (bReadOnlyMode) {
		WCHAR szReadOnly[32];
		GetString(IDS_READONLY_MODE, szReadOnly, COUNTOF(szReadOnly));
		lstrcat(szTitle, L" ");
		lstrcat(szTitle, szReadOnly);
	}

	lstrcat(szTitle, L" - ");
	lstrcat(szTitle, szAppName);

	SetWindowText(hwndMain, szTitle);
	TabUpdateLabels();
}

static inline void UpdateDocumentModificationStatus() noexcept {
	UpdateWindowTitle();
	UpdateToolbar();
}

//=============================================================================
//
// Multi-document tabs
//
// Notepad5 keeps one Scintilla view and gives every tab its own Scintilla
// document (SCI_GETDOCPOINTER/SCI_SETDOCPOINTER).  Text, undo history, lexer,
// folding, caret and scroll position live inside the document, so only the
// application level state has to be saved per tab.
//
#define NP2_TAB_MAX 64

struct EditorTabState {
	HANDLE doc;					// Scintilla document, owned by the tab
	EditFileVars fv;			// encoding / tab settings sniffed from the file
	WCHAR szFile[MAX_PATH + 40];
	PEDITLEXER pLex;
	int iEncoding;
	int iOriginalEncoding;
	int iEolMode;
	bool bModified;
	bool bReadOnlyMode;
	bool bReadOnlyFile;
	// view level state: Scintilla keeps these in the view, not in the document,
	// so every tab has to carry its own copy to restore them on switching
	int iZoom;
	bool bViewEOLs;
	bool bViewWhiteSpace;
	bool bShowIndentGuides;
	bool bMarkLongLines;
	int iLongLineMode;
	// caret, selection and scroll position live in the view, not in the document:
	// save them per tab so switching back restores the place the user left
	Sci_Position iCurrentPos;
	Sci_Position iAnchorPos;
	Sci_Line iFirstVisibleLine;
	int iXOffset;
};

static EditorTabState s_tab[NP2_TAB_MAX];
static int s_iTabCount = 0;
static int s_iTabActive = 0;
// set when the last tab is reset in place, so "File > New" must not open a tab
static bool s_bTabReuseForNew = false;
static HWND hwndTab = nullptr;
// directory sidebar (P0-2): left docked list of the files next to the active
// document, created on first use so the editor keeps the whole width by default
static HWND hwndSidebar = nullptr;
static bool bSidebarVisible = false;
static int iSidebarWidth = 0;
// the requested width in 96 dpi units, the pane width above is that scaled to the monitor
static int iSidebarWidth96 = 220;
static HWND hwndSidebarSplitter = nullptr;
static void SidebarCreateSplitter() noexcept;
static void SidebarRefresh() noexcept;
static void SidebarShow(bool bShow) noexcept;
// markdown preview (right docked, read only Scintilla window)
static HWND hwndPreview = nullptr;
static bool bPreviewVisible = false;
// the pane fills the window and the editor steps aside, for reading a document
static bool bPreviewOnly = false;
static int iPreviewWidth = 0;
static int iPreviewWidth96 = 460;
static HWND hwndPreviewSplitter = nullptr;
// number of monospace cells the pane had when the preview was last rendered: a
// resize that changes it re-renders, one that does not can skip that work
static int s_iTableColumnsApplied = 0;
// the pane is hidden because the document in front of it is not Markdown; it
// comes back by itself once a Markdown document is active again
static bool bPreviewAutoHidden = false;
static int PreviewTableColumns() noexcept;
static void PreviewRender() noexcept;
static void PreviewSetupStyles() noexcept;
static void PreviewUpdateForDocument() noexcept;
static void PreviewOnlySet(bool bOnly) noexcept;
static void SidebarApplyTheme() noexcept;
// the child that owns the keyboard: the pane while it covers the editor
static HWND PreviewFocusTarget() noexcept {
	return (bPreviewOnly && hwndPreview != nullptr) ? hwndPreview : hwndEdit;
}
// a document that just arrived through FileLoad() swaps the Scintilla document
// without an edit notification, so the panes have to be told to catch up
static void PanelsFollowDocument() noexcept {
	SidebarRefresh();
	PreviewUpdateForDocument();
	PreviewRender();
}
// index of the tab under the mouse, or -1; the tab control does not report hot
// tracking to an owner drawn item, so it is maintained here
static int s_iTabHot = -1;
// index of the tab whose close button is under the mouse, or -1
static int s_iTabHotClose = -1;
// tooltip that shows the full path of the hovered tab
static HWND s_hwndTabTip = nullptr;
static TOOLINFO s_tiTabTip{};
static WCHAR s_szTabTipText[MAX_PATH + 32];
static int s_iTabTipIndex = -1;
// tick of the last tab closed by the mouse: a double click that follows the close
// button must not close the tab that slid under the pointer
static DWORD s_dwTabCloseTick = 0;
// scaled copy of the UI font used for the tab labels
static HFONT s_hTabFont = nullptr;
void UpdateStatusbar() noexcept;
void UpdateLineNumberWidth() noexcept;
void UpdateStatusBarCache(int item) noexcept;
void UpdateToolbar() noexcept;
void MsgSize(HWND hwnd, WPARAM wParam, LPARAM lParam) noexcept;
static void TabUpdateLabels() noexcept;
static void TabUpdateVisibility(HWND hwnd) noexcept;
static void TabTooltipHide() noexcept;
#if NP2_ENABLE_APP_LOCALIZATION_DLL
void PruneUnavailableLanguages(HMENU hmenu) noexcept;
#endif

static inline HANDLE TabGetDocPointer() noexcept {
	return AsPointer<HANDLE>(SciCall(SCI_GETDOCPOINTER, 0, 0));
}

// copy the view level settings into the tab
static void TabSaveViewState(EditorTabState &t) noexcept {
	t.iZoom = iZoomLevel;
	t.bViewEOLs = bViewEOLs;
	t.bViewWhiteSpace = bViewWhiteSpace;
	t.bShowIndentGuides = bShowIndentGuides;
	t.bMarkLongLines = bMarkLongLines;
	t.iLongLineMode = iLongLineMode;
	t.iCurrentPos = SciCall_GetCurrentPos();
	t.iAnchorPos = SciCall_GetAnchor();
	t.iFirstVisibleLine = SciCall_GetFirstVisibleLine();
	t.iXOffset = SciCall_GetXOffset();
}

// put the caret, selection and scroll position of a tab back into the view
static void TabApplyCaretState(const EditorTabState &t) noexcept {
	const Sci_Position iLength = SciCall_GetLength();
	const Sci_Position iPos = clamp<Sci_Position>(t.iCurrentPos, 0, iLength);
	const Sci_Position iAnchor = clamp<Sci_Position>(t.iAnchorPos, 0, iLength);
	SciCall_SetSel(iAnchor, iPos);
	SciCall_SetFirstVisibleLine(max<Sci_Line>(t.iFirstVisibleLine, 0));
	SciCall_SetXOffset(max(t.iXOffset, 0));
}

// apply the view level settings of the tab to the view
static void TabApplyViewState(const EditorTabState &t) noexcept {
	iZoomLevel = t.iZoom;
	bViewEOLs = t.bViewEOLs;
	bViewWhiteSpace = t.bViewWhiteSpace;
	bShowIndentGuides = t.bShowIndentGuides;
	bMarkLongLines = t.bMarkLongLines;
	iLongLineMode = t.iLongLineMode;

	// SCI_SETZOOM reports SCN_ZOOM, MsgNotifyZoom() then refreshes the margins
	// and the status bar for the new scale
	if (SciCall_GetZoom() != iZoomLevel) {
		SciCall_SetZoom(iZoomLevel);
	}
	SciCall_SetViewEOL(bViewEOLs);
	SciCall_SetViewWS(bViewWhiteSpace ? SCWS_VISIBLEALWAYS : SCWS_INVISIBLE);
	Style_SetIndentGuides(bShowIndentGuides);
	if (bMarkLongLines) {
		SciCall_SetEdgeMode((iLongLineMode == EDGE_LINE) ? EDGE_LINE : EDGE_BACKGROUND);
		Style_SetLongLineColors();
	} else {
		SciCall_SetEdgeMode(EDGE_NONE);
	}
	if (bRememberCaretPos) {
		TabApplyCaretState(t);
	}
}

// remember the live editor state in the active tab
static void TabSaveState() noexcept {
	if (s_iTabCount == 0) {
		return;
	}
	// snapshot before anything below mutates the state, the tab is still live here
	Recover_SnapshotActive();
	EditorTabState &t = s_tab[s_iTabActive];
	t.fv = fvCurFile;
	lstrcpy(t.szFile, szCurFile);
	t.pLex = pLexCurrent;
	t.iEncoding = iCurrentEncoding;
	t.iOriginalEncoding = iOriginalEncoding;
	t.iEolMode = iCurrentEOLMode;
	t.bModified = bDocumentModified || iCurrentEncoding != iOriginalEncoding;
	t.bReadOnlyMode = bReadOnlyMode;
	t.bReadOnlyFile = bReadOnlyFile;
	TabSaveViewState(t);
	// "find all" marks the matches in background; leave the timer behind with
	// the document it belongs to instead of letting it run on another one
	if (editMarkAll.pending) {
		editMarkAll.Stop();
	}
}

// make the active tab the live editor state
static void TabLoadState() noexcept {
	const EditorTabState &t = s_tab[s_iTabActive];
	// scheme the view currently has its style table built for
	const PEDITLEXER pLexShown = pLexCurrent;
	fvCurFile = t.fv;
	lstrcpy(szCurFile, t.szFile);
	if (t.pLex != nullptr) {
		pLexCurrent = t.pLex;
	}
	iCurrentEncoding = t.iEncoding;
	iOriginalEncoding = t.iOriginalEncoding;
	iCurrentEOLMode = t.iEolMode;
	bDocumentModified = t.bModified;
	bReadOnlyMode = t.bReadOnlyMode;
	bReadOnlyFile = t.bReadOnlyFile;

	SetDlgItemText(hwndMain, IDC_FILENAME, szCurFile);
	SciCall_SetEOLMode(iCurrentEOLMode);
	SciCall_SetReadOnly(bReadOnlyMode);
	// Every document keeps its own lexer, but the view only holds the style
	// table of the lexer applied last.  A tab therefore has to rebuild that
	// table when it was not the one on screen, otherwise switching back from a
	// tab with a different scheme (a plain text tab clears every style) leaves
	// the text unhighlighted.  Tabs sharing one scheme skip the rebuild.
	if (pLexCurrent != nullptr && (pLexCurrent != pLexShown || SciCall_GetLexer() != pLexCurrent->iLexer)) {
		Style_SetLexer(pLexCurrent, TRUE);
	}
	Style_LoadTabSettings(pLexCurrent);
	fvCurFile.Apply();
	TabApplyViewState(t);
	// keep the global wrap flag in step with the tab, MsgSize() re-applies it
	fWordWrapG = fvCurFile.fWordWrap;
	UpdateStatusBarCache(StatusItem_Lexer);
	UpdateStatusBarCache(StatusItem_Encoding);
	UpdateStatusBarCache(StatusItem_EolMode);
	UpdateLineNumberWidth();
	UpdateDocumentModificationStatus();
	UpdateToolbar();
	UpdateStatusbar();
	// watch the file of this tab: the change notification and the recorded
	// timestamp belong to one path, checking them against another file reports
	// spurious external modifications right after switching
	InstallFileWatching(false);
}

static bool TabSwitchTo(int index) noexcept {
	if (index < 0 || index >= s_iTabCount || index == s_iTabActive) {
		return false;
	}
	TabSaveState();
	SciCall_SetDocPointer(s_tab[index].doc);
	s_iTabActive = index;
	TabLoadState();
	UpdateWindowTitle();
	if (hwndTab != nullptr) {
		SendMessage(hwndTab, TCM_SETCURSEL, index, 0);
	}
	SidebarRefresh();
	PreviewUpdateForDocument();
	PreviewRender();
	return true;
}

// index of the tab that holds this file, or -1
static int TabFindByPath(LPCWSTR pszPath) noexcept {
	if (StrIsEmpty(pszPath)) {
		return -1;
	}
	for (int i = 0; i < s_iTabCount; i++) {
		const LPCWSTR pszTabFile = (i == s_iTabActive) ? szCurFile : s_tab[i].szFile;
		if (StrNotEmpty(pszTabFile) && PathEquivalent(pszTabFile, pszPath)) {
			return i;
		}
	}
	return -1;
}

// bring the tab that holds this file to the front; false when it is not open
static bool TabActivateByPath(LPCWSTR pszPath) noexcept {
	const int iExisting = TabFindByPath(pszPath);
	if (iExisting < 0) {
		return false;
	}
	if (iExisting != s_iTabActive) {
		TabSwitchTo(iExisting);
	}
	return true;
}

// append a new empty document as the active tab; returns its index or -1
static int TabNewEmpty() noexcept {
	if (s_iTabCount >= NP2_TAB_MAX) {
		return -1;
	}
	const HANDLE doc = SciCall_CreateDocument(0, 0);
	if (doc == nullptr) {
		return -1;
	}
	TabSaveState();
	SciCall_SetDocPointer(doc);	// the view takes a reference, the tab keeps another one
	const int index = s_iTabCount;
	EditorTabState &t = s_tab[index];
	memset(&t, 0, sizeof(EditorTabState));
	t.doc = doc;
	// inherit the global tab settings / word wrap preference instead of zeros
	t.fv.Init(nullptr, 0);
	t.pLex = pLexCurrent;
	t.iEncoding = iDefaultEncoding;
	t.iOriginalEncoding = iDefaultEncoding;
	t.iEolMode = GetScintillaEOLMode(iDefaultEOLMode);
	// a new tab starts with the view settings of the tab it was opened from
	TabSaveViewState(t);
	s_iTabActive = index;
	s_iTabCount++;
	TabLoadState();
	TabUpdateLabels();
	TabUpdateVisibility(hwndMain);
	PreviewUpdateForDocument();
	PreviewRender();
	return index;
}

static bool TabCloseActive() noexcept {
	if (s_iTabCount <= 1) {
		// last tab: reset the document like "File > New" instead of closing the window,
		// but reuse this tab; opening a new one would leave an empty tab behind
		s_bTabReuseForNew = true;
		const bool closed = FileLoad(FileLoadFlag_New, L"");
		TabSaveState();
		TabUpdateLabels();
		UpdateWindowTitle();
		// the reused tab is now an empty document: the panes must not keep the old one
		SidebarRefresh();
		PreviewUpdateForDocument();
		PreviewRender();
		return closed;
	}
	if (!FileSave(FileSaveFlag_Ask)) {
		return false;
	}
	// the hit list holds tab indexes, which all shift when a tab disappears
	TabSearchResultsClose();
	const int index = s_iTabActive;
	const HANDLE doc = s_tab[index].doc;
	const int nextIndex = (index + 1 < s_iTabCount) ? index + 1 : index - 1;
	// attach the neighbour first, so the view never points at a released document
	SciCall_SetDocPointer(s_tab[nextIndex].doc);
	memmove(&s_tab[index], &s_tab[index + 1], sizeof(EditorTabState) * static_cast<size_t>(s_iTabCount - index - 1));
	s_iTabCount--;
	s_iTabActive = (nextIndex > index) ? nextIndex - 1 : nextIndex;
	SciCall_ReleaseDocument(doc);
	TabLoadState();
	UpdateWindowTitle();
	TabUpdateLabels();
	TabUpdateVisibility(hwndMain);
	// the neighbour that just became active is a different document
	SidebarRefresh();
	PreviewUpdateForDocument();
	PreviewRender();
	return true;
}

static bool TabCloseIndex(int index) noexcept {
	if (index < 0 || index >= s_iTabCount) {
		return false;
	}
	if (index != s_iTabActive) {
		TabSwitchTo(index);
	}
	return TabCloseActive();
}

static bool TabCloseOthers() noexcept {
	// keep the active tab and drop the rest one at a time
	while (s_iTabCount > 1) {
		if (!TabCloseIndex(s_iTabActive == 0 ? 1 : 0)) {
			return false;
		}
	}
	return true;
}

static bool TabCloseAll() noexcept {
	while (s_iTabCount > 1) {
		if (!TabCloseIndex(s_iTabCount - 1)) {
			return false;
		}
	}
	// the last tab resets to an empty untitled document
	return TabCloseActive();
}

//=============================================================================
//
// Searching across all opened tabs
//
// Every tab owns its document, so a search that is meant to cover all of them
// walks the tabs, switches the view to each document, searches it without any
// message box, and finally returns to the tab the search started from.
//
void TabSearchFind(EditFindReplace &efr, bool bForward, bool bExtendSelection) noexcept {
	if (!efr.Prepare(FindReplaceStatus_FindUpdated)) {
		return;
	}

	// extending a selection stays inside one document
	if (bExtendSelection) {
		if (bForward) {
			EditFindNext(efr, true);
		} else {
			EditFindPrev(efr, true);
		}
		return;
	}

	const int iActive = s_iTabActive;
	// the active document first, from the caret
	const Sci_Position iPos = bForward
		? EditFindSilent(efr, SciCall_GetSelectionEnd(), SciCall_GetLength(), true)
		: EditFindSilent(efr, SciCall_GetSelectionStart(), 0, true);
	if (iPos >= 0) {
		return;
	}

	for (int step = 1; step < s_iTabCount; step++) {
		int index = iActive + (bForward? step : -step);
		if (index < 0) {
			index += s_iTabCount;
		} else if (index >= s_iTabCount) {
			index -= s_iTabCount;
		}
		if (!TabSwitchTo(index)) {
			continue;
		}
		const Sci_Position iLength = SciCall_GetLength();
		const Sci_Position iFound = bForward
			? EditFindSilent(efr, 0, iLength, true)
			: EditFindSilent(efr, iLength, 0, true);
		if (iFound >= 0) {
			return;
		}
	}

	if (s_iTabActive != iActive) {
		TabSwitchTo(iActive);
	}
	InfoBoxWarn(MB_OK, L"MsgNotFound", IDS_NOTFOUND);
}

// count the matches of every tab, marking them in the documents; the summary
// tells how many were found and in how many tabs
void TabSearchFindAll(EditFindReplace &efr) noexcept {
	if (!efr.Prepare(FindReplaceStatus_FindUpdated)) {
		return;
	}

	const bool bBookmark = (iFindReplaceOption & FindReplaceOption_FindAllBookmark) != 0;
	const int iActive = s_iTabActive;
	Sci_Position iTotal = 0;
	int iFiles = 0;

	// fresh result list: it is filled while the documents are scanned
	TabSearchResultsClear();

	// Show wait cursor...
	BeginWaitCursor();
	for (int index = 0; index < s_iTabCount; index++) {
		if (index != s_iTabActive && !TabSwitchTo(index)) {
			continue;
		}
		const Sci_Position iCount = EditFindAllSilent(efr, bBookmark, index);
		if (iCount > 0) {
			iTotal += iCount;
			iFiles++;
		}
	}
	if (s_iTabActive != iActive) {
		TabSwitchTo(iActive);
	}
	EndWaitCursor();

	if (iTotal > 0) {
		// the list shows every hit, clicking one jumps to it
		TabSearchResultsShow(iTotal, iFiles);
	} else {
		InfoBoxWarn(MB_OK, L"MsgNotFound", IDS_NOTFOUND);
	}
}

// replace the matches of every tab, each document keeps its own undo history
void TabSearchReplaceAll(EditFindReplace &efr) noexcept {
	if (!efr.Prepare(FindReplaceStatus_ReplaceCheckMask)) {
		return;
	}

	const int iActive = s_iTabActive;
	Sci_Position iTotal = 0;
	int iFiles = 0;

	// Show wait cursor...
	BeginWaitCursor();
	for (int index = 0; index < s_iTabCount; index++) {
		if (index != s_iTabActive && !TabSwitchTo(index)) {
			continue;
		}
		const Sci_Position iCount = EditReplaceAllSilent(efr);
		if (iCount > 0) {
			iTotal += iCount;
			iFiles++;
		}
	}
	if (s_iTabActive != iActive) {
		TabSwitchTo(iActive);
	}
	EndWaitCursor();

	if (iTotal > 0) {
		EditEnsureSelectionVisible();
		WCHAR tchTotal[32];
		WCHAR tchFiles[32];
		FormatNumber(tchTotal, iTotal);
		FormatNumber(tchFiles, iFiles);
		InfoBoxInfo(MB_OK, L"MsgReplaceCount", IDS_TAB_REPLACE_ALL, tchTotal, tchFiles);
	} else {
		InfoBoxWarn(MB_OK, L"MsgNotFound", IDS_NOTFOUND);
	}
}

//=============================================================================
//
// Result list of "find all" over all tabs
//
// The hits of a search that covers every tab are collected here as they are
// found, so they can be looked at and visited from one list instead of
// stepping through the documents one match at a time. The list is a plain
// owner window with a single list view, so no dialog resource is involved.
//
struct TabSearchHit {
	int iTab;				// >= 0: a hit in an opened tab; -1: a hit in a file found on disk
	LPWSTR pszPath;			// owned copy of the file for iTab < 0, nullptr otherwise
	int iLine;				// 0-based line of a file hit
	Sci_Position cpMin;
	Sci_Position cpMax;
};

#define SEARCH_RESULTS_CLASS		L"Notepad5SearchResults"
#define SEARCH_RESULTS_LIST_ID		1
// a pathological pattern can match everywhere, do not spend forever on rows
#define SEARCH_RESULTS_MAX_ROWS		5000

static TabSearchHit *s_pSearchHit = nullptr;
static int s_iSearchHitCount = 0;
static int s_iSearchHitCapacity = 0;
static int s_iSearchHitRows = 0;
static HWND hwndSearchResults = nullptr;
static HWND hwndSearchResultsList = nullptr;

static bool SearchResultsEnsureWindow() noexcept;

// pattern of the last "find in files" scan, UTF-8, used to place the caret on
// the match when the list row only knows its file and line
static char *s_pFindInFilesPattern = nullptr;
static int s_iFindInFilesMask = 0;

// jump to a line of the active document, selecting the match when it is still there
static void SearchResultsGotoLine(int iLine) noexcept {
	const int iLineCount = static_cast<int>(SciCall_GetLineCount());
	if (iLineCount <= 0) {
		return;
	}
	if (iLine < 0) {
		iLine = 0;
	}
	if (iLine >= iLineCount) {
		iLine = iLineCount - 1;
	}
	const Sci_Position iStart = SciCall_PositionFromLine(iLine);
	const Sci_Position iEnd = SciCall_GetLineEndPosition(iLine);
	if (s_pFindInFilesPattern && iEnd > iStart) {
		SciCall_SetTargetRange(iStart, iEnd);
		const Sci_Position iFound = SciCall_SearchInTarget(lstrlenA(s_pFindInFilesPattern), s_pFindInFilesPattern);
		if (iFound >= 0) {
			EditSelectEx(SciCall_GetTargetStart(), SciCall_GetTargetEnd());
			EditEnsureSelectionVisible();
			return;
		}
	}
	// the document was edited since the scan: fall back to the whole line
	EditSelectEx(iStart, iEnd);
	EditEnsureSelectionVisible();
}

// jump to the hit behind the given row: switch to its tab and select it
static void SearchResultsJump(int iItem) noexcept {
	if (s_pSearchHit == nullptr || iItem < 0 || iItem >= s_iSearchHitCount) {
		return;
	}
	const TabSearchHit &hit = s_pSearchHit[iItem];
	if (hit.pszPath) {
		// a file found on disk: reuse its tab when it happens to be open already
		int iTab = -1;
		for (int i = 0; i < s_iTabCount; i++) {
			if (StrNotEmpty(s_tab[i].szFile) && StrCmpIW(s_tab[i].szFile, hit.pszPath) == 0) {
				iTab = i;
				break;
			}
		}
		if (iTab < 0) {
			if (!FileLoad(FileLoadFlag_Default, hit.pszPath)) {
				return;
			}
		} else if (iTab != s_iTabActive && !TabSwitchTo(iTab)) {
			return;
		}
		SearchResultsGotoLine(hit.iLine);
		SetForegroundWindow(hwndMain);
		return;
	}
	if (hit.iTab >= s_iTabCount) {
		return;
	}
	if (hit.iTab != s_iTabActive && !TabSwitchTo(hit.iTab)) {
		return;
	}
	// the document may have been edited since the search, clamp to its length
	const Sci_Position iLength = SciCall_GetLength();
	if (hit.cpMin >= iLength) {
		return;
	}
	EditSelectEx(hit.cpMin, min(hit.cpMax, iLength));
	EditEnsureSelectionVisible();
	// the list is owned by the editor, so it stays on top of the text
	SetForegroundWindow(hwndMain);
}

static void SearchResultsJumpCurrent() noexcept {
	if (hwndSearchResultsList) {
		SearchResultsJump(ListView_GetNextItem(hwndSearchResultsList, -1, LVNI_SELECTED));
	}
}

static LRESULT CALLBACK SearchResultsWndProc(HWND hwnd, UINT umsg, WPARAM wParam, LPARAM lParam) noexcept {
	switch (umsg) {
	case WM_SIZE: {
		if (hwndSearchResultsList) {
			RECT rc;
			GetClientRect(hwnd, &rc);
			MoveWindow(hwndSearchResultsList, 0, 0, rc.right, rc.bottom, TRUE);
			const int cxScroll = SystemMetricsForDpi(SM_CXVSCROLL, GetWindowDPI(hwnd));
			ListView_SetColumnWidth(hwndSearchResultsList, 0, max(static_cast<int>(rc.right) - cxScroll, 0));
		}
		break;
	}

	case WM_SETFOCUS:
		if (hwndSearchResultsList) {
			SetFocus(hwndSearchResultsList);
		}
		break;

	case WM_NOTIFY: {
		const NMHDR *pnmh = reinterpret_cast<const NMHDR *>(lParam);
		if (pnmh->idFrom == SEARCH_RESULTS_LIST_ID && pnmh->hwndFrom == hwndSearchResultsList) {
			if (pnmh->code == NM_DBLCLK) {
				SearchResultsJumpCurrent();
			} else if (pnmh->code == LVN_KEYDOWN && reinterpret_cast<const NMLVKEYDOWN *>(pnmh)->wVKey == VK_RETURN) {
				SearchResultsJumpCurrent();
			}
		}
		break;
	}

	case WM_CLOSE:
		DestroyWindow(hwnd);
		break;

	case WM_DESTROY:
		hwndSearchResults = nullptr;
		hwndSearchResultsList = nullptr;
		break;

	default:
		return DefWindowProc(hwnd, umsg, wParam, lParam);
	}
	return 0;
}

static bool SearchResultsEnsureWindow() noexcept {
	if (hwndSearchResults) {
		return true;
	}

	WNDCLASSEX wc{};
	wc.cbSize = sizeof(WNDCLASSEX);
	wc.style = CS_DBLCLKS;
	wc.lpfnWndProc = SearchResultsWndProc;
	wc.hInstance = GetModuleHandle(nullptr);
	wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
	wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
	wc.lpszClassName = SEARCH_RESULTS_CLASS;
	RegisterClassEx(&wc);

	const UINT dpi = GetWindowDPI(hwndMain);
	RECT rcMain{};
	GetWindowRect(hwndMain, &rcMain);
	const int cx = MulDiv(560, dpi, 96);
	const int cy = MulDiv(224, dpi, 96);
	const int cxMargin = MulDiv(16, dpi, 96);
	const int cyMargin = MulDiv(56, dpi, 96);

	hwndSearchResults = CreateWindowEx(WS_EX_TOOLWINDOW, SEARCH_RESULTS_CLASS, L"",
		WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME,
		rcMain.left + cxMargin, rcMain.bottom - cy - cyMargin, cx, cy,
		hwndMain, nullptr, wc.hInstance, nullptr);
	if (hwndSearchResults == nullptr) {
		return false;
	}

	hwndSearchResultsList = CreateWindowEx(0, WC_LISTVIEW, L"",
		WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | LVS_NOCOLUMNHEADER,
		0, 0, cx, cy, hwndSearchResults, reinterpret_cast<HMENU>(SEARCH_RESULTS_LIST_ID), wc.hInstance, nullptr);
	if (hwndSearchResultsList) {
		DarkMode_InitFileListView(hwndSearchResultsList);
		ListView_SetColumnWidth(hwndSearchResultsList, 0, cx);
	}
	DarkMode_SetDarkTitleBar(hwndSearchResults, DarkMode_IsActive());
	return true;
}

// start a new list: empty it, and make sure the window exists, because the
// rows are inserted while the tabs are still being scanned
void TabSearchResultsClear() noexcept {
	for (int i = 0; i < s_iSearchHitCount; i++) {
		if (s_pSearchHit[i].pszPath) {
			NP2HeapFree(s_pSearchHit[i].pszPath);
		}
	}
	s_iSearchHitCount = 0;
	s_iSearchHitRows = 0;
	if (hwndSearchResultsList) {
		ListView_DeleteAllItems(hwndSearchResultsList);
	}
	SearchResultsEnsureWindow();
}

void TabSearchResultsClose() noexcept {
	// drop the hits and the window; the indexes all shift when a tab goes away
	for (int i = 0; i < s_iSearchHitCount; i++) {
		if (s_pSearchHit[i].pszPath) {
			NP2HeapFree(s_pSearchHit[i].pszPath);
		}
	}
	s_iSearchHitCount = 0;
	s_iSearchHitRows = 0;
	if (s_pFindInFilesPattern) {
		NP2HeapFree(s_pFindInFilesPattern);
		s_pFindInFilesPattern = nullptr;
	}
	if (hwndSearchResults) {
		DestroyWindow(hwndSearchResults);
	}
}

// append one hit, and its row while the limit is not reached; the document of
// that tab is the current one, so the line text can be read right here
void TabSearchHitAdd(int iTab, Sci_Position cpMin, Sci_Position cpMax) noexcept {
	if (iTab < 0 || iTab >= s_iTabCount) {
		return;
	}

	if (s_iSearchHitCount == s_iSearchHitCapacity) {
		const int iCapacity = s_iSearchHitCapacity ? s_iSearchHitCapacity * 2 : 256;
		TabSearchHit *p = static_cast<TabSearchHit *>(NP2HeapAlloc(static_cast<size_t>(iCapacity) * sizeof(TabSearchHit)));
		if (p == nullptr) {
			return;
		}
		if (s_pSearchHit) {
			memcpy(p, s_pSearchHit, static_cast<size_t>(s_iSearchHitCount) * sizeof(TabSearchHit));
			NP2HeapFree(s_pSearchHit);
		}
		s_pSearchHit = p;
		s_iSearchHitCapacity = iCapacity;
	}
	TabSearchHit &hit = s_pSearchHit[s_iSearchHitCount++];
	hit.iTab = iTab;
	hit.pszPath = nullptr;
	hit.iLine = 0;
	hit.cpMin = cpMin;
	hit.cpMax = cpMax;

	if (hwndSearchResultsList == nullptr || s_iSearchHitRows >= SEARCH_RESULTS_MAX_ROWS) {
		return;
	}

	WCHAR szName[MAX_PATH];
	if (StrNotEmpty(s_tab[iTab].szFile)) {
		lstrcpyn(szName, PathFindFileName(s_tab[iTab].szFile), COUNTOF(szName));
	} else {
		GetString(IDS_UNTITLED, szName, COUNTOF(szName));
	}

	const Sci_Line iLine = SciCall_LineFromPosition(cpMin);
	const Sci_Position iLineStart = SciCall_PositionFromLine(iLine);
	const Sci_Position iLineEnd = SciCall_GetLineEndPosition(iLine);
	WCHAR szText[128] = L"";
	if (iLineEnd > iLineStart) {
		char *pLine = static_cast<char *>(NP2HeapAlloc(static_cast<size_t>(iLineEnd - iLineStart) + 1));
		if (pLine) {
			const Sci_Position iCopied = SciCall_GetLine(iLine, pLine);
			pLine[iLineEnd - iLineStart] = '\0';
			if (iCopied > 0) {
				WCHAR szWide[128];
				const int cchWide = MultiByteToWideChar(SciCall_GetCodePage(), 0, pLine,
					static_cast<int>(min(iCopied, static_cast<Sci_Position>(COUNTOF(szWide) - 1))), szWide, COUNTOF(szWide) - 1);
				if (cchWide > 0) {
					szWide[cchWide] = L'\0';
					LPWSTR pszTrim = szWide;
					while (*pszTrim == L' ' || *pszTrim == L'\t') {
						pszTrim++;
					}
					lstrcpyn(szText, pszTrim, COUNTOF(szText));
				}
			}
			NP2HeapFree(pLine);
		}
	}
	for (LPWSTR p = szText; *p; p++) {
		if (*p == L'\t') {
			*p = L' ';
		}
	}

	WCHAR szItem[MAX_PATH + 160];
	wsprintf(szItem, L"%s:%d  %s", szName, static_cast<int>(iLine + 1), szText);
	LVITEM lvi{};
	lvi.mask = LVIF_TEXT;
	lvi.iItem = s_iSearchHitRows;
	lvi.pszText = szItem;
	if (ListView_InsertItem(hwndSearchResultsList, &lvi) >= 0) {
		s_iSearchHitRows++;
	}
}

// reveal the list, its title carries the count of the whole search
void TabSearchResultsShow(Sci_Position iTotal, int iFiles) noexcept {
	if (SearchResultsEnsureWindow() == false) {
		return;
	}
	WCHAR tchTotal[32];
	WCHAR tchFiles[32];
	WCHAR szFormat[MAX_PATH];
	WCHAR szTitle[MAX_PATH + 40];
	FormatNumber(tchTotal, iTotal);
	FormatNumber(tchFiles, iFiles);
	GetString(IDS_FIND_RESULTS, szFormat, COUNTOF(szFormat));
	wsprintf(szTitle, szFormat, tchTotal, tchFiles);
	SetWindowText(hwndSearchResults, szTitle);

	if (hwndSearchResultsList) {
		ListView_SetItemState(hwndSearchResultsList, 0, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
		ListView_EnsureVisible(hwndSearchResultsList, 0, FALSE);
	}
	SetWindowPos(hwndSearchResults, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
	ShowWindow(hwndSearchResults, SW_SHOWNA);
}

// the same list, but the count is files instead of tabs
static void TabSearchResultsShowFiles(Sci_Position iTotal, int iFiles) noexcept {
	if (SearchResultsEnsureWindow() == false) {
		return;
	}
	WCHAR tchTotal[32];
	WCHAR tchFiles[32];
	WCHAR szFormat[MAX_PATH];
	WCHAR szTitle[MAX_PATH + 40];
	FormatNumber(tchTotal, iTotal);
	FormatNumber(tchFiles, iFiles);
	GetString(IDS_FIND_FILES_RESULTS, szFormat, COUNTOF(szFormat));
	wsprintf(szTitle, szFormat, tchTotal, tchFiles);
	SetWindowText(hwndSearchResults, szTitle);

	if (hwndSearchResultsList) {
		ListView_SetItemState(hwndSearchResultsList, 0, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
		ListView_EnsureVisible(hwndSearchResultsList, 0, FALSE);
	}
	SetWindowPos(hwndSearchResults, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
	ShowWindow(hwndSearchResults, SW_SHOWNA);
}

//
// "find in files": scan a folder instead of the opened tabs
//
// The same list shows the hits. A file hit only stores its path and the line,
// because the file is usually not open at scan time; the jump opens it as a tab
// (or reuses the tab that already has it) and looks the pattern up again.
//

#define FIND_FILES_MAX_SIZE		(64*1024*1024)	// skip anything bigger than this
#define FIND_FILES_MAX_FILES	20000			// stop walking after this many files

static HWND s_hwndFindFilesScratch = nullptr;
static Sci_Position s_cpFindFilesHits = 0;

// a hidden Scintilla window, so the files are searched with exactly the same
// engine and flags as the opened documents
static HWND FindInFilesScratch() noexcept {
	if (s_hwndFindFilesScratch == nullptr) {
		s_hwndFindFilesScratch = CreateWindowEx(0, L"Scintilla", L"", WS_CHILD | WS_CLIPCHILDREN, 0, 0, 1, 1,
			hwndMain, nullptr, GetModuleHandle(nullptr), nullptr);
		if (s_hwndFindFilesScratch) {
			SendMessage(s_hwndFindFilesScratch, SCI_SETCODEPAGE, SC_CP_UTF8, 0);
		}
	}
	return s_hwndFindFilesScratch;
}

// read a file and hand back UTF-8 text; the caller frees the returned owner
static char *FindInFilesReadUtf8(LPCWSTR pszFile, char **ppText, DWORD *pcbText) noexcept {
	*ppText = nullptr;
	*pcbText = 0;

	HANDLE hFile = CreateFile(pszFile, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
		nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
	if (hFile == INVALID_HANDLE_VALUE) {
		return nullptr;
	}

	LARGE_INTEGER size{};
	if (GetFileSizeEx(hFile, &size) == FALSE || size.QuadPart <= 0 || size.QuadPart > FIND_FILES_MAX_SIZE) {
		CloseHandle(hFile);
		return nullptr;
	}
	const DWORD cbSize = static_cast<DWORD>(size.QuadPart);

	char *lpData = static_cast<char *>(NP2HeapAlloc(static_cast<size_t>(cbSize) + NP2_ENCODING_DETECTION_PADDING * 2 + 8));
	if (lpData == nullptr) {
		CloseHandle(hFile);
		return nullptr;
	}
	char *lpDataUTF8 = reinterpret_cast<char *>(NP2_align_up(reinterpret_cast<uintptr_t>(lpData), NP2_ENCODING_DETECTION_PADDING));
	DWORD cbRead = 0;
	const BOOL bRead = ReadFile(hFile, lpDataUTF8, cbSize, &cbRead, nullptr);
	CloseHandle(hFile);
	if (!bRead || cbRead == 0) {
		NP2HeapFree(lpData);
		return nullptr;
	}
	lpDataUTF8[cbRead] = '\0';

	int encodingFlag = EncodingFlag_None;
	const int iEncoding = EditDetermineEncoding(pszFile, lpDataUTF8, cbRead, &encodingFlag);
	if (encodingFlag & (EncodingFlag_Binary | EncodingFlag_Invalid)) {
		NP2HeapFree(lpData);
		return nullptr;
	}

	const UINT uFlags = mEncoding[iEncoding].uFlags;
	DWORD cbData = cbRead;
	char *lpText = lpDataUTF8;

	if (uFlags & NCP_UTF8) {
		if (uFlags & NCP_UTF8_SIGN) {
			lpText += 3;
			cbData -= 3;
		}
	} else if (uFlags & NCP_UNICODE) {
		LPCWSTR pszTextW = (uFlags & NCP_UNICODE_BOM) ? (reinterpret_cast<LPWSTR>(lpText) + 1) : reinterpret_cast<LPWSTR>(lpText);
		const DWORD cchTextW = (uFlags & NCP_UNICODE_BOM) ? (cbData / sizeof(WCHAR) - 1) : (cbData / sizeof(WCHAR));
		if ((uFlags & NCP_UNICODE_REVERSE) != 0 && encodingFlag != EncodingFlag_Reversed) {
			_swab(lpText, lpText, static_cast<int>(cbData));
		}
		const DWORD cbAlloc = (cchTextW + 1) * 4;
		char *lpNew = static_cast<char *>(NP2HeapAlloc(cbAlloc));
		if (lpNew == nullptr) {
			NP2HeapFree(lpData);
			return nullptr;
		}
		cbData = WideCharToMultiByte(CP_UTF8, 0, pszTextW, static_cast<int>(cchTextW), lpNew, static_cast<int>(cbAlloc) - 1, nullptr, nullptr);
		lpNew[cbData] = '\0';
		NP2HeapFree(lpData);
		lpData = lpNew;
		lpText = lpNew;
	} else if (uFlags & (NCP_8BIT | NCP_7BIT)) {
		const UINT uCodePage = mEncoding[iEncoding].uCodePage;
		char *lpNew = RecodeAsUTF8(lpText, &cbData, uCodePage, 0);
		NP2HeapFree(lpData);
		if (lpNew == nullptr) {
			return nullptr;
		}
		lpData = lpNew;
		lpText = lpNew;
	}

	*ppText = lpText;
	*pcbText = cbData;
	return lpData;
}

// append a hit of a file found on disk: the path and the line, plus its row
static void TabSearchHitAddFile(LPCWSTR pszPath, int iLine) noexcept {
	if (s_iSearchHitCount == s_iSearchHitCapacity) {
		const int iCapacity = s_iSearchHitCapacity ? s_iSearchHitCapacity * 2 : 256;
		TabSearchHit *p = static_cast<TabSearchHit *>(NP2HeapAlloc(static_cast<size_t>(iCapacity) * sizeof(TabSearchHit)));
		if (p == nullptr) {
			return;
		}
		if (s_pSearchHit) {
			memcpy(p, s_pSearchHit, static_cast<size_t>(s_iSearchHitCount) * sizeof(TabSearchHit));
			NP2HeapFree(s_pSearchHit);
		}
		s_pSearchHit = p;
		s_iSearchHitCapacity = iCapacity;
	}

	WCHAR *pszDup = static_cast<WCHAR *>(NP2HeapAlloc((lstrlen(pszPath) + 1) * sizeof(WCHAR)));
	if (pszDup == nullptr) {
		return;
	}
	lstrcpy(pszDup, pszPath);

	TabSearchHit &hit = s_pSearchHit[s_iSearchHitCount++];
	hit.iTab = -1;
	hit.pszPath = pszDup;
	hit.iLine = iLine;
	hit.cpMin = 0;
	hit.cpMax = 0;

	if (hwndSearchResultsList == nullptr || s_iSearchHitRows >= SEARCH_RESULTS_MAX_ROWS) {
		return;
	}

	// the text of that line, read back from the scratch buffer
	WCHAR szText[256] = L"";
	if (s_hwndFindFilesScratch) {
		const Sci_Position iLineStart = SendMessage(s_hwndFindFilesScratch, SCI_POSITIONFROMLINE, iLine, 0);
		const Sci_Position iLineEnd = SendMessage(s_hwndFindFilesScratch, SCI_GETLINEENDPOSITION, iLine, 0);
		const Sci_Position iLineLength = iLineEnd - iLineStart;
		if (iLineLength > 0) {
			char *pLine = static_cast<char *>(NP2HeapAlloc(static_cast<size_t>(iLineLength) + 1));
			if (pLine) {
				SendMessage(s_hwndFindFilesScratch, SCI_GETLINE, iLine, reinterpret_cast<LPARAM>(pLine));
				pLine[iLineLength] = '\0';
				const int cchWide = MultiByteToWideChar(CP_UTF8, 0, pLine,
					static_cast<int>(min(iLineLength, static_cast<Sci_Position>(COUNTOF(szText) - 1))), szText, COUNTOF(szText) - 1);
				if (cchWide > 0) {
					szText[cchWide] = L'\0';
					LPWSTR pszTrim = szText;
					while (*pszTrim == L' ' || *pszTrim == L'\t') {
						pszTrim++;
					}
					lstrcpyn(szText, pszTrim, COUNTOF(szText));
				}
				NP2HeapFree(pLine);
			}
		}
	}
	for (LPWSTR p = szText; *p; p++) {
		if (*p == L'\t') {
			*p = L' ';
		}
	}

	const int cchItem = lstrlen(pszPath) + lstrlen(szText) + 40;
	LPWSTR pszItem = static_cast<LPWSTR>(NP2HeapAlloc(static_cast<size_t>(cchItem) * sizeof(WCHAR)));
	if (pszItem == nullptr) {
		return;
	}
	wsprintf(pszItem, L"%s:%d  %s", pszPath, iLine + 1, szText);

	LVITEM lvi{};
	lvi.mask = LVIF_TEXT;
	lvi.iItem = s_iSearchHitRows;
	lvi.pszText = pszItem;
	if (ListView_InsertItem(hwndSearchResultsList, &lvi) >= 0) {
		s_iSearchHitRows++;
	}
	NP2HeapFree(pszItem);
}

// search the text currently in the scratch buffer, with the flags of the query
static void FindInFilesScanText(LPCWSTR pszFile, const char *pszText, DWORD cbText,
		const char *pszPattern, int iPatternLength, UINT uSearchFlags) noexcept {
	HWND hwnd = s_hwndFindFilesScratch;
	SendMessage(hwnd, SCI_CLEARALL, 0, 0);
	SendMessage(hwnd, SCI_APPENDTEXT, cbText, reinterpret_cast<LPARAM>(pszText));
	SendMessage(hwnd, SCI_SETSEARCHFLAGS, uSearchFlags, 0);

	const Sci_Position iLength = SendMessage(hwnd, SCI_GETLENGTH, 0, 0);
	Sci_Position cp = 0;
	while (cp < iLength) {
		SendMessage(hwnd, SCI_SETTARGETRANGE, cp, iLength);
		const Sci_Position iFound = SendMessage(hwnd, SCI_SEARCHINTARGET, iPatternLength, reinterpret_cast<LPARAM>(pszPattern));
		if (iFound < 0) {
			break;
		}
		const Sci_Position iEnd = SendMessage(hwnd, SCI_GETTARGETEND, 0, 0);
		const int iLine = static_cast<int>(SendMessage(hwnd, SCI_LINEFROMPOSITION, iFound, 0));
		s_cpFindFilesHits++;
		TabSearchHitAddFile(pszFile, iLine);
		// an empty match (e.g. "^" or "a*") would otherwise spin forever
		cp = (iEnd > iFound) ? iEnd : iFound + 1;
	}
}

static void FindInFilesScanDir(LPCWSTR pszDir, LPCWSTR pszFilter, bool bRecurse,
		const char *pszPattern, int iPatternLength, UINT uSearchFlags, int *piFiles, int *piScanned) noexcept {
	WCHAR szPattern[MAX_PATH];
	lstrcpyn(szPattern, pszDir, COUNTOF(szPattern));
	PathAppend(szPattern, L"*");

	WIN32_FIND_DATA fd;
	HANDLE hFind = FindFirstFile(szPattern, &fd);
	if (hFind == INVALID_HANDLE_VALUE) {
		return;
	}

	do {
		if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
			// do not descend into the stores of a version control system
			if (bRecurse && fd.cFileName[0] != L'.') {
				WCHAR szSubDir[MAX_PATH];
				lstrcpyn(szSubDir, pszDir, COUNTOF(szSubDir));
				PathAppend(szSubDir, fd.cFileName);
				FindInFilesScanDir(szSubDir, pszFilter, bRecurse, pszPattern, iPatternLength, uSearchFlags, piFiles, piScanned);
			}
			continue;
		}
		if (*piScanned >= FIND_FILES_MAX_FILES) {
			continue;
		}
		if (!PathMatchSpec(fd.cFileName, pszFilter)) {
			continue;
		}

		WCHAR szFile[MAX_PATH];
		lstrcpyn(szFile, pszDir, COUNTOF(szFile));
		PathAppend(szFile, fd.cFileName);
		(*piScanned)++;

		char *pszText = nullptr;
		DWORD cbText = 0;
		char *lpOwner = FindInFilesReadUtf8(szFile, &pszText, &cbText);
		if (lpOwner) {
			const Sci_Position iBefore = s_cpFindFilesHits;
			FindInFilesScanText(szFile, pszText, cbText, pszPattern, iPatternLength, uSearchFlags);
			if (s_cpFindFilesHits > iBefore) {
				(*piFiles)++;
			}
			NP2HeapFree(lpOwner);
		}
	} while (FindNextFile(hFind, &fd));
	FindClose(hFind);
}

// path of the active document, used as the default folder of "find in files"
bool TabGetActiveFilePath(LPWSTR pszPath, int cchPath) noexcept {
	if (s_iTabActive < 0 || s_iTabActive >= s_iTabCount || StrIsEmpty(s_tab[s_iTabActive].szFile)) {
		return false;
	}
	lstrcpyn(pszPath, s_tab[s_iTabActive].szFile, cchPath);
	return true;
}

// the folder counterpart of TabSearchFindAll()
void TabSearchFindInFiles(EditFindReplace &efr, LPCWSTR pszFolder, LPCWSTR pszFilter, bool bRecurse) noexcept {
	if (FindInFilesScratch() == nullptr) {
		return;
	}
	if (!efr.Prepare(FindReplaceStatus_FindUpdated)) {
		return;
	}
	if (StrIsEmpty(pszFolder) || PathIsDirectory(pszFolder) == FALSE) {
		return;
	}

	// the files are decoded to UTF-8, so the pattern has to be UTF-8 as well;
	// Prepare() produced it in the codepage of the active document
	if (s_pFindInFilesPattern) {
		NP2HeapFree(s_pFindInFilesPattern);
		s_pFindInFilesPattern = nullptr;
	}
	const UINT cpEdit = SciCall_GetCodePage();
	WCHAR *pszWide = static_cast<WCHAR *>(NP2HeapAlloc((static_cast<size_t>(efr.findTextLength) + 1) * sizeof(WCHAR)));
	if (pszWide == nullptr) {
		return;
	}
	int cchWide;
	if (cpEdit == SC_CP_UTF8) {
		cchWide = MultiByteToWideChar(CP_UTF8, 0, efr.szFind, static_cast<int>(efr.findTextLength), pszWide, static_cast<int>(efr.findTextLength));
	} else {
		cchWide = MultiByteToWideChar(cpEdit, 0, efr.szFind, static_cast<int>(efr.findTextLength), pszWide, static_cast<int>(efr.findTextLength));
	}
	if (cchWide <= 0) {
		NP2HeapFree(pszWide);
		return;
	}
	pszWide[cchWide] = L'\0';
	const int cbPattern = WideCharToMultiByte(CP_UTF8, 0, pszWide, cchWide, nullptr, 0, nullptr, nullptr);
	s_pFindInFilesPattern = static_cast<char *>(NP2HeapAlloc(static_cast<size_t>(cbPattern) + 1));
	if (s_pFindInFilesPattern == nullptr) {
		NP2HeapFree(pszWide);
		return;
	}
	WideCharToMultiByte(CP_UTF8, 0, pszWide, cchWide, s_pFindInFilesPattern, cbPattern, nullptr, nullptr);
	s_pFindInFilesPattern[cbPattern] = '\0';
	NP2HeapFree(pszWide);
	s_iFindInFilesMask = static_cast<int>(efr.searchFlags);

	WCHAR szFilter[MAX_PATH];
	if (StrNotEmpty(pszFilter)) {
		lstrcpyn(szFilter, pszFilter, COUNTOF(szFilter));
	} else {
		lstrcpy(szFilter, L"*.*");
	}

	TabSearchResultsClear();
	s_cpFindFilesHits = 0;

	int iFiles = 0;
	int iScanned = 0;
	const HCURSOR hcurOld = SetCursor(LoadCursor(nullptr, IDC_WAIT));
	FindInFilesScanDir(pszFolder, szFilter, bRecurse, s_pFindInFilesPattern, cbPattern, efr.searchFlags, &iFiles, &iScanned);
	SetCursor(hcurOld);

	if (s_cpFindFilesHits > 0) {
		TabSearchResultsShowFiles(s_cpFindFilesHits, iFiles);
	} else {
		InfoBoxWarn(MB_OK, L"MsgNotFound", IDS_NOTFOUND);
	}
}

//=============================================================================
//
// Directory sidebar (P0-2)
//
// A left docked list of the files sitting next to the active document. It is a
// plain child ListView owned by the main window, so hiding it gives the editor
// the full width back and nothing else in the layout has to change.
//
static constexpr int SidebarMaxItems = 2048;
static LPWSTR s_pSidebarPath[SidebarMaxItems];
// width limits of the docked panes, in 96 dpi units
static constexpr int SidebarMinWidth96 = 120;
static constexpr int SidebarMaxWidth96 = 600;
static constexpr int PreviewMinWidth96 = 200;
// the pane is only bounded by the window itself; this cap just keeps a stored
// width from a huge monitor sane on a small one
static constexpr int PreviewMaxWidth96 = 8000;
// the editor keeps at least this much room while the preview is dragged, so the
// splitter can never squeeze it out of reach
static constexpr int EditorMinWidth96 = 160;
// the grab gutter between a pane and the editor; MsgSize() lays it out and both
// width limits below have to leave room for it
static constexpr int PaneSplitterWidth96 = 8;

// Splitter between two docked panes: a thin, cursor shaping child window
// instead of hit testing inside the editor, which would steal the clicks
// meant for text selection.  The pane it resizes is recorded in its window id.
static HWND hwndPaneDragging = nullptr;
static int iPaneDragOffset = 0;
static int iPaneDragAnchorX = 0;

// which pane a splitter resizes: its window id is the control id of that pane
static bool PaneIsSidebar(HWND hwndSplitter) noexcept {
	return GetWindowLongPtr(hwndSplitter, GWLP_ID) == IDC_SIDEBAR;
}

static void PaneSetWidth(HWND hwndSplitter, int cxWanted) noexcept {
	RECT rcClient{};
	GetClientRect(hwndMain, &rcClient);
	const int cxClient = static_cast<int>(rcClient.right);
	const UINT dpi = GetWindowDPI(hwndMain);
	// a dragged pane may take everything but a narrow editor strip: capping it at a
	// fraction of the window left the splitter stuck well before the pane was as
	// wide as the user wanted it
	const int cxMinEditor = MulDiv(EditorMinWidth96, static_cast<int>(dpi), 96);
	const bool bSidebar = PaneIsSidebar(hwndSplitter);
	const int cxOther = bSidebar ? (bPreviewVisible && !bPreviewOnly ? iPreviewWidth : 0) : (bSidebarVisible ? iSidebarWidth : 0);
	int cxMax = cxClient - cxOther - cxMinEditor - MulDiv(PaneSplitterWidth96, static_cast<int>(dpi), 96);
	if (bSidebar) {
		cxMax = min(cxMax, MulDiv(SidebarMaxWidth96, static_cast<int>(dpi), 96));
		cxWanted = clamp(cxWanted, MulDiv(SidebarMinWidth96, static_cast<int>(dpi), 96), max(cxMax, MulDiv(SidebarMinWidth96, static_cast<int>(dpi), 96)));
		iSidebarWidth = cxWanted;
		iSidebarWidth96 = MulDiv(cxWanted, 96, static_cast<int>(dpi));
	} else {
		cxMax = min(cxMax, MulDiv(PreviewMaxWidth96, static_cast<int>(dpi), 96));
		cxWanted = clamp(cxWanted, MulDiv(PreviewMinWidth96, static_cast<int>(dpi), 96), max(cxMax, MulDiv(PreviewMinWidth96, static_cast<int>(dpi), 96)));
		iPreviewWidth = cxWanted;
		iPreviewWidth96 = MulDiv(cxWanted, 96, static_cast<int>(dpi));
	}
	MsgSize(hwndMain, SIZE_RESTORED, MAKELPARAM(cxClient, static_cast<int>(rcClient.bottom)));
}

static void PaneBeginDrag(HWND hwndSplitter, int xClient) noexcept {
	RECT rcClient{};
	GetClientRect(hwndMain, &rcClient);
	hwndPaneDragging = hwndSplitter;
	const int xEdge = PaneIsSidebar(hwndSplitter) ? iSidebarWidth : (static_cast<int>(rcClient.right) - iPreviewWidth);
	iPaneDragOffset = xEdge - xClient;
	// A press on the gutter without any movement is a click, not a drag: the grabbed
	// point would otherwise become the new edge and the pane would jump to wherever
	// the gutter happened to be, which reads as the pane resizing itself.
	iPaneDragAnchorX = xClient;
}

static void PaneDragTo(HWND hwndSplitter, int xClient) noexcept {
	RECT rcClient{};
	GetClientRect(hwndMain, &rcClient);
	if (abs(xClient - iPaneDragAnchorX) < 3) {
		return;
	}
	const int xEdge = xClient + iPaneDragOffset;
	if (PaneIsSidebar(hwndSplitter)) {
		PaneSetWidth(hwndSplitter, xEdge);
	} else {
		PaneSetWidth(hwndSplitter, static_cast<int>(rcClient.right) - xEdge);
	}
}

static void PaneEndDrag(HWND hwndSplitter) noexcept {
	hwndPaneDragging = nullptr;
	if (GetCapture() == hwndSplitter) {
		ReleaseCapture();
	}
	if (PaneIsSidebar(hwndSplitter)) {
		IniSetInt(INI_SECTION_NAME_SETTINGS, L"SidebarWidth", iSidebarWidth96);
	} else {
		IniSetInt(INI_SECTION_NAME_SETTINGS, L"PreviewWidth", iPreviewWidth96);
	}
}

static LRESULT CALLBACK PaneSplitterProc(HWND hwnd, UINT umsg, WPARAM wParam, LPARAM lParam) noexcept {
	switch (umsg) {
	case WM_SETCURSOR:
		SetCursor(LoadCursor(nullptr, IDC_SIZEWE));
		return TRUE;
	case WM_ERASEBKGND:
		return 1;
	case WM_PAINT: {
		// the gutter is painted rather than left transparent: an unpainted child
		// window shows whatever stale pixels the parent had there
		PAINTSTRUCT ps{};
		HDC hdc = BeginPaint(hwnd, &ps);
		RECT rc{};
		GetClientRect(hwnd, &rc);
		const bool bDark = DarkMode_IsActive() != FALSE;
		HBRUSH hbr = CreateSolidBrush(bDark ? RGB(0x2D, 0x2D, 0x2D) : GetSysColor(COLOR_BTNFACE));
		FillRect(hdc, &rc, hbr);
		DeleteObject(hbr);
		// a hairline down the middle, so the gutter reads as a divider
		RECT rcLine{ (rc.right - 1) / 2, rc.top, (rc.right - 1) / 2 + 1, rc.bottom };
		hbr = CreateSolidBrush(bDark ? RGB(0x3F, 0x3F, 0x3F) : GetSysColor(COLOR_BTNSHADOW));
		FillRect(hdc, &rcLine, hbr);
		DeleteObject(hbr);
		EndPaint(hwnd, &ps);
		return 0;
	}
	case WM_LBUTTONDOWN: {
		// keep the grabbed point of the pane edge under the cursor while dragging
		POINT ptDown{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
		ClientToScreen(hwnd, &ptDown);
		ScreenToClient(hwndMain, &ptDown);
		PaneBeginDrag(hwnd, ptDown.x);
		SetCapture(hwnd);
		return 0;
	}
	case WM_MOUSEMOVE:
		if (GetCapture() == hwnd) {
			POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
			ClientToScreen(hwnd, &pt);
			ScreenToClient(hwndMain, &pt);
			PaneDragTo(hwnd, pt.x);
			return 0;
		}
		break;
	case WM_LBUTTONUP:
		if (GetCapture() == hwnd) {
			PaneEndDrag(hwnd);
			return 0;
		}
		break;
	}
	return DefWindowProcW(hwnd, umsg, wParam, lParam);
}

static HWND PaneCreateSplitter(HWND *phwndSplitter, int idPane) noexcept {
	if (*phwndSplitter != nullptr) {
		return *phwndSplitter;
	}
	const HINSTANCE hInstance = GetWindowInstance(hwndMain);
	WNDCLASSEX wc{};
	wc.cbSize = sizeof(WNDCLASSEX);
	wc.lpfnWndProc = PaneSplitterProc;
	wc.hInstance = hInstance;
	wc.hCursor = LoadCursor(nullptr, IDC_SIZEWE);
	wc.lpszClassName = L"Notepad5PaneSplitter";
	RegisterClassExW(&wc);	// fails when it is already registered, which is fine
	*phwndSplitter = CreateWindowExW(0, L"Notepad5PaneSplitter", L"", WS_CHILD,
		0, 0, 0, 0, hwndMain, reinterpret_cast<HMENU>(static_cast<INT_PTR>(idPane)), hInstance, nullptr);
	return *phwndSplitter;
}

static void SidebarCreateSplitter() noexcept {
	PaneCreateSplitter(&hwndSidebarSplitter, IDC_SIDEBAR);
}

//-------------------------------------------------------------------------
// A caption strip above each docked pane: the pane name on the left and a
// close glyph on the right.  It is painted by hand so it follows the theme
// without pulling in a themed control, and clicking the glyph is the same
// thing as unchecking the pane in the View menu.
static HWND hwndSidebarHeader = nullptr;
static HWND hwndPreviewHeader = nullptr;
// which header the cursor is over, so the close glyph can light up
static HWND hwndPaneHeaderHot = nullptr;

static int PaneHeaderHeight() noexcept {
	return MulDiv(24, static_cast<int>(GetWindowDPI(hwndMain)), 96);
}

static void PaneHeaderCloseRect(HWND hwnd, RECT *prcClose) noexcept {
	RECT rc{};
	GetClientRect(hwnd, &rc);
	const int dpi = static_cast<int>(GetWindowDPI(hwnd));
	const int size = MulDiv(18, dpi, 96);
	prcClose->right = rc.right - MulDiv(4, dpi, 96);
	prcClose->left = prcClose->right - size;
	const int mid = (rc.top + rc.bottom) / 2;
	prcClose->top = mid - size / 2;
	prcClose->bottom = prcClose->top + size;
}

static void PaneHeaderPaint(HWND hwnd, HDC hdc) noexcept {
	RECT rc{};
	GetClientRect(hwnd, &rc);
	const int dpi = static_cast<int>(GetWindowDPI(hwnd));
	const bool bDark = DarkMode_IsActive() != FALSE;
	const COLORREF crBack = bDark ? RGB(0x2D, 0x2D, 0x2D) : GetSysColor(COLOR_BTNFACE);
	const COLORREF crText = bDark ? RGB(0xD6, 0xD6, 0xD6) : GetSysColor(COLOR_BTNTEXT);
	const COLORREF crLine = bDark ? RGB(0x3F, 0x3F, 0x3F) : GetSysColor(COLOR_BTNSHADOW);

	{
		HBRUSH hbr = CreateSolidBrush(crBack);
		FillRect(hdc, &rc, hbr);
		DeleteObject(hbr);
	}
	{
		// hairline under the caption, matching the splitter colour family
		RECT rcLine{ rc.left, rc.bottom - 1, rc.right, rc.bottom };
		HBRUSH hbr = CreateSolidBrush(crLine);
		FillRect(hdc, &rcLine, hbr);
		DeleteObject(hbr);
	}

	const int idPane = static_cast<int>(GetWindowLongPtr(hwnd, GWLP_ID));
	WCHAR szTitle[64] = L"";
	lstrcpy(szTitle, (idPane == IDC_SIDEBAR) ? L"Explorer" : L"Preview");
	GetString((idPane == IDC_SIDEBAR) ? IDS_PANE_SIDEBAR_TITLE : IDS_PANE_PREVIEW_TITLE, szTitle, COUNTOF(szTitle));

	SetBkMode(hdc, TRANSPARENT);
	SetTextColor(hdc, crText);
	HFONT hfont = (s_hTabFont != nullptr) ? s_hTabFont : static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
	HGDIOBJ hOldFont = SelectObject(hdc, hfont);
	RECT rcText{ rc.left + MulDiv(10, dpi, 96), rc.top, rc.right - MulDiv(28, dpi, 96), rc.bottom - 1 };
	DrawTextW(hdc, szTitle, -1, &rcText, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);

	RECT rcClose{};
	PaneHeaderCloseRect(hwnd, &rcClose);
	if (hwndPaneHeaderHot == hwnd) {
		HBRUSH hbr = CreateSolidBrush(bDark ? RGB(0x3E, 0x3E, 0x3E) : GetSysColor(COLOR_HIGHLIGHT));
		FillRect(hdc, &rcClose, hbr);
		DeleteObject(hbr);
		SetTextColor(hdc, bDark ? RGB(0xEE, 0xEE, 0xEE) : GetSysColor(COLOR_HIGHLIGHTTEXT));
	}
	SetTextColor(hdc, (bDark && hwndPaneHeaderHot == hwnd) ? RGB(0xEE, 0xEE, 0xEE) : crText);
	DrawTextW(hdc, L"\u00D7", -1, &rcClose, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
	SelectObject(hdc, hOldFont);
}

static LRESULT CALLBACK PaneHeaderProc(HWND hwnd, UINT umsg, WPARAM wParam, LPARAM lParam) noexcept {
	switch (umsg) {
	case WM_ERASEBKGND:
		return 1;
	case WM_PAINT: {
		PAINTSTRUCT ps{};
		HDC hdc = BeginPaint(hwnd, &ps);
		if (hdc != nullptr) {
			PaneHeaderPaint(hwnd, hdc);
		}
		EndPaint(hwnd, &ps);
		return 0;
	}
	case WM_SETTINGCHANGE:
	case WM_SYSCOLORCHANGE:
		InvalidateRect(hwnd, nullptr, TRUE);
		break;
	case WM_MOUSEMOVE: {
		// ask for a leave notification so the glyph highlight can be dropped again
		TRACKMOUSEEVENT tme{};
		tme.dwFlags = TME_LEAVE;
		tme.hwndTrack = hwnd;
		TrackMouseEvent(&tme);
		if (hwndPaneHeaderHot != hwnd) {
			hwndPaneHeaderHot = hwnd;
			InvalidateRect(hwnd, nullptr, TRUE);
		}
		break;
	}
	case WM_MOUSELEAVE: {
		if (hwndPaneHeaderHot == hwnd) {
			hwndPaneHeaderHot = nullptr;
			InvalidateRect(hwnd, nullptr, TRUE);
		}
		break;
	}
	case WM_LBUTTONDOWN: {
		RECT rcClose{};
		PaneHeaderCloseRect(hwnd, &rcClose);
		POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
		if (PtInRect(&rcClose, pt)) {
			const int idPane = static_cast<int>(GetWindowLongPtr(hwnd, GWLP_ID));
			SendMessage(hwndMain, WM_COMMAND,
						MAKEWPARAM((idPane == IDC_SIDEBAR) ? IDM_VIEW_SIDEBAR : IDM_VIEW_MARKDOWN_PREVIEW, 0), 0);
		}
		return 0;
	}
	case WM_SETCURSOR:
		SetCursor(LoadCursor(nullptr, IDC_ARROW));
		return TRUE;
	}
	return DefWindowProcW(hwnd, umsg, wParam, lParam);
}

static HWND PaneCreateHeader(HWND *phwndHeader, int idPane) noexcept {
	if (*phwndHeader != nullptr) {
		return *phwndHeader;
	}
	const HINSTANCE hInstance = GetWindowInstance(hwndMain);
	WNDCLASSEX wc{};
	wc.cbSize = sizeof(WNDCLASSEX);
	wc.lpfnWndProc = PaneHeaderProc;
	wc.hInstance = hInstance;
	wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
	wc.lpszClassName = L"Notepad5PaneHeader";
	RegisterClassExW(&wc);	// already registered is fine
	*phwndHeader = CreateWindowExW(0, L"Notepad5PaneHeader", L"", WS_CHILD | WS_CLIPSIBLINGS, 0, 0, 0, 0, hwndMain,
		reinterpret_cast<HMENU>(static_cast<INT_PTR>(idPane)), hInstance, nullptr);
	return *phwndHeader;
}

static void SidebarClearItems() noexcept {
	for (int i = 0; i < SidebarMaxItems; i++) {
		if (s_pSidebarPath[i] != nullptr) {
			NP2HeapFree(s_pSidebarPath[i]);
			s_pSidebarPath[i] = nullptr;
		}
	}
	if (hwndSidebar != nullptr) {
		SendMessage(hwndSidebar, LVM_DELETEALLITEMS, 0, 0);
	}
}

static void SidebarApplyTheme() noexcept {
	if (hwndSidebar == nullptr) {
		return;
	}
	// DarkMode_InitFileListView() inserts its own unpadded column, which leaves the
	// list with two columns and every item's text hidden inside the 10 px first one
	ListView_SetExtendedListViewStyle(hwndSidebar, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_LABELTIP);
	const bool bDark = DarkMode_IsActive() != FALSE;
	const LPCWSTR theme = bDark ? L"DarkMode_Explorer" : L"Explorer";
	SetWindowTheme(hwndSidebar, theme, nullptr);
	// Colours are always written, not only in dark mode: the list keeps the last
	// palette it was given, so switching dark -> light used to leave a black panel
	// inside a white window.
	if (bDark) {
		ListView_SetTextColor(hwndSidebar, RGB(0xDE, 0xDE, 0xDE));
		ListView_SetTextBkColor(hwndSidebar, RGB(0x29, 0x29, 0x29));
		ListView_SetBkColor(hwndSidebar, RGB(0x29, 0x29, 0x29));
	} else {
		ListView_SetTextColor(hwndSidebar, GetSysColor(COLOR_WINDOWTEXT));
		ListView_SetTextBkColor(hwndSidebar, GetSysColor(COLOR_WINDOW));
		ListView_SetBkColor(hwndSidebar, GetSysColor(COLOR_WINDOW));
	}
	if (HWND hwndTip = ListView_GetToolTips(hwndSidebar)) {
		SetWindowTheme(hwndTip, theme, nullptr);
	}
}

static bool SidebarEnsureWindow() noexcept {
	if (hwndSidebar != nullptr) {
		return true;
	}
	const UINT dpi = GetWindowDPI(hwndMain);
	iSidebarWidth = MulDiv(iSidebarWidth96, static_cast<int>(dpi), 96);
	hwndSidebar = CreateWindowEx(0, WC_LISTVIEW, L"",
		WS_CHILD | WS_CLIPCHILDREN | LVS_REPORT | LVS_NOCOLUMNHEADER | LVS_SINGLESEL
			| LVS_SHOWSELALWAYS | LVS_SORTASCENDING,
		0, 0, 0, 0, hwndMain,
		reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_SIDEBAR)), GetWindowInstance(hwndMain), nullptr);
	if (hwndSidebar == nullptr) {
		return false;
	}
	SidebarApplyTheme();
	LVCOLUMN column{};
	column.mask = LVCF_WIDTH | LVCF_TEXT;
	column.cx = MulDiv(200, static_cast<int>(dpi), 96);
	column.pszText = const_cast<LPWSTR>(L"");
	SendMessage(hwndSidebar, LVM_INSERTCOLUMN, 0, AsInteger<LPARAM>(&column));
	SidebarCreateSplitter();
	PaneCreateHeader(&hwndSidebarHeader, IDC_SIDEBAR);
	return true;
}

static void SidebarRefresh() noexcept {
	if (hwndSidebar == nullptr || !bSidebarVisible) {
		return;
	}
	SidebarClearItems();

	WCHAR szPath[MAX_PATH];
	if (!TabGetActiveFilePath(szPath, COUNTOF(szPath))) {
		if (GetCurrentDirectory(COUNTOF(szPath), szPath) == 0) {
			return;
		}
	} else {
		PathRemoveFileSpec(szPath);
	}
	if (!PathIsDirectory(szPath)) {
		return;
	}

	WCHAR szActive[MAX_PATH] = L"";
	if (!TabGetActiveFilePath(szActive, COUNTOF(szActive))) {
		szActive[0] = L'\0';
	}

	WCHAR szPattern[MAX_PATH];
	lstrcpyn(szPattern, szPath, COUNTOF(szPattern));
	PathAppend(szPattern, L"*");

	WIN32_FIND_DATA fd{};
	HANDLE hFind = FindFirstFile(szPattern, &fd);
	int iItem = 0;
	int iActiveItem = -1;
	if (hFind != INVALID_HANDLE_VALUE) {
		do {
			if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
				continue;
			}
			if (iItem >= SidebarMaxItems) {
				break;
			}
			LVITEM item{};
			item.mask = LVIF_TEXT;
			item.iItem = iItem;
			item.pszText = fd.cFileName;
			if (SendMessage(hwndSidebar, LVM_INSERTITEM, 0, AsInteger<LPARAM>(&item)) == static_cast<LRESULT>(-1)) {
				break;
			}
			WCHAR szFull[MAX_PATH];
			lstrcpyn(szFull, szPath, COUNTOF(szFull));
			PathAppend(szFull, fd.cFileName);
			const int cch = lstrlen(szFull) + 1;
			LPWSTR pszCopy = static_cast<LPWSTR>(NP2HeapAlloc(static_cast<size_t>(cch) * sizeof(WCHAR)));
			if (pszCopy == nullptr) {
				break;
			}
			lstrcpyn(pszCopy, szFull, cch);
			s_pSidebarPath[iItem] = pszCopy;
			if (szActive[0] != L'\0' && StrCmpIW(szActive, szFull) == 0) {
				iActiveItem = iItem;
			}
			iItem++;
		} while (FindNextFile(hFind, &fd));
		FindClose(hFind);
	}

	if (iActiveItem >= 0) {
		ListView_SetItemState(hwndSidebar, iActiveItem, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
		SendMessage(hwndSidebar, LVM_ENSUREVISIBLE, iActiveItem, FALSE);
	}
}

static void SidebarOpenSelected() noexcept {
	if (hwndSidebar == nullptr) {
		return;
	}
	const int iItem = ListView_GetNextItem(hwndSidebar, -1, LVNI_SELECTED);
	if (iItem < 0 || iItem >= SidebarMaxItems || s_pSidebarPath[iItem] == nullptr) {
		return;
	}
	FileLoad(FileLoadFlag_Default, s_pSidebarPath[iItem]);
	SidebarRefresh();
}

static void SidebarShow(bool bShow) noexcept {
	if (bShow) {
		if (!SidebarEnsureWindow()) {
			return;
		}
		bSidebarVisible = true;
		IniSetInt(INI_SECTION_NAME_SETTINGS, L"SidebarVisible", 1);
		SidebarRefresh();
		ShowWindow(hwndSidebar, SW_SHOWNA);
		if (hwndSidebarHeader != nullptr) {
			ShowWindow(hwndSidebarHeader, SW_SHOWNA);
		}
	} else {
		bSidebarVisible = false;
		IniSetInt(INI_SECTION_NAME_SETTINGS, L"SidebarVisible", 0);
		if (hwndSidebar != nullptr) {
			ShowWindow(hwndSidebar, SW_HIDE);
		}
		if (hwndSidebarHeader != nullptr) {
			ShowWindow(hwndSidebarHeader, SW_HIDE);
		}
	}
	RECT rc{};
	GetClientRect(hwndMain, &rc);
	MsgSize(hwndMain, SIZE_RESTORED, MAKELPARAM(static_cast<int>(rc.right), static_cast<int>(rc.bottom)));
	UpdateToolbar();
	UpdateStatusbar();
	InvalidateRect(hwndMain, nullptr, TRUE);
}

//=============================================================================
//
// Markdown preview (P1)
//
// A right docked, read only Scintilla window. The Markdown source is parsed by
// md4c (vendored under md4c/, CommonMark + GFM tables/strikethrough/task lists)
// and laid out as text with style runs by src/MarkdownPreview.cpp, so the pane
// follows the UI theme and needs no browser, no extra DLL and no HTML view.
//
// SCI_STYLESETFONT wants the face name as UTF-8, not as a wide string: handing
// it a WCHAR pointer truncates the name at the first NUL byte, so the pane ended
// up on a substitute font whose CJK advance and line height did not match the
// editor.
// Character set of the style the editor paints with. GDI picks the CJK face for a
// Latin-only font through font linking, and the linked face follows the character
// set: with the ANSI default the pane fell back to a thin, wide-advance CJK font
// that did not match the editor next to it.
static int s_iPreviewCharset = DEFAULT_CHARSET;

// Pad the preview's line box to the editor's pitch: the editor may carry extra
// ascent/descent, and without them each preview line was 2 px shorter, so
// full-width CJK glyphs filled the box and neighbouring lines looked glued
// together. Cheap to call often: it only touches the view when the editor's
// line height actually changed.
static void PreviewSyncLineHeight() noexcept {
	static int s_cyEditApplied = -1;
	const int cyEdit = static_cast<int>(SendMessage(hwndEdit, SCI_TEXTHEIGHT, 0, 0));
	if (cyEdit <= 0 || cyEdit == s_cyEditApplied) {
		return;
	}
	s_cyEditApplied = cyEdit;
	// SCI_SETEXTRAASCENT/SCI_SETEXTRADESCENT take the value in wParam
	SendMessage(hwndPreview, SCI_SETEXTRAASCENT, 0, 0);
	SendMessage(hwndPreview, SCI_SETEXTRADESCENT, 0, 0);
	const int cyPrev = static_cast<int>(SendMessage(hwndPreview, SCI_TEXTHEIGHT, 0, 0));
	const int cyPad = cyEdit - cyPrev;
	if (cyPad > 0) {
		SendMessage(hwndPreview, SCI_SETEXTRAASCENT, cyPad / 2, 0);
		SendMessage(hwndPreview, SCI_SETEXTRADESCENT, cyPad - cyPad / 2, 0);
	}
}

// The pane must also follow the editor's zoom level. It used to keep its own
// 100%, so a document viewed at 130% had a preview that looked one size smaller
// no matter what font the settings said.
static void PreviewSyncZoom() noexcept {
	static int s_iZoomApplied = -1;
	const int iZoom = SciCall_GetZoom();
	if (iZoom <= 0 || iZoom == s_iZoomApplied) {
		return;
	}
	s_iZoomApplied = iZoom;
	SendMessage(hwndPreview, SCI_SETZOOM, iZoom, 0);
}

// Keep the pane in step with the editor while scrolling. The mapping has to be
// proportional: the preview is a re-rendered, re-flowed document, so line 100 on
// the left and line 100 on the right are not the same content.
static bool s_bPreviewSyncScroll = true;

// Rebuilding the pane in place is not one repaint but several: the clear paints an
// empty document, the append leaves the caret at the end (the view jumps to the
// bottom) and the caret reset jumps back to the top. Each of those is a frame the
// user sees, which is what made typing flash. Paint is switched off for the whole
// rebuild and the pane is repainted exactly once at the end.
static bool s_bPreviewFrozen = false;

// the hint shown for an empty or non-Markdown document: remembering which one is in
// the pane keeps an unchanged hint from being rebuilt on every keystroke
static const char *s_szHintApplied = nullptr;
static int s_cchHintApplied = 0;

static void PreviewFreeze(bool bFreeze) noexcept {
	if (hwndPreview == nullptr) {
		return;
	}
	if (bFreeze) {
		if (!s_bPreviewFrozen) {
			s_bPreviewFrozen = true;
			SendMessage(hwndPreview, WM_SETREDRAW, FALSE, 0);
		}
	} else if (s_bPreviewFrozen) {
		s_bPreviewFrozen = false;
		SendMessage(hwndPreview, WM_SETREDRAW, TRUE, 0);
		// nothing to erase: Scintilla paints its own background in full
		InvalidateRect(hwndPreview, nullptr, FALSE);
	}
}

static void PreviewSyncScroll() noexcept {
	if (hwndPreview == nullptr || !bPreviewVisible || !s_bPreviewSyncScroll) {
		return;
	}
	const int iLines = static_cast<int>(SendMessage(hwndEdit, SCI_GETLINECOUNT, 0, 0));
	const int iPrevLines = static_cast<int>(SendMessage(hwndPreview, SCI_GETLINECOUNT, 0, 0));
	if (iLines <= 1 || iPrevLines <= 1) {
		return;
	}
	const int iFirst = static_cast<int>(SendMessage(hwndEdit, SCI_GETFIRSTVISIBLELINE, 0, 0));
	const long long iTarget = static_cast<long long>(iFirst) * iPrevLines / iLines;
	const int iPrevFirst = iTarget >= iPrevLines - 1 ? iPrevLines - 1 : static_cast<int>(iTarget);
	if (iPrevFirst != static_cast<int>(SendMessage(hwndPreview, SCI_GETFIRSTVISIBLELINE, 0, 0))) {
		SendMessage(hwndPreview, SCI_SETFIRSTVISIBLELINE, iPrevFirst, 0);
		// a programmatic scroll blits instead of repainting, which would leave the painted
		// table grid behind at the old offset
		if (!s_bPreviewFrozen) {
			RedrawWindow(hwndPreview, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW | RDW_NOERASE);
		}
	}
}

static void PreviewSetStyle(int iStyle, int iPt, bool bBold, bool bItalic,
	COLORREF crFore, COLORREF crBack, const char *pszFont, bool bUnderline = false) noexcept {
	SendMessage(hwndPreview, SCI_STYLESETFONT, iStyle, AsInteger<LPARAM>(pszFont));
	SendMessage(hwndPreview, SCI_STYLESETSIZE, iStyle, iPt);
	SendMessage(hwndPreview, SCI_STYLESETCHARACTERSET, iStyle, s_iPreviewCharset);
	SendMessage(hwndPreview, SCI_STYLESETBOLD, iStyle, bBold);
	SendMessage(hwndPreview, SCI_STYLESETITALIC, iStyle, bItalic);
	SendMessage(hwndPreview, SCI_STYLESETFORE, iStyle, static_cast<LPARAM>(crFore));
	SendMessage(hwndPreview, SCI_STYLESETBACK, iStyle, static_cast<LPARAM>(crBack));
	SendMessage(hwndPreview, SCI_STYLESETUNDERLINE, iStyle, bUnderline);
	SendMessage(hwndPreview, SCI_STYLESETEOLFILLED, iStyle, 1);
}

// Whether the face can draw CJK on its own. Scintilla falls back to another face
// for the missing script, and the face it ends up with is not the same in both
// panes: the editor got a compact, correctly sized CJK face through GDI font
// linking while the preview got a much larger one, so the same文字 looked
// bigger and looser in the preview than in the editor.
static bool PreviewFaceHasCjk(const WCHAR *pszFace) noexcept {
	if (pszFace == nullptr || pszFace[0] == L'\0') {
		return false;
	}
	bool bHas = false;
	HDC hdc = GetDC(nullptr);
	if (hdc != nullptr) {
		LOGFONTW lf{};
		lf.lfHeight = -12;
		lf.lfCharSet = DEFAULT_CHARSET;
		lstrcpyn(lf.lfFaceName, pszFace, COUNTOF(lf.lfFaceName));
		HFONT hfont = CreateFontIndirectW(&lf);
		if (hfont != nullptr) {
			HGDIOBJ hold = SelectObject(hdc, hfont);
			const WCHAR chCjk = L'\x4E2D';
			WORD gi = 0;
			if (GetGlyphIndicesW(hdc, &chCjk, 1, &gi, GGI_MARK_NONEXISTING_GLYPHS) != GDI_ERROR) {
				bHas = gi != 0xFFFF;
			}
			SelectObject(hdc, hold);
			DeleteObject(hfont);
		}
		ReleaseDC(nullptr, hdc);
	}
	return bHas;
}

static void PreviewSetupStyles() noexcept {
	if (hwndPreview == nullptr || hwndEdit == nullptr) {
		return;
	}	// Take the font from the style the editor actually paints the text with, not
	// just from STYLE_DEFAULT: the current lexer may override it, and the "Default
	// Code Font" dialog rewrites the lexer styles rather than the default one.
	WCHAR szFace[LF_FACESIZE] = L"";
	char szUtf8[LF_FACESIZE] = "";
	int iStyleText = STYLE_DEFAULT;
	{
		const Sci_Position posCaret = static_cast<Sci_Position>(SciCall_GetCurrentPos());
		const int iStyleAt = static_cast<int>(SendMessage(hwndEdit, SCI_GETSTYLEINDEXAT, posCaret, 0));
		if (iStyleAt > 0 && iStyleAt < static_cast<int>(STYLE_MAX)) {
			iStyleText = iStyleAt;
		}
	}
	SendMessage(hwndEdit, SCI_STYLEGETFONT, iStyleText, AsInteger<LPARAM>(szUtf8));
	MultiByteToWideChar(CP_UTF8, 0, szUtf8, -1, szFace, COUNTOF(szFace));
	if (szFace[0] == L'\0') {
		SendMessage(hwndEdit, SCI_STYLEGETFONT, STYLE_DEFAULT, AsInteger<LPARAM>(szUtf8));
		MultiByteToWideChar(CP_UTF8, 0, szUtf8, -1, szFace, COUNTOF(szFace));
	}
	if (szFace[0] == L'\0') {
		lstrcpyn(szFace, L"Segoe UI", COUNTOF(szFace));
	}
	// The pane must render CJK at the editor's size. A Latin-only editor face
	// leaves both panes to their own fallback face, and the preview's fallback is
	// visibly larger, so use a CJK UI face there instead.
	if (!PreviewFaceHasCjk(szFace)) {
		lstrcpyn(szFace, L"Microsoft YaHei UI", COUNTOF(szFace));
		if (!PreviewFaceHasCjk(szFace)) {
			lstrcpyn(szFace, L"Microsoft YaHei", COUNTOF(szFace));
		}
	}
	int iPt = static_cast<int>(SendMessage(hwndEdit, SCI_STYLEGETSIZE, iStyleText, 0));
	if (iPt < 6 || iPt > 48) {
		iPt = static_cast<int>(SendMessage(hwndEdit, SCI_STYLEGETSIZE, STYLE_DEFAULT, 0));
	}
	if (iPt < 6 || iPt > 48) {
		iPt = 11;
	}
	s_iPreviewCharset = static_cast<int>(SendMessage(hwndEdit, SCI_STYLEGETCHARACTERSET, iStyleText, 0));
	const int iPtDim = max(9, iPt * 9 / 10);

	// face name in UTF-8 for SCI_STYLESETFONT, empty name falls back below
	char szFaceUtf8[LF_FACESIZE * 4] = "";
	WideCharToMultiByte(CP_UTF8, 0, szFace, -1, szFaceUtf8, COUNTOF(szFaceUtf8), nullptr, nullptr);
	// A table is laid out as a box drawn with characters, and that box only closes
	// up in a monospaced face: in the UI face one wide CJK glyph is not exactly two
	// narrow ones, so the vertical borders drifted a pixel per cell.
	static const char szMonoUtf8[] = "Consolas";

	const bool bDark = DarkMode_IsActive();

	// re-applying the whole table on every keystroke is pure overhead: skip it
	// unless the font, its size or the theme actually changed
	static WCHAR s_szFaceApplied[LF_FACESIZE] = L"";
	static int s_iPtApplied = 0;
	static int s_iCharsetApplied = -1;
	static bool s_bDarkApplied = false;
	static bool s_bApplied = false;
	if (s_bApplied && s_iPtApplied == iPt && s_iCharsetApplied == s_iPreviewCharset
			&& s_bDarkApplied == bDark && StrCmpW(s_szFaceApplied, szFace) == 0) {
		// the style table is already in place, only zoom and pitch may have moved on
		PreviewSyncZoom();
		PreviewSyncLineHeight();
		return;
	}
	lstrcpyn(s_szFaceApplied, szFace, COUNTOF(s_szFaceApplied));
	s_iPtApplied = iPt;
	s_iCharsetApplied = s_iPreviewCharset;
	s_bDarkApplied = bDark;
	s_bApplied = true;

	const COLORREF crBack = bDark ? RGB(30, 30, 30) : RGB(255, 255, 255);
	const COLORREF crText = bDark ? RGB(224, 224, 224) : RGB(28, 28, 28);
	const COLORREF crHead = bDark ? RGB(138, 180, 255) : RGB(20, 80, 160);
	const COLORREF crQuote = bDark ? RGB(154, 154, 154) : RGB(110, 110, 110);
	const COLORREF crCodeBack = bDark ? RGB(42, 42, 42) : RGB(244, 244, 244);
	const COLORREF crCodeText = bDark ? RGB(206, 206, 206) : RGB(38, 38, 38);
	const COLORREF crLink = bDark ? RGB(126, 176, 250) : RGB(0, 88, 190);

	// Every style must stay at the body size. Scintilla derives one line height for
	// the whole document from the *largest* style (ViewStyle::AllocateFonts sets
	// lineHeight = max ascent + max descent), so a heading at 2x inflated every
	// body line from 22 px to 29 px and the pane looked like it used a second,
	// bigger font. Headings therefore differ by weight and colour only.
	PreviewSetStyle(STYLE_DEFAULT, iPt, false, false, crText, crBack, szFaceUtf8);
	SendMessage(hwndPreview, SCI_STYLECLEARALL, 0, 0);

	PreviewSetStyle(PreviewStyle_Body, iPt, false, false, crText, crBack, szFaceUtf8);
	PreviewSetStyle(PreviewStyle_H1, iPt, true, false, crHead, crBack, szFaceUtf8);
	PreviewSetStyle(PreviewStyle_H2, iPt, true, false, crHead, crBack, szFaceUtf8);
	PreviewSetStyle(PreviewStyle_H3, iPt, true, false, crHead, crBack, szFaceUtf8);
	PreviewSetStyle(PreviewStyle_H4, iPt, true, false, crHead, crBack, szFaceUtf8);
	// h5/h6 keep the heading colour but drop the weight, so deeper headings read as
	// a step below h4 instead of looking identical to it
	PreviewSetStyle(PreviewStyle_H5, iPt, false, false, crHead, crBack, szFaceUtf8, false);
	PreviewSetStyle(PreviewStyle_H6, iPtDim, false, false, crQuote, crBack, szFaceUtf8, false);
	PreviewSetStyle(PreviewStyle_Quote, iPt, false, true, crQuote, crBack, szFaceUtf8);
	PreviewSetStyle(PreviewStyle_Code, iPt, false, false, crCodeText, crCodeBack, szFaceUtf8);
	PreviewSetStyle(PreviewStyle_Bold, iPt, true, false, crText, crBack, szFaceUtf8);
	PreviewSetStyle(PreviewStyle_Italic, iPt, false, true, crText, crBack, szFaceUtf8);
	PreviewSetStyle(PreviewStyle_InlineCode, iPt, false, false, crCodeText, crCodeBack, szFaceUtf8);
	PreviewSetStyle(PreviewStyle_Link, iPt, false, false, crLink, crBack, szFaceUtf8, true);
	PreviewSetStyle(PreviewStyle_Dim, iPtDim, false, false, crQuote, crBack, szFaceUtf8);
	PreviewSetStyle(PreviewStyle_Del, iPt, false, true, crQuote, crBack, szFaceUtf8);
	PreviewSetStyle(PreviewStyle_Table, iPt, false, false, crText, crBack, szMonoUtf8);
	PreviewSetStyle(PreviewStyle_TableHead, iPt, true, false, crText, crBack, szMonoUtf8);
	PreviewSetStyle(PreviewStyle_TableBorder, iPt, false, false, crQuote, crBack, szMonoUtf8);
	// The box characters only carry the cell width; the pane paints the lines over
	// them, so ink them in the background colour to keep the grid crisp
	PreviewSetStyle(PreviewStyle_TableGrid, iPt, false, false, crBack, crBack, szMonoUtf8);
	PreviewSetStyle(PreviewStyle_Task, iPt, true, false, crHead, crBack, szFaceUtf8);

	// Match the editor's zoom and line pitch now that every style is in place.
	PreviewSyncZoom();
	PreviewSyncLineHeight();
}

// The preview is read only, so its context menu only offers what makes sense
// there: copy, select, zoom and closing the pane.
static void PreviewShowContextMenu(HWND hwnd, POINT pt) noexcept {
	HMENU hMenu = CreatePopupMenu();
	if (hMenu == nullptr) {
		return;
	}
	WCHAR szText[64];
	const bool bSel = SendMessage(hwnd, SCI_GETSELECTIONSTART, 0, 0) != SendMessage(hwnd, SCI_GETSELECTIONEND, 0, 0);
	GetString(IDS_PREVIEW_COPY_SEL, szText, COUNTOF(szText));
	AppendMenuW(hMenu, MF_STRING | (bSel ? MF_ENABLED : MF_GRAYED), 1, szText);
	GetString(IDS_PREVIEW_COPY_ALL, szText, COUNTOF(szText));
	AppendMenuW(hMenu, MF_STRING, 2, szText);
	GetString(IDS_PREVIEW_SELECT_ALL, szText, COUNTOF(szText));
	AppendMenuW(hMenu, MF_STRING, 3, szText);
	AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
	GetString(IDS_PREVIEW_ZOOM_IN, szText, COUNTOF(szText));
	AppendMenuW(hMenu, MF_STRING, 4, szText);
	GetString(IDS_PREVIEW_ZOOM_OUT, szText, COUNTOF(szText));
	AppendMenuW(hMenu, MF_STRING, 5, szText);
	AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
	GetString(IDS_PREVIEW_ONLY, szText, COUNTOF(szText));
	AppendMenuW(hMenu, MF_STRING | (bPreviewOnly ? MF_CHECKED : 0), 7, szText);
	GetString(IDS_PREVIEW_CLOSE, szText, COUNTOF(szText));
	AppendMenuW(hMenu, MF_STRING, 6, szText);

	const int cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwndMain, nullptr);
	DestroyMenu(hMenu);
	switch (cmd) {
	case 1:
		SendMessage(hwnd, SCI_COPY, 0, 0);
		break;
	case 2: {
		const Sci_Position iStart = SendMessage(hwnd, SCI_GETSELECTIONSTART, 0, 0);
		const Sci_Position iEnd = SendMessage(hwnd, SCI_GETSELECTIONEND, 0, 0);
		SendMessage(hwnd, SCI_SELECTALL, 0, 0);
		SendMessage(hwnd, SCI_COPY, 0, 0);
		SendMessage(hwnd, SCI_SETSEL, iStart, iEnd);
		break;
	}
	case 3:
		SendMessage(hwnd, SCI_SELECTALL, 0, 0);
		break;
	case 4:
		SendMessage(hwnd, SCI_ZOOMIN, 0, 0);
		break;
	case 5:
		SendMessage(hwnd, SCI_ZOOMOUT, 0, 0);
		break;
	case 6:
		PostWMCommand(hwndMain, IDM_VIEW_MARKDOWN_PREVIEW);
		break;
	case 7:
		PreviewOnlySet(!bPreviewOnly);
		break;
	default:
		break;
	}
}

// The pane pads every line out to the editor's pitch (see PreviewSyncLineHeight), while
// a box drawing glyph only reaches as tall as the font cell. Stacked cells therefore
// left a few pixels of gap at every line boundary and the vertical strokes of the table
// grid read as dashes. Repainting the same segments as real lines, in the same colour, closes
// those gaps and gives the table solid borders whatever the line height happens to be.
static void PreviewDrawTableGrid(HWND hwnd, HDC hdc) noexcept {
	const int iFirst = static_cast<int>(SendMessage(hwnd, SCI_GETFIRSTVISIBLELINE, 0, 0));
	const int cLine = static_cast<int>(SendMessage(hwnd, SCI_LINESONSCREEN, 0, 0));
	const int cLineAll = static_cast<int>(SendMessage(hwnd, SCI_GETLINECOUNT, 0, 0));
	if (cLine <= 0) {
		return;
	}
	const COLORREF crGrid = static_cast<COLORREF>(SendMessage(hwnd, SCI_STYLEGETFORE, PreviewStyle_TableBorder, 0));
	HBRUSH hbr = CreateSolidBrush(crGrid);
	if (hbr == nullptr) {
		return;
	}
	static char szLine[4096];
	int iLastDoc = -1;
	for (int i = 0; i < cLine; i++) {
		const int iVis = iFirst + i;
		if (iVis < 0) {
			continue;
		}
		// the first visible line is a display line: with word wrap on it has to be mapped
		// back to a document line before it can be looked up
		const int iLine = static_cast<int>(SendMessage(hwnd, SCI_DOCLINEFROMVISIBLE, iVis, 0));
		if (iLine <= iLastDoc || iLine >= cLineAll) {
			continue;
		}
		iLastDoc = iLine;
		const int posLine = static_cast<int>(SendMessage(hwnd, SCI_POSITIONFROMLINE, iLine, 0));
		const int posEnd = static_cast<int>(SendMessage(hwnd, SCI_GETLINEENDPOSITION, iLine, 0));
		const int cb = posEnd - posLine;
		// SCI_GETLINE takes no size, so only short lines are copied out; a table line is
		// short by nature and anything else is skipped before the copy
		if (cb <= 2 || cb >= 4090) {
			continue;
		}
		SendMessage(hwnd, SCI_GETLINE, iLine, reinterpret_cast<LPARAM>(szLine));
		szLine[cb] = '\0';
		// only the table lines carry box drawing characters, and they always start with one
		if (static_cast<unsigned char>(szLine[0]) != 0xE2 || static_cast<unsigned char>(szLine[1]) != 0x94) {
			continue;
		}
		const unsigned char u3 = static_cast<unsigned char>(szLine[2]);
		const bool bRule = (u3 == 0x81 || u3 == 0x8F || u3 == 0xA3 || u3 == 0x97);
		const bool bRow = (u3 == 0x83);
		if (!bRule && !bRow) {
			continue;
		}
		const int x0 = static_cast<int>(SendMessage(hwnd, SCI_POINTXFROMPOSITION, 0, posLine));
		const int yText = static_cast<int>(SendMessage(hwnd, SCI_POINTYFROMPOSITION, 0, posLine));
		const int cyLine = static_cast<int>(SendMessage(hwnd, SCI_TEXTHEIGHT, iLine, 0));
		// A document line can be split over several display rows when it wraps. The
		// bytes past this row belong to the next one, where the glyphs already are,
		// so inking them here would draw a second grid over this row: stop at the
		// end of the display line instead of the end of the document line.
		int cbRow = cb;
		{
			const int posRowEnd = static_cast<int>(SendMessage(hwnd, SCI_POSITIONFROMPOINT, 32000,
				static_cast<LPARAM>(yText + cyLine / 2)));
			if (posRowEnd > posLine && posRowEnd < posEnd) {
				cbRow = posRowEnd - posLine;
			}
		}
		// The pitch comes from the distance to the next line, not from TEXTHEIGHT plus
		// the extra ascent/descent: that distance is the one value that is always the
		// real row height, and a stroke exactly one pitch tall meets the neighbouring
		// row's stroke without a seam, which is what keeps borders from reading as
		// dashed lines.
		int cyPitch = cyLine;
		if (iLine + 1 < cLineAll) {
			const int yNext = static_cast<int>(SendMessage(hwnd, SCI_POINTYFROMPOSITION, 0,
				static_cast<LPARAM>(posEnd + 1)));
			if (yNext > yText && yNext - yText <= cyLine * 4) {
				cyPitch = yNext - yText;
			}
		}
		const int yTop = yText;
		// The cell advance is measured on the padding space after the leading border.
		const int xSp0 = static_cast<int>(SendMessage(hwnd, SCI_POINTXFROMPOSITION, 0, posLine + 3));
		const int xSp1 = static_cast<int>(SendMessage(hwnd, SCI_POINTXFROMPOSITION, 0, posLine + 4));
		const int cxCell = xSp1 > xSp0 ? xSp1 - xSp0 : 8;
		// Every box character that carries a vertical stroke gets one as tall as the
		// line box: the glyph only reaches the font cell, so stacked lines would
		// otherwise leave a gap. '━' has no vertical part and is skipped.
		//
		// The strokes are placed on the cell grid the layout used, not on the glyph
		// positions: the fallback face draws a CJK glyph narrower than the two cells
		// it is counted as, so every row would put its borders at a slightly
		// different x and the borders would no longer line up between rows. Cell
		// positions are the same in every row of a table by construction.
		int cCell = 0;
		for (int o = 0; o < cbRow;) {
			const unsigned char ch = static_cast<unsigned char>(szLine[o]);
			const int cch = ch < 0x80 ? 1 : ch < 0xE0 ? 2 : ch < 0xF0 ? 3 : 4;
			const unsigned char u4 = cch == 3 && o + 1 < cbRow ? static_cast<unsigned char>(szLine[o + 1]) : 0;
			const unsigned char u5 = cch == 3 && o + 2 < cbRow ? static_cast<unsigned char>(szLine[o + 2]) : 0;
			// the box characters of the table are single cells of the monospace face;
			// a wide (CJK) glyph is the two cells the layout counted it as
			const bool bBox = cch == 3 && ch == 0xE2 && (u4 == 0x94 || u4 == 0x95);
			if (bBox && !(u4 == 0x94 && u5 == 0x81)) {	// U+2501 '━' carries no vertical part
				const int x = x0 + cCell * cxCell + cxCell / 2;
				RECT rc{ x - 1, yTop, x + 2, yTop + cyPitch + 1 };
				FillRect(hdc, &rc, hbr);
			}
			cCell += bBox || ch < 0xE0 ? 1 : 2;
			o += cch;
		}
		if (bRule) {
			const int yMid = yTop + cyPitch / 2 - 1;
			RECT rc{ x0, yMid, x0 + cCell * cxCell + 1, yMid + 3 };
			FillRect(hdc, &rc, hbr);
		}
	}
	DeleteObject(hbr);
}

static LRESULT CALLBACK PreviewSubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR) noexcept {
	if (msg == WM_CONTEXTMENU) {
		POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
		if (pt.x == -1 && pt.y == -1) {
			// keyboard invocation (Shift+F10): anchor it at the pane's top left
			RECT rc{};
			GetWindowRect(hwnd, &rc);
			pt.x = rc.left + 8;
			pt.y = rc.top + 8;
		}
		PreviewShowContextMenu(hwnd, pt);
		return 0;
	}
	if (msg == WM_PAINT) {
		const LRESULT lr = DefSubclassProc(hwnd, msg, wParam, lParam);
		HDC hdc = GetDC(hwnd);
		PreviewDrawTableGrid(hwnd, hdc);
		ReleaseDC(hwnd, hdc);
		return lr;
	}
	if (msg == WM_PRINTCLIENT) {
		const LRESULT lr = DefSubclassProc(hwnd, msg, wParam, lParam);
		PreviewDrawTableGrid(hwnd, reinterpret_cast<HDC>(wParam));
		return lr;
	}
	// Scintilla scrolls by blitting the client and repainting only the strip it
	// uncovered, so painted grid lines would be left behind at stale offsets. A full
	// repaint after any scroll keeps the painted grid attached to its text - but the
	// blit must not reach the screen first, otherwise every wheel notch shows the
	// content without its borders and then with them.
	if (msg == WM_VSCROLL || msg == WM_HSCROLL || msg == WM_MOUSEWHEEL ||
		msg == WM_KEYDOWN || msg == WM_MBUTTONDOWN) {
		PreviewFreeze(true);
		const LRESULT lr = DefSubclassProc(hwnd, msg, wParam, lParam);
		PreviewFreeze(false);
		return lr;
	}
	if (msg == WM_SIZE) {
		const LRESULT lr = DefSubclassProc(hwnd, msg, wParam, lParam);
		// The table grid is laid out in cells, so the pane has to be rendered again
		// when its width crosses a cell boundary; the same debounce the editor uses
		// keeps a live drag from re-parsing the document at every pixel.
		if (PreviewTableColumns() != s_iTableColumnsApplied) {
			SetTimer(hwndMain, ID_PREVIEWTIMER, 120, nullptr);
		}
		// a plain invalidate, not an immediate repaint: during a live drag the pane is
		// resized again before the frame would be worth showing
		InvalidateRect(hwnd, nullptr, FALSE);
		return lr;
	}
	return DefSubclassProc(hwnd, msg, wParam, lParam);
}

static bool PreviewEnsureWindow() noexcept {
	if (hwndPreview != nullptr) {
		return true;
	}
	const UINT dpi = g_uCurrentDPI;
	iPreviewWidth = MulDiv(iPreviewWidth96, static_cast<int>(dpi), 96);
	hwndPreview = CreateWindowEx(0, L"Scintilla", L"", WS_CHILD | WS_CLIPCHILDREN,
		0, 0, 0, 0, hwndMain,
		reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_MDPREVIEW)), GetWindowInstance(hwndMain), nullptr);
	if (hwndPreview == nullptr) {
		return false;
	}
	// A Scintilla window's default document carries no style buffer, so every styling call
	// would be dropped silently. Give the pane a document created with styles enabled.
	// Draw with the same renderer as the editor first (see below), before any document
	// or text is touched.
	if (hwndEdit != nullptr) {
		// Draw with the same renderer as the editor: DirectWrite falls back per script
		// run and picks a CJK face whose advance matches the em box, while the GDI
		// default falls back through font linking and produced visibly wider, thinner
		// CJK glyphs than the editor next to it.
		const int iTechEdit = static_cast<int>(SendMessage(hwndEdit, SCI_GETTECHNOLOGY, 0, 0));
		const int iTechPreview = static_cast<int>(SendMessage(hwndPreview, SCI_GETTECHNOLOGY, 0, 0));
		if (iTechEdit != iTechPreview) {
			SendMessage(hwndPreview, SCI_SETTECHNOLOGY, iTechEdit, 0);
		}
	}
	HANDLE pdocPreview = reinterpret_cast<HANDLE>(SendMessage(hwndPreview, SCI_CREATEDOCUMENT, 0, 0));
	if (pdocPreview != nullptr) {
		SendMessage(hwndPreview, SCI_SETDOCPOINTER, 0, reinterpret_cast<LPARAM>(pdocPreview));
	}
	SendMessage(hwndPreview, SCI_SETCODEPAGE, SC_CP_UTF8, 0);
	SendMessage(hwndPreview, SCI_SETWRAPMODE, SC_WRAP_WORD, 0);
	for (int iMargin = 0; iMargin <= 2; iMargin++) {
		SendMessage(hwndPreview, SCI_SETMARGINWIDTHN, iMargin, 0);
	}
	SendMessage(hwndPreview, SCI_SETHSCROLLBAR, 0, 0);
	SendMessage(hwndPreview, SCI_SETCARETSTYLE, CARETSTYLE_INVISIBLE, 0);
	SendMessage(hwndPreview, SCI_SETREADONLY, 1, 0);
	SetWindowSubclass(hwndPreview, PreviewSubclassProc, 2, 0);
	PreviewSetupStyles();
	PaneCreateSplitter(&hwndPreviewSplitter, IDC_MDPREVIEW);
	PaneCreateHeader(&hwndPreviewHeader, IDC_MDPREVIEW);
	return true;
}

// How many monospace cells the pane can show. Tables are laid out in cells and
// must stay on one line each: a row wider than the pane would wrap, and a wrapped
// row splits the box so the painted grid falls apart. The pane therefore tells
// the renderer how much room it has and the table is fitted to it, which is also
// what makes the grid follow the window instead of keeping its own width.
static int PreviewTableColumns() noexcept {
	if (hwndPreview == nullptr) {
		return 0;
	}
	RECT rc{};
	GetClientRect(hwndPreview, &rc);
	const double cxCell = static_cast<int>(SendMessage(hwndPreview, SCI_TEXTWIDTH, PreviewStyle_Table,
		AsInteger<LPARAM>("  "))) / 2.0;
	if (cxCell <= 0.0) {
		return 0;
	}
	// leave a margin on the right so the closing border never sits on the wrap
	// column, and nothing is returned until the pane has a usable width
	const int cxAvail = static_cast<int>(rc.right) - MulDiv(8, static_cast<int>(GetWindowDPI(hwndPreview)), 96);
	if (cxAvail <= 0) {
		return 0;
	}
	const int cCols = static_cast<int>(cxAvail / cxCell) - 2;
	return cCols > 8 ? cCols : 8;
}

// A Markdown document is the one the Markdown lexer was picked for, from the file
// name or from a mode line. Nothing else gets rendered as Markdown.
static bool PreviewIsMarkdownDocument() noexcept {
	return pLexCurrent != nullptr && pLexCurrent->rid == NP2LEX_MARKDOWN;
}

// Put a short explanatory text into the pane: first line as a heading, the rest
// dim. Used for an empty document and for one the preview cannot render.
static void PreviewSetHint(const char *szHint, int cchHint) noexcept {
	// the hint is a constant string that gets re-issued on every keystroke while the
	// document is empty or is not Markdown; rebuilding an unchanged pane is the flash
	// itself, so an identical hint is a no-op
	if (s_szHintApplied == szHint && s_cchHintApplied == cchHint) {
		return;
	}
	unsigned char *pszStyles = static_cast<unsigned char *>(NP2HeapAlloc(static_cast<size_t>(cchHint)));
	if (pszStyles == nullptr) {
		return;
	}
	s_szHintApplied = szHint;
	s_cchHintApplied = cchHint;
	int cchTitle = 0;
	while (cchTitle < cchHint && szHint[cchTitle] != '\r' && szHint[cchTitle] != '\n') {
		cchTitle++;
	}
	memset(pszStyles, PreviewStyle_Dim, static_cast<size_t>(cchHint));
	memset(pszStyles, PreviewStyle_H4, static_cast<size_t>(cchTitle));
	PreviewFreeze(true);
	SendMessage(hwndPreview, SCI_SETREADONLY, 0, 0);
	SendMessage(hwndPreview, SCI_CLEARALL, 0, 0);
	SendMessage(hwndPreview, SCI_SETCODEPAGE, SC_CP_UTF8, 0);
	SendMessage(hwndPreview, SCI_APPENDTEXT, static_cast<WPARAM>(cchHint), AsInteger<LPARAM>(szHint));
	SendMessage(hwndPreview, SCI_STARTSTYLING, 0, 0);
	SendMessage(hwndPreview, SCI_SETSTYLINGEX, static_cast<WPARAM>(cchHint), AsInteger<LPARAM>(pszStyles));
	SendMessage(hwndPreview, SCI_SETSEL, 0, 0);
	SendMessage(hwndPreview, SCI_SETFIRSTVISIBLELINE, 0, 0);
	SendMessage(hwndPreview, SCI_SETREADONLY, 1, 0);
	PreviewFreeze(false);
	NP2HeapFree(pszStyles);
}

static void PreviewRender() noexcept {
	if (hwndPreview == nullptr || !bPreviewVisible) {
		return;
	}
	// pick up a changed editor font size/face or theme without extra notifications
	PreviewSetupStyles();
	const Sci_Position cbText = static_cast<Sci_Position>(SciCall(SCI_GETLENGTH, 0, 0));
	// the pane renders Markdown and nothing else: reflowing a script or a binary
	// file as Markdown text is noise, so it says what it is and stops there.  An
	// empty buffer is not worth that verdict - it gets the starting hint below.
	if (!PreviewIsMarkdownDocument() && cbText > 0) {
		static const char szNotMarkdown[] =
			"Markdown 预览\r\n"
			"\r\n"
			"当前文档不是 Markdown 文档，预览只对 .md 一类的文件生效。\r\n"
			"把文件另存为 .md，或在「语法高亮」里选 Markdown 即可。\r\n";
		PreviewSetHint(szNotMarkdown, static_cast<int>(sizeof(szNotMarkdown) - 1));
		s_iTableColumnsApplied = -1;
		return;
	}
	if (cbText <= 0) {
		// an empty document has nothing to render, and an empty pane just looks broken
		static const char szHint[] =
			"Markdown 预览\r\n"
			"\r\n"
			"当前文档为空。在左侧输入 Markdown 内容即可在此实时看到排版效果：\r\n"
			"\r\n"
			"# 一级标题\r\n"
			"- 列表项\r\n"
			"**粗体** `行内代码` [链接](https://example.com)\r\n";
		PreviewSetHint(szHint, static_cast<int>(sizeof(szHint) - 1));
		s_iTableColumnsApplied = PreviewTableColumns();
		return;
	}
	char *pszText = static_cast<char *>(NP2HeapAlloc(static_cast<size_t>(cbText) + 1));
	if (pszText == nullptr) {
		return;
	}
	SciCall_GetText(static_cast<int>(cbText) + 1, pszText);
	pszText[cbText] = '\0';

	// the table layout follows the pane width, so the renderer has to know it
	// before the document is laid out
	const int cCols = PreviewTableColumns();
	// a theme change or a resize that does not cross a cell boundary asks for a
	// render of the same document at the same width, which would only repaint it
	uint64_t uHash = 1469598103934665603ULL;	// FNV-1a over the UTF-8 source
	for (Sci_Position i = 0; i < cbText; i++) {
		uHash = (uHash ^ static_cast<unsigned char>(pszText[i])) * 1099511628211ULL;
	}
	static uint64_t s_uHashApplied = 0;
	static Sci_Position s_cbHashApplied = -1;
	static int s_cColsApplied = -1;
	if (uHash == s_uHashApplied && cbText == s_cbHashApplied && cCols == s_cColsApplied
			&& s_szHintApplied == nullptr) {
		NP2HeapFree(pszText);
		return;
	}
	MdPreviewSetTableColumns(cCols);
	bool bRendered = MdPreviewRender(pszText, static_cast<size_t>(cbText));
	NP2HeapFree(pszText);
	if (!bRendered) {
		return;
	}
	s_uHashApplied = uHash;
	s_cbHashApplied = cbText;
	s_cColsApplied = cCols;
	s_iTableColumnsApplied = cCols;
	// the pane is about to hold the document instead of a hint
	s_szHintApplied = nullptr;
	s_cchHintApplied = 0;

	// the clear, the append and the caret reset each paint on their own: hold the
	// paint until the document is back in place, then show it once
	const int iTopLine = static_cast<int>(SendMessage(hwndPreview, SCI_GETFIRSTVISIBLELINE, 0, 0));
	PreviewFreeze(true);
	SendMessage(hwndPreview, SCI_SETREADONLY, 0, 0);
	SendMessage(hwndPreview, SCI_CLEARALL, 0, 0);
	const size_t cbRender = MdPreviewLength();
	if (cbRender > 0) {
		SendMessage(hwndPreview, SCI_APPENDTEXT, static_cast<WPARAM>(cbRender),
			AsInteger<LPARAM>(MdPreviewText()));
		// A single styling buffer feed mirrors what a lexer does through
		// SCI_SETSTYLINGEX, which goes through Document::SetStyles instead of the
		// incremental SetStyling path.
		LPSTR pszStyles = static_cast<LPSTR>(NP2HeapAlloc(cbRender + 1));
		if (pszStyles != nullptr) {
			ZeroMemory(pszStyles, cbRender + 1);
			size_t iPos = 0;
			const int cRuns = MdPreviewRunCount();
			const MdPreviewRun *pRuns = MdPreviewRuns();
			for (int i = 0; i < cRuns && iPos < cbRender; i++) {
				size_t cbRun = static_cast<size_t>(pRuns[i].iLen);
				if (cbRun > cbRender - iPos) {
					cbRun = cbRender - iPos;
				}
				memset(pszStyles + iPos, pRuns[i].iStyle, cbRun);
				iPos += cbRun;
			}
			SendMessage(hwndPreview, SCI_STARTSTYLING, 0, 0);
			SendMessage(hwndPreview, SCI_SETSTYLINGEX, static_cast<WPARAM>(cbRender),
				AsInteger<LPARAM>(pszStyles));
			NP2HeapFree(pszStyles);
		}
	}
	SendMessage(hwndPreview, SCI_SETSEL, 0, 0);
	SendMessage(hwndPreview, SCI_SETREADONLY, 1, 0);
	// the rebuild put the pane back at the top: put the reading position back before
	// it is shown, and let the editor-relative sync settle it while still frozen so
	// the frame the user sees is the final one
	if (iTopLine > 0) {
		SendMessage(hwndPreview, SCI_SETFIRSTVISIBLELINE, iTopLine, 0);
	}
	PreviewSyncScroll();
	PreviewFreeze(false);
}

static void PreviewShow(bool bShow, bool bPersist) noexcept {
	if (bShow) {
		if (!PreviewEnsureWindow()) {
			return;
		}
		bPreviewVisible = true;
		if (bPersist) {
			IniSetInt(INI_SECTION_NAME_SETTINGS, L"PreviewVisible", 1);
		}
		PreviewSetupStyles();
		PreviewRender();
		ShowWindow(hwndPreview, SW_SHOWNA);
		if (hwndPreviewHeader != nullptr) {
			ShowWindow(hwndPreviewHeader, SW_SHOWNA);
		}
	} else {
		bPreviewVisible = false;
		// the pane cannot take the whole window while it is hidden
		bPreviewOnly = false;
		if (bPersist) {
			IniSetInt(INI_SECTION_NAME_SETTINGS, L"PreviewVisible", 0);
		}
		if (hwndPreview != nullptr) {
			ShowWindow(hwndPreview, SW_HIDE);
		}
		if (hwndPreviewHeader != nullptr) {
			ShowWindow(hwndPreviewHeader, SW_HIDE);
		}
	}
	RECT rc{};
	GetClientRect(hwndMain, &rc);
	MsgSize(hwndMain, SIZE_RESTORED, MAKELPARAM(static_cast<int>(rc.right), static_cast<int>(rc.bottom)));
	UpdateToolbar();
	UpdateStatusbar();
	InvalidateRect(hwndMain, nullptr, TRUE);
}

// Keep the pane in step with what is in front of it: it belongs to Markdown
// documents, so switching to a script takes it out of the way and switching back
// brings it in again. Only a pane this function hid comes back by itself - one the
// user closed by hand stays closed - and neither move is written to the ini, so
// the preference survives a detour through a non-Markdown file.
static void PreviewUpdateForDocument() noexcept {
	if (hwndPreview == nullptr) {
		return;
	}
	// an empty buffer cannot mis-render: keep the pane, and its hint, so a document
	// can be started from scratch without hunting for the toggle first
	const bool bKeep = PreviewIsMarkdownDocument() || SciCall_GetLength() <= 0;
	if (bKeep) {
		if (bPreviewAutoHidden) {
			bPreviewAutoHidden = false;
			PreviewShow(true, false);
		}
	} else if (bPreviewVisible) {
		bPreviewAutoHidden = true;
		PreviewShow(false, false);
	}
}

// Preview only: the pane takes the whole window and the editor (and its tab
// strip) step aside, which is the way to read a long document without a strip of
// source next to it. Leaving it puts the editor back where it was.
static void PreviewOnlySet(bool bOnly) noexcept {
	// preview only is a Markdown view: there is nothing to fill the window with
	// for any other document
	if (bOnly && !PreviewIsMarkdownDocument()) {
		return;
	}
	if (bOnly && !bPreviewVisible) {
		PreviewShow(true);
		if (!bPreviewVisible) {
			return;
		}
	}
	const bool bNew = bOnly && bPreviewVisible;
	if (bNew == bPreviewOnly) {
		return;
	}
	bPreviewOnly = bNew;
	RECT rc{};
	GetClientRect(hwndMain, &rc);
	MsgSize(hwndMain, SIZE_RESTORED, MAKELPARAM(static_cast<int>(rc.right), static_cast<int>(rc.bottom)));
	SetFocus(PreviewFocusTarget());
	UpdateToolbar();
	UpdateStatusbar();
	UpdateWindowTitle();
	InvalidateRect(hwndMain, nullptr, TRUE);
}

// Tabs share the strip width: wide when few, narrower as more open
static int TabItemWidth() noexcept {
	if (hwndTab == nullptr || s_iTabCount <= 0) {
		return cxTabItem;
	}
	RECT rc;
	GetClientRect(hwndTab, &rc);
	// leave room for the control border, otherwise the last tab scrolls out of view
	int width = (rc.right - rc.left - MulDiv(4, static_cast<int>(g_uCurrentDPI), 96)) / s_iTabCount;
	const int minWidth = MulDiv(64, static_cast<int>(g_uCurrentDPI), 96);
	// do not stretch a couple of tabs across a wide window, keep them compact
	const int maxWidth = MulDiv(240, static_cast<int>(g_uCurrentDPI), 96);
	if (width < minWidth) {
		width = minWidth;
	} else if (width > maxWidth) {
		width = maxWidth;
	}
	return width;
}

static void TabApplyItemWidth() noexcept {
	if (hwndTab != nullptr) {
		// owner draw fixed items are as wide as this says, so re-send it whenever
		// the tab count or the window width changes; a zero height would make every
		// item invisible and leave an apparently empty strip behind
		const int cyItem = max(cyTabStrip - MulDiv(4, static_cast<int>(g_uCurrentDPI), 96), 1);
		SendMessage(hwndTab, TCM_SETITEMSIZE, 0, MAKELPARAM(TabItemWidth(), cyItem));
	}
}

static void TabCloseRect(const RECT &rcItem, RECT &rcClose) noexcept {
	const int size = MulDiv(14, static_cast<int>(g_uCurrentDPI), 96);
	rcClose.right = rcItem.right - MulDiv(5, static_cast<int>(g_uCurrentDPI), 96);
	rcClose.left = rcClose.right - size;
	const int mid = rcItem.top + (rcItem.bottom - rcItem.top) / 2;
	rcClose.top = mid - size / 2;
	rcClose.bottom = rcClose.top + size;
}

static void ShowTabMenu(HWND hwnd, POINT pt) noexcept {
	HMENU hMenu = CreatePopupMenu();
	if (hMenu == nullptr) {
		return;
	}
	WCHAR szText[64];
	// defaults stay when a locale DLL has no translation of these ids
	lstrcpy(szText, L"&Close Tab");
	GetString(IDS_TAB_CLOSE, szText, COUNTOF(szText));
	AppendMenu(hMenu, MF_STRING, 1, szText);
	lstrcpy(szText, L"Close &Other Tabs");
	GetString(IDS_TAB_CLOSE_OTHERS, szText, COUNTOF(szText));
	AppendMenu(hMenu, MF_STRING, 2, szText);
	lstrcpy(szText, L"Close &All Tabs");
	GetString(IDS_TAB_CLOSE_ALL, szText, COUNTOF(szText));
	AppendMenu(hMenu, MF_STRING, 3, szText);
	AppendMenu(hMenu, MF_SEPARATOR, 0, nullptr);
	lstrcpy(szText, L"&Save All Tabs");
	GetString(IDS_TAB_SAVE_ALL, szText, COUNTOF(szText));
	AppendMenu(hMenu, MF_STRING, 4, szText);

	ClientToScreen(hwnd, &pt);
	const int cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, nullptr);
	DestroyMenu(hMenu);
	switch (cmd) {
	case 1:
		TabCloseActive();
		break;
	case 2:
		TabCloseOthers();
		break;
	case 3:
		TabCloseAll();
		break;
	case 4:
		TabsSaveAll(false);
		break;
	default:
		break;
	}
}

// true when the load replaces the document of the current tab instead of
// getting a fresh tab of its own
static bool TabWillReuseForLoad(int loadFlag, LPCWSTR lpszFile) noexcept {
	if (s_bTabReuseForNew) {
		return true;
	}
	if (s_iTabCount == 0) {
		return true;
	}
	if (loadFlag & (FileLoadFlag_Reload | FileLoadFlag_DontSave)) {
		return true;
	}
	if (StrNotEmpty(lpszFile) && PathEqual(lpszFile, szCurFile)) {
		return true;
	}
	// reuse a pristine untitled tab
	return StrIsEmpty(szCurFile) && !IsDocumentModified() && SciCall_GetLength() == 0;
}

// A load that replaces the current document gets its own tab.  Returns the new
// tab index, or -1 when the current tab is reused.
static int TabPrepareForLoad(int loadFlag, LPCWSTR lpszFile) noexcept {
	if (s_bTabReuseForNew) {
		s_bTabReuseForNew = false;
		return -1;
	}
	if (TabWillReuseForLoad(loadFlag, lpszFile)) {
		return -1;
	}
	return TabNewEmpty();
}

// drop a tab created by TabPrepareForLoad() when the load was cancelled
static void TabRollbackEmpty(int index) noexcept {
	if (index < 0 || index != s_iTabActive || s_iTabCount <= 1) {
		return;
	}
	if (StrNotEmpty(s_tab[index].szFile) || SciCall_GetLength() != 0 || IsDocumentModified()) {
		return;
	}
	TabCloseActive();
}

// Save every modified tab: bAsk prompts before each named document (used when
// the window closes), otherwise only untitled tabs ask, the rest are written
// straight away - which is what File > Save All is expected to do.
static bool TabsSaveAll(bool bAsk) noexcept {
	const int iActive = s_iTabActive;
	bool bSuccess = true;
	for (int i = 0; i < s_iTabCount && bSuccess; i++) {
		if (i != s_iTabActive) {
			TabSwitchTo(i);
		}
		if (IsDocumentModified()) {
			const FileSaveFlag flag = (bAsk || StrIsEmpty(szCurFile)) ? FileSaveFlag_Ask : FileSaveFlag_SaveAlways;
			if (!FileSave(flag)) {
				bSuccess = false;
			}
		}
	}
	if (s_iTabActive != iActive) {
		TabSwitchTo(iActive);
	}
	return bSuccess;
}

// True when any tab carries unsaved changes. Tabs other than the active one keep
// their flag from the last switch, the active one is asked live because
// s_tab[].bModified is only refreshed by TabSaveState().
static bool TabsAnyModified() noexcept {
	if (s_iTabCount <= 0) {
		return false;
	}
	if (IsDocumentModified() || iCurrentEncoding != iOriginalEncoding) {
		return true;
	}
	for (int i = 0; i < s_iTabCount; i++) {
		if (i != s_iTabActive && s_tab[i].bModified) {
			return true;
		}
	}
	return false;
}

static void TabUpdateLabels() noexcept {
	if (hwndTab == nullptr || s_iTabCount == 0) {
		return;
	}
	// indexes shift when tabs are added or closed, drop the stale hover index
	s_iTabHot = -1;
	s_iTabHotClose = -1;
	TabTooltipHide();
	TabSaveState();

	// keep the control item count in sync with the tab array
	int cItems = static_cast<int>(SendMessage(hwndTab, TCM_GETITEMCOUNT, 0, 0));
	while (cItems > s_iTabCount) {
		SendMessage(hwndTab, TCM_DELETEITEM, --cItems, 0);
	}
	while (cItems < s_iTabCount) {
		WCHAR szText[MAX_PATH];
		GetString(IDS_UNTITLED, szText, COUNTOF(szText));
		TCITEM item{};
		item.mask = TCIF_TEXT;
		item.pszText = szText;
		if (SendMessage(hwndTab, TCM_INSERTITEM, cItems, AsInteger<LPARAM>(&item)) == static_cast<LRESULT>(-1)) {
			break;
		}
		cItems++;
	}
	SendMessage(hwndTab, TCM_SETCURSEL, s_iTabActive, 0);
	TabApplyItemWidth();

	for (int i = 0; i < s_iTabCount; i++) {
		WCHAR szName[MAX_PATH];
		WCHAR szText[MAX_PATH + 8];
		if (StrNotEmpty(s_tab[i].szFile)) {
			lstrcpyn(szName, PathFindFileName(s_tab[i].szFile), COUNTOF(szName));
		} else {
			GetString(IDS_UNTITLED, szName, COUNTOF(szName));
		}
		wsprintf(szText, L"%s%s", s_tab[i].bModified ? L"*" : L"", szName);
		TCITEM item{};
		item.mask = TCIF_TEXT;
		item.pszText = szText;
		SendMessage(hwndTab, TCM_SETITEM, i, AsInteger<LPARAM>(&item));
	}
}

static void TabUpdateVisibility(HWND hwnd) noexcept {
	if (hwndTab == nullptr) {
		return;
	}
	// every place that changes the tab set ends here, so keep the labels in sync
	TabUpdateLabels();
	// always show the strip, even with a single document, so its blank area can be
	// double-clicked to open a tab and every document visibly lives in a tab
	const bool bShow = (s_iTabCount > 0);
	if (IsWindowVisible(hwndTab) == bShow) {
		return;
	}
	ShowWindow(hwndTab, bShow ? SW_SHOWNA : SW_HIDE);
	RECT rc;
	GetClientRect(hwnd, &rc);
	MsgSize(hwnd, SIZE_RESTORED, MAKELPARAM(static_cast<int>(rc.right), static_cast<int>(rc.bottom)));
	SidebarRefresh();
	PreviewRender();
}

// Colours for the owner drawn tab strip, resolved from the active UI theme so
// the strip follows light/dark switches instead of keeping a fixed dark palette.
struct TabBarColors {
	COLORREF crBack;			// strip behind the tabs
	COLORREF crTab;				// inactive tab fill
	COLORREF crTabHot;			// inactive tab under the pointer
	COLORREF crTabEdge;			// inactive tab outline
	COLORREF crTabSelected;		// active tab, merges with the editor below
	COLORREF crTabSelectedEdge;
	COLORREF crText;
	COLORREF crTextSelected;
	COLORREF crClose;
	COLORREF crCloseSelected;
	COLORREF crCloseHot;		// close glyph under the pointer
	COLORREF crCloseHotBack;	// rounded backdrop behind that glyph
	COLORREF crAccent;			// indicator on top of the active tab
	COLORREF crSeparator;		// bottom edge between the strip and the editor
	COLORREF crBand;			// toolbar band above the strip, fills the outer corners
	COLORREF crBandEdge;		// hairline along the rounded strip corners
};

static TabBarColors GetTabBarColors() noexcept {
	// strip colour matches the toolbar band painted by the rebar
	if (DarkMode_IsActive()) {
		return {
			DarkMode_GetRebarBackColor(),
			RGB(52, 52, 52), RGB(57, 57, 57), RGB(70, 70, 70),
			RGB(62, 62, 62), RGB(86, 86, 86),
			RGB(168, 168, 168), RGB(242, 242, 242),
			RGB(128, 128, 128), RGB(214, 214, 214),
			RGB(236, 236, 236), RGB(78, 78, 78),
			RGB(96, 160, 240),
			RGB(36, 36, 36),
			RGB(56, 56, 56),
			RGB(0x46, 0x46, 0x46)
		};
	}
	// light theme: the active tab takes the window colours so both surfaces join.
	// Reading them from SciCall_StyleGetBack(STYLE_DEFAULT) looked right in theory,
	// but that style can still hold the colours of a dark scheme while the lexer
	// paints the text on white, which left a black active tab in a light window.
	return {
		DarkMode_GetRebarBackColor(),
		RGB(0xE2, 0xE2, 0xE2), RGB(0xEE, 0xEE, 0xEE), RGB(0xCF, 0xCF, 0xCF),
		GetSysColor(COLOR_WINDOW), RGB(0xC8, 0xC8, 0xC8),
		GetSysColor(COLOR_BTNTEXT), GetSysColor(COLOR_WINDOWTEXT),
		GetSysColor(COLOR_GRAYTEXT), GetSysColor(COLOR_BTNTEXT),
		RGB(32, 32, 32), RGB(0xD6, 0xD6, 0xD6),
		RGB(0, 120, 215),
		RGB(0xC8, 0xC8, 0xC8),
		GetSysColor(COLOR_WINDOW),
		RGB(0xDC, 0xDC, 0xDC)
	};
}

// Tab body: a plain rectangle, clipped at the bottom so the active tab still
// joins the editor below without a seam.
static void TabFillShape(HDC hdc, const RECT &rc, int radius, COLORREF fill, COLORREF edge) noexcept {
	HBRUSH hbr = CreateSolidBrush(fill);
	HPEN hpen = CreatePen(PS_SOLID, 1, edge);
	HGDIOBJ hbrOld = SelectObject(hdc, hbr);
	HGDIOBJ hpenOld = SelectObject(hdc, hpen);
	const int state = SaveDC(hdc);
	IntersectClipRect(hdc, rc.left, rc.top, rc.right, rc.bottom);
	RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom + radius, radius * 2, radius * 2);
	RestoreDC(hdc, state);
	SelectObject(hdc, hbrOld);
	SelectObject(hdc, hpenOld);
	DeleteObject(hbr);
	DeleteObject(hpen);
}

// Perfect circle, used behind the close button; RoundRect gets lumpy once the
// corner diameter reaches the full height, so use Ellipse for this one.
static void TabFillCircle(HDC hdc, const RECT &rc, COLORREF fill) noexcept {
	HBRUSH hbr = CreateSolidBrush(fill);
	HPEN hpen = CreatePen(PS_SOLID, 1, fill);
	HGDIOBJ hbrOld = SelectObject(hdc, hbr);
	HGDIOBJ hpenOld = SelectObject(hdc, hpen);
	Ellipse(hdc, rc.left, rc.top, rc.right, rc.bottom);
	SelectObject(hdc, hbrOld);
	SelectObject(hdc, hpenOld);
	DeleteObject(hbr);
	DeleteObject(hpen);
}

// Body of one tab: gap fill, rounded tab, accent on the active tab. Shared by the
// owner draw pass and by the frame repair pass below.
static void TabPaintBody(HDC hdc, const RECT &rcItem, bool bSelected, bool bHot) noexcept {
	const TabBarColors colors = GetTabBarColors();
	const int dpi = static_cast<int>(g_uCurrentDPI);

	// wipe the whole item first: the free space left by the inset tab body
	// becomes the gap between two neighbouring tabs
	HBRUSH hbr = CreateSolidBrush(colors.crBack);
	FillRect(hdc, &rcItem, hbr);
	DeleteObject(hbr);

	RECT rcTab = rcItem;
	const int gap = MulDiv(2, dpi, 96);
	rcTab.left += gap;
	rcTab.right -= gap;

	// flat tiles: no outline, the fills alone separate the tabs from the strip
	const COLORREF fill = bSelected ? colors.crTabSelected : (bHot ? colors.crTabHot : colors.crTab);
	TabFillShape(hdc, rcTab, 0, fill, fill);

	if (bSelected) {
		// flat indicator across the active tab
		const int accent = max(MulDiv(3, dpi, 96), 2);
		RECT rcAccent = { rcTab.left, rcTab.top, rcTab.right, rcTab.top + accent };
		TabFillShape(hdc, rcAccent, 0, colors.crAccent, colors.crAccent);
	}
}

// The tab control does not support NM_CUSTOMDRAW (it is not in the custom draw
// control list), so the strip is owner drawn: TCS_OWNERDRAWFIXED + WM_DRAWITEM.
static void TabDrawItem(const DRAWITEMSTRUCT *dis) noexcept {
	const TabBarColors colors = GetTabBarColors();
	const bool bSelected = ((dis->itemState & ODS_SELECTED) != 0);
	const bool bHot = !bSelected && (static_cast<int>(dis->itemID) == s_iTabHot || (dis->itemState & ODS_HOTLIGHT) != 0);
	const int dpi = static_cast<int>(g_uCurrentDPI);

	TabPaintBody(dis->hDC, dis->rcItem, bSelected, bHot);

	RECT rcTab = dis->rcItem;
	const int gap = MulDiv(2, dpi, 96);
	rcTab.left += gap;
	rcTab.right -= gap;

	WCHAR szText[MAX_PATH + 8];
	TCITEM item{};
	item.mask = TCIF_TEXT;
	item.pszText = szText;
	item.cchTextMax = COUNTOF(szText);
	szText[0] = L'\0';
	SendMessage(hwndTab, TCM_GETITEM, static_cast<WPARAM>(dis->itemID), AsInteger<LPARAM>(&item));

	SetBkMode(dis->hDC, TRANSPARENT);
	SetTextColor(dis->hDC, bSelected ? colors.crTextSelected : colors.crText);
	RECT rcText = rcTab;
	rcText.left += MulDiv(8, dpi, 96);
	rcText.right -= MulDiv(8, dpi, 96);
	RECT rcClose;
	TabCloseRect(dis->rcItem, rcClose);
	rcText.right = rcClose.left - MulDiv(4, dpi, 96);
	HGDIOBJ hOld = SelectObject(dis->hDC, GetWindowFont(hwndTab));
	DrawText(dis->hDC, szText, -1, &rcText, DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_NOPREFIX | DT_END_ELLIPSIS);
	SelectObject(dis->hDC, hOld);

	// close button: a vector cross, with a round backdrop while hovered
	const bool bCloseHot = (static_cast<int>(dis->itemID) == s_iTabHotClose);
	if (bCloseHot) {
		// same box as the glyph, so the disc never reaches the tab outline
		TabFillCircle(dis->hDC, rcClose, colors.crCloseHotBack);
	}
	const int cx = (rcClose.left + rcClose.right) / 2;
	const int cy = (rcClose.top + rcClose.bottom) / 2;
	int arm = MulDiv(4, dpi, 96);
	if (arm < 3) {
		arm = 3;
	}
	const int pen = max(1, MulDiv(1, dpi, 96));
	const COLORREF closeColor = bCloseHot ? colors.crCloseHot
		: (bSelected ? colors.crCloseSelected : colors.crClose);
	HPEN hpen = CreatePen(PS_SOLID, pen, closeColor);
	HGDIOBJ hpenOld = SelectObject(dis->hDC, hpen);
	MoveToEx(dis->hDC, cx - arm, cy - arm, nullptr);
	LineTo(dis->hDC, cx + arm + 1, cy + arm + 1);
	MoveToEx(dis->hDC, cx + arm, cy - arm, nullptr);
	LineTo(dis->hDC, cx - arm - 1, cy + arm + 1);
	SelectObject(dis->hDC, hpenOld);
	DeleteObject(hpen);
}

// Repaint the tab that gained or lost the pointer, so an owner drawn strip
// still gives hover feedback.
static void TabSetHot(HWND hwnd, int index) noexcept {
	if (s_iTabHot == index) {
		return;
	}
	const int pad = MulDiv(2, static_cast<int>(g_uCurrentDPI), 96);
	if (s_iTabHot >= 0) {
		RECT rcOld;
		if (SendMessage(hwnd, TCM_GETITEMRECT, static_cast<WPARAM>(s_iTabHot), AsInteger<LPARAM>(&rcOld))) {
			InflateRect(&rcOld, 0, pad);
			InvalidateRect(hwnd, &rcOld, FALSE);
		}
	}
	s_iTabHot = index;
	if (index >= 0) {
		RECT rc;
		if (SendMessage(hwnd, TCM_GETITEMRECT, static_cast<WPARAM>(index), AsInteger<LPARAM>(&rc))) {
			InflateRect(&rc, 0, pad);
			InvalidateRect(hwnd, &rc, FALSE);
		}
	}
}

// Highlight the close button of the tab under the pointer.
static void TabSetHotClose(HWND hwnd, int index, const POINT &pt) noexcept {
	int close = -1;
	if (index >= 0) {
		RECT rcItem{}, rcClose;
		if (SendMessage(hwnd, TCM_GETITEMRECT, static_cast<WPARAM>(index), AsInteger<LPARAM>(&rcItem))) {
			TabCloseRect(rcItem, rcClose);
			if (PtInRect(&rcClose, pt)) {
				close = index;
			}
		}
	}
	if (s_iTabHotClose == close) {
		return;
	}
	const int previous = s_iTabHotClose;
	s_iTabHotClose = close;
	RECT rc;
	if (previous >= 0 && SendMessage(hwnd, TCM_GETITEMRECT, static_cast<WPARAM>(previous), AsInteger<LPARAM>(&rc))) {
		InvalidateRect(hwnd, &rc, FALSE);
	}
	if (close >= 0 && SendMessage(hwnd, TCM_GETITEMRECT, static_cast<WPARAM>(close), AsInteger<LPARAM>(&rc))) {
		InvalidateRect(hwnd, &rc, FALSE);
	}
}

static void TabTooltipHide() noexcept {
	if (s_hwndTabTip != nullptr && s_iTabTipIndex >= 0) {
		SendMessage(s_hwndTabTip, TTM_TRACKACTIVATE, FALSE, AsInteger<LPARAM>(&s_tiTabTip));
	}
	s_iTabTipIndex = -1;
}

// show the full document path below the hovered tab (or the untitled label)
static void TabTooltipShow(HWND hwnd, int index) noexcept {
	if (s_hwndTabTip == nullptr || index < 0 || index >= s_iTabCount) {
		TabTooltipHide();
		return;
	}
	if (s_iTabTipIndex == index) {
		return;
	}
	LPCWSTR pszPath = (index == s_iTabActive) ? szCurFile : s_tab[index].szFile;
	if (StrNotEmpty(pszPath)) {
		lstrcpyn(s_szTabTipText, pszPath, COUNTOF(s_szTabTipText));
	} else {
		GetString(IDS_UNTITLED, s_szTabTipText, COUNTOF(s_szTabTipText));
	}
	s_tiTabTip.lpszText = s_szTabTipText;
	SendMessage(s_hwndTabTip, TTM_UPDATETIPTEXT, 0, AsInteger<LPARAM>(&s_tiTabTip));
	RECT rcItem{};
	if (SendMessage(hwnd, TCM_GETITEMRECT, static_cast<WPARAM>(index), AsInteger<LPARAM>(&rcItem))) {
		POINT pt = { rcItem.left, rcItem.bottom };
		ClientToScreen(hwnd, &pt);
		SendMessage(s_hwndTabTip, TTM_TRACKPOSITION, 0, MAKELPARAM(pt.x, pt.y));
	}
	SendMessage(s_hwndTabTip, TTM_TRACKACTIVATE, TRUE, AsInteger<LPARAM>(&s_tiTabTip));
	s_iTabTipIndex = index;
}

// comctl32 paints a classic raised 3D frame over the outer pixels of every owner
// drawn item; put the theme colours back on that band once it has finished.
static void TabRepairItemFrames(HDC hdc) noexcept {
	if (hwndTab == nullptr) {
		return;
	}
	const int frame = MulDiv(2, static_cast<int>(g_uCurrentDPI), 96);
	for (int i = 0; i < s_iTabCount; i++) {
		RECT rc;
		if (!SendMessage(hwndTab, TCM_GETITEMRECT, static_cast<WPARAM>(i), AsInteger<LPARAM>(&rc))) {
			continue;
		}
		// the frame of the current tab reaches a little above the item rect
		RECT rcOuter = rc;
		rcOuter.top = max<LONG>(rcOuter.top - frame, 0);
		HRGN rgnFrame = CreateRectRgnIndirect(&rcOuter);
		HRGN rgnInner = CreateRectRgn(rc.left + frame, rc.top + frame, rc.right - frame, rc.bottom - frame);
		const bool bValid = (CombineRgn(rgnFrame, rgnFrame, rgnInner, RGN_DIFF) != ERROR);
		DeleteObject(rgnInner);
		if (!bValid) {
			DeleteObject(rgnFrame);
			continue;
		}
		const int saved = SaveDC(hdc);
		SelectClipRgn(hdc, rgnFrame);
		TabPaintBody(hdc, rc, i == s_iTabActive, i == s_iTabHot);
		RestoreDC(hdc, saved);
		DeleteObject(rgnFrame);
	}
}

// The area right of the last tab is painted by the control itself; erase it with
// the strip colour so the owner drawn items do not sit on a light band.
static LRESULT CALLBACK TabSubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR) noexcept {
	if (msg == WM_NCHITTEST) {
		// comctl32 reports the blank strip right of the last tab as transparent, so
		// real mouse input there goes to the parent and never reaches this subclass
		// (synthetic WM_LBUTTONDBLCLK tests still worked). Claim the client area so
		// double-click on the empty strip opens a tab.
		LRESULT ht = DefSubclassProc(hwnd, msg, wParam, lParam);
		if (ht == HTTRANSPARENT) {
			POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
			ScreenToClient(hwnd, &pt);
			RECT rc;
			GetClientRect(hwnd, &rc);
			if (PtInRect(&rc, pt)) {
				ht = HTCLIENT;
			}
		}
		return ht;
	}
	if (msg == WM_MOUSEMOVE) {
		POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
		TCHITTESTINFO hti{};
		hti.pt = pt;
		const int index = static_cast<int>(SendMessage(hwnd, TCM_HITTEST, 0, AsInteger<LPARAM>(&hti)));
		TabSetHot(hwnd, index);
		TabSetHotClose(hwnd, index, pt);
		TabTooltipShow(hwnd, index);
		TRACKMOUSEEVENT tme{};
		tme.cbSize = sizeof(tme);
		tme.dwFlags = TME_LEAVE;
		tme.hwndTrack = hwnd;
		TrackMouseEvent(&tme);
	} else if (msg == WM_MOUSELEAVE) {
		TabSetHot(hwnd, -1);
		TabSetHotClose(hwnd, -1, POINT{ -1, -1 });
		TabTooltipHide();
	} else if (msg == WM_PAINT) {
		const LRESULT result = DefSubclassProc(hwnd, msg, wParam, lParam);
		RECT rc;
		GetClientRect(hwnd, &rc);
		const TabBarColors colors = GetTabBarColors();
		HDC hdc = GetDC(hwnd);
		// comctl32 fills the area right of the last tab with the window colour;
		// keep the whole strip on one tone instead
		if (s_iTabCount > 0) {
			RECT rcLast{};
			if (SendMessage(hwnd, TCM_GETITEMRECT, static_cast<WPARAM>(s_iTabCount - 1), AsInteger<LPARAM>(&rcLast))) {
				if (rcLast.right < rc.right) {
					RECT rcEmpty = { rcLast.right, rc.top, rc.right, rc.bottom };
					HBRUSH hbrEmpty = CreateSolidBrush(colors.crBack);
					FillRect(hdc, &rcEmpty, hbrEmpty);
					DeleteObject(hbrEmpty);
				}
			}
		}
		// comctl32 paints a light 3D edge along the bottom of the strip; it glares
		// in dark mode, so cover it with the theme separator colour
		const int edge = MulDiv(2, static_cast<int>(g_uCurrentDPI), 96);
		if (rc.bottom - rc.top > edge) {
			RECT rcEdge = { rc.left, rc.bottom - edge, rc.right, rc.bottom };
			HBRUSH hbr = CreateSolidBrush(colors.crSeparator);
			FillRect(hdc, &rcEdge, hbr);
			DeleteObject(hbr);
		}
		// the control's own 3D frame is repainted after the owner draw items
		TabRepairItemFrames(hdc);
		ReleaseDC(hwnd, hdc);
		return result;
	}
	if (msg == WM_LBUTTONDOWN || msg == WM_RBUTTONDOWN || msg == WM_MBUTTONDOWN) {
		TabTooltipHide();
	}
	if (msg == WM_MBUTTONUP || msg == WM_LBUTTONDBLCLK) {
		POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
		if (msg == WM_MBUTTONUP) {
			// middle click closes the tab under the pointer, like a browser
			TCHITTESTINFO hti{};
			hti.pt = pt;
			const int index = static_cast<int>(SendMessage(hwnd, TCM_HITTEST, 0, AsInteger<LPARAM>(&hti)));
			if (index >= 0) {
				TabCloseIndex(index);
				return 0;
			}
		} else {
			// double click closes the tab too, but not on the close button: the first
			// click there has already closed the tab, and the second one would land on
			// whichever tab slid under the pointer
			TCHITTESTINFO hti{};
			hti.pt = pt;
			const int index = static_cast<int>(SendMessage(hwnd, TCM_HITTEST, 0, AsInteger<LPARAM>(&hti)));
			if (index >= 0) {
				RECT rcItem{};
				RECT rcClose;
				SendMessage(hwnd, TCM_GETITEMRECT, index, AsInteger<LPARAM>(&rcItem));
				TabCloseRect(rcItem, rcClose);
				const bool bJustClosed = (GetTickCount() - s_dwTabCloseTick) < 500;
				if (!PtInRect(&rcClose, pt) && !bJustClosed) {
					TabCloseIndex(index);
					return 0;
				}
			} else if (bTabBarDoubleClickNew) {
				// double click on the blank area right of the last tab: new blank document
				bool bEmptyArea = (s_iTabCount == 0);
				if (!bEmptyArea) {
					RECT rcLast{};
					if (SendMessage(hwnd, TCM_GETITEMRECT, static_cast<WPARAM>(s_iTabCount - 1), AsInteger<LPARAM>(&rcLast))) {
						bEmptyArea = pt.x >= rcLast.right;
					}
				}
				if (bEmptyArea && s_iTabCount < NP2_TAB_MAX) {
					TabNewEmpty();
					return 0;
				}
			}
		}
	}
	if (msg == WM_LBUTTONUP || msg == WM_RBUTTONUP) {
		POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
		TCHITTESTINFO hti{};
		hti.pt = pt;
		const int index = static_cast<int>(SendMessage(hwnd, TCM_HITTEST, 0, AsInteger<LPARAM>(&hti)));
		if (index >= 0) {
			if (msg == WM_RBUTTONUP) {
				TabSwitchTo(index);
				ShowTabMenu(hwnd, pt);
				return 0;
			}
			RECT rcItem{};
			SendMessage(hwnd, TCM_GETITEMRECT, index, AsInteger<LPARAM>(&rcItem));
			RECT rcClose;
			TabCloseRect(rcItem, rcClose);
			if (PtInRect(&rcClose, pt)) {
				s_dwTabCloseTick = GetTickCount();
				TabCloseIndex(index);
				return 0;
			}
		}
	}
	if (msg == WM_ERASEBKGND) {
		HDC hdc = AsPointer<HDC>(wParam);
		RECT rc;
		GetClientRect(hwnd, &rc);
		const TabBarColors colors = GetTabBarColors();
		HBRUSH hbr = CreateSolidBrush(colors.crBack);
		FillRect(hdc, &rc, hbr);
		DeleteObject(hbr);
		return 1;
	}
	return DefSubclassProc(hwnd, msg, wParam, lParam);
}

// The font the rest of the UI uses: the system message font, the same face the
// menus, dialogs and toolbars are drawn with.  Labels are a touch larger than
// the menus, so the height alone is scaled up.  Returns an owned font or null.
static constexpr int TabLabelPercent = 110;

static HFONT TabBar_BuildFont() noexcept {
	NONCLIENTMETRICS ncm{};
	ncm.cbSize = sizeof(ncm);
	if (!SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0)) {
		return nullptr;
	}
	LOGFONT lf = ncm.lfMessageFont;
	const int height = (lf.lfHeight < 0) ? -lf.lfHeight : lf.lfHeight;
	int scaled = (height * TabLabelPercent + 50) / 100;
	if (scaled <= 0) {
		scaled = height;
	}
	lf.lfHeight = (lf.lfHeight < 0) ? -scaled : scaled;
	return CreateFontIndirect(&lf);
}

// Last resort: whatever the window got, then the shell font.  Not owned.
static HFONT TabBar_FallbackFont(HWND hwnd) noexcept {
	HFONT hfont = (hwnd != nullptr) ? GetWindowFont(hwnd) : nullptr;
	if (hfont == nullptr) {
		hfont = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
	}
	return hfont;
}

static void CreateTabBar(HWND hwnd, HINSTANCE hInstance) noexcept {
	// the sizes must be known before creation: TCS_OWNERDRAWFIXED asks for the
	// item size (WM_MEASUREITEM) while the control is being created
	HFONT hfontTabs = TabBar_BuildFont();
	const HFONT hfontUse = (hfontTabs != nullptr) ? hfontTabs : TabBar_FallbackFont(hwnd);
	{
		HDC hdc = GetDC(hwnd);
		if (hdc != nullptr) {
			// labels follow the UI font, same as the menus
			HGDIOBJ hOld = SelectObject(hdc, hfontUse);
			TEXTMETRIC tm{};
			GetTextMetrics(hdc, &tm);
			cyTabStrip = tm.tmHeight + MulDiv(12, static_cast<int>(g_uCurrentDPI), 96);
			// fixed owner draw items are sized once, so pick a width that fits
			// typical file names; longer ones are ellipsized
			SIZE size{};
			if (GetTextExtentPoint32(hdc, L"000000000000000000000000", 24, &size)) {
				cxTabItem = size.cx + MulDiv(16, static_cast<int>(g_uCurrentDPI), 96);
			}
			SelectObject(hdc, hOld);
			ReleaseDC(hwnd, hdc);
		}
	}
	if (cyTabStrip <= 0) {
		cyTabStrip = MulDiv(22, static_cast<int>(g_uCurrentDPI), 96);
	}
	if (cxTabItem <= 0) {
		cxTabItem = MulDiv(160, static_cast<int>(g_uCurrentDPI), 96);
	}

	hwndTab = CreateWindowEx(0, WC_TABCONTROL, nullptr,
							 WS_CHILD | WS_CLIPSIBLINGS | TCS_FOCUSNEVER | TCS_OWNERDRAWFIXED | TCS_FIXEDWIDTH,
							 0, 0, 0, 0, hwnd,
							 AsPointer<HMENU, ULONG_PTR>(IDC_TABS), hInstance, nullptr);
	if (hwndTab == nullptr) {
		if (hfontTabs != nullptr) {
			DeleteObject(hfontTabs);
		}
		return;
	}
	SetWindowSubclass(hwndTab, TabSubclassProc, 1, 0);
	// own tooltip: the control only shows the (ellipsized) label, this one shows
	// the full document path; it is tracked manually from TabSubclassProc
	s_hwndTabTip = CreateWindowEx(WS_EX_TOPMOST, TOOLTIPS_CLASS, nullptr,
								  WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
								  CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
								  hwndTab, nullptr, hInstance, nullptr);
	if (s_hwndTabTip != nullptr) {
		SendMessage(s_hwndTabTip, TTM_SETMAXTIPWIDTH, 0, MulDiv(800, static_cast<int>(g_uCurrentDPI), 96));
		s_tiTabTip = {};
		s_tiTabTip.cbSize = sizeof(s_tiTabTip);
		s_tiTabTip.uFlags = TTF_TRACK | TTF_ABSOLUTE;
		s_tiTabTip.hwnd = hwndTab;
		s_tiTabTip.uId = 1;
		s_tiTabTip.lpszText = s_szTabTipText;
		SendMessage(s_hwndTabTip, TTM_ADDTOOL, 0, AsInteger<LPARAM>(&s_tiTabTip));
	}
	s_iTabTipIndex = -1;
	if (hfontTabs != nullptr) {
		if (s_hTabFont != nullptr) {
			DeleteObject(s_hTabFont);
		}
		s_hTabFont = hfontTabs;
	}
	SendMessage(hwndTab, WM_SETFONT, AsInteger<WPARAM>(hfontUse), TRUE);
	// owner draw fixed items take their size from TCM_SETITEMSIZE, not WM_MEASUREITEM
	TabApplyItemWidth();

	// tab 0 is the document Scintilla created together with the edit control
	s_iTabCount = 1;
	s_iTabActive = 0;
	memset(&s_tab[0], 0, sizeof(EditorTabState));
	s_tab[0].doc = TabGetDocPointer();
	// the view owns one reference; keep our own so the document survives a switch
	SciCall_AddRefDocument(s_tab[0].doc);
	s_tab[0].pLex = pLexCurrent;
	TabSaveState();
	TabUpdateVisibility(hwnd);
}

// Rebuild the scaled UI font for the tab labels and re-measure the strip, so a
// larger system font does not clip them.
void TabBar_RefreshFont() noexcept {
	const UINT dpi = static_cast<UINT>(g_uCurrentDPI);
	HWND hwndHost = (hwndMain != nullptr) ? hwndMain : hwndTab;
	HFONT hfontNew = TabBar_BuildFont();
	HFONT hfont = (hfontNew != nullptr) ? hfontNew : TabBar_FallbackFont(hwndHost);
	if (hfont == nullptr) {
		return;
	}
	HWND hwndMeasure = (hwndTab != nullptr) ? hwndTab : hwndMain;
	if (hwndMeasure == nullptr) {
		return;
	}
	int stripHeight = cyTabStrip;
	HDC hdc = GetDC(hwndMeasure);
	if (hdc != nullptr) {
		HGDIOBJ hOld = SelectObject(hdc, hfont);
		TEXTMETRIC tm{};
		if (GetTextMetrics(hdc, &tm)) {
			stripHeight = tm.tmHeight + MulDiv(12, static_cast<int>(dpi), 96);
		}
		SelectObject(hdc, hOld);
		ReleaseDC(hwndMeasure, hdc);
	}
	if (hwndTab == nullptr) {
		if (hfontNew != nullptr) {
			DeleteObject(hfontNew);
		}
		return;
	}
	SendMessage(hwndTab, WM_SETFONT, AsInteger<WPARAM>(hfont), TRUE);
	if (hfontNew != nullptr && hfontNew != s_hTabFont) {
		HFONT hOldFont = s_hTabFont;
		s_hTabFont = hfontNew;
		if (hOldFont != nullptr) {
			DeleteObject(hOldFont);
		}
	}
	if (stripHeight > 0 && stripHeight != cyTabStrip) {
		cyTabStrip = stripHeight;
		TabApplyItemWidth();
		RECT rc;
		GetClientRect(hwndMain, &rc);
		MsgSize(hwndMain, SIZE_RESTORED, MAKELPARAM(rc.right, rc.bottom));
	}
	InvalidateRect(hwndTab, nullptr, TRUE);
}

void UpdateBookmarkMarginWidth() noexcept {
	// see LineMarker::Draw() for minDim.
	const int width = (bShowBookmarkMargin || iChangeHistoryMarker != SC_CHANGE_HISTORY_DISABLED) ? SciCall_TextHeight() - 2 : 0;
	// 16px for XPM bookmark symbol.
	//const int width = (bShowBookmarkMargin || iChangeHistoryMarker != SC_CHANGE_HISTORY_DISABLED) ? max(SciCall_TextHeight() - 2, 16) : 0;
	SciCall_SetMarginWidth(MarginNumber_Bookmark, width);
}

void SetWrapVisualFlags() noexcept {
	if (bShowWordWrapSymbols) {
		int wrapVisualFlags = 0;
		int wrapVisualFlagsLocation = 0;
		if (iWordWrapSymbols == 0) {
			iWordWrapSymbols = EditWrapSymbol_DefaultValue;
		}
		switch (iWordWrapSymbols % 10) {
		case EditWrapSymbolBefore_NearText:
			wrapVisualFlags |= SC_WRAPVISUALFLAG_END;
			wrapVisualFlagsLocation |= SC_WRAPVISUALFLAGLOC_END_BY_TEXT;
			break;
		case EditWrapSymbolBefore_NearBorder:
			wrapVisualFlags |= SC_WRAPVISUALFLAG_END;
			break;
		}
		switch (iWordWrapSymbols / 10) {
		case EditWrapSymbolAfter_NearText:
			wrapVisualFlags |= SC_WRAPVISUALFLAG_START;
			wrapVisualFlagsLocation |= SC_WRAPVISUALFLAGLOC_START_BY_TEXT;
			break;
		case EditWrapSymbolAfter_NearBorder:
			wrapVisualFlags |= SC_WRAPVISUALFLAG_START;
			break;
		case EditWrapSymbolAfter_LineNumberMargin:
			wrapVisualFlags |= SC_WRAPVISUALFLAG_MARGIN;
			if (!bShowLineNumbers) {
				bShowLineNumbers = true;
				UpdateLineNumberWidth();
			}
			break;
		}
		SciCall_SetWrapVisualFlagsLocation(wrapVisualFlagsLocation);
		SciCall_SetWrapVisualFlags(wrapVisualFlags);
	} else {
		SciCall_SetWrapVisualFlags(SC_WRAPVISUALFLAG_NONE);
	}
}

//=============================================================================
//
// EditCreate()
//
void EditCreate(HWND hwndParent) noexcept {
	const DWORD dwExStyle = IsAppThemed() ? 0 : WS_EX_CLIENTEDGE;
	HWND hwnd = CreateWindowEx(dwExStyle,
						  L"Scintilla",
						  nullptr,
						  WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
						  0, 0, 0, 0,
						  hwndParent,
						  AsPointer<HMENU, ULONG_PTR>(IDC_EDIT),
						  g_hInstance,
						  nullptr);
	hwndEdit = hwnd;
	InitScintillaHandle(hwnd);
	VimInstall(hwnd);
	if (bVimModeInit) {
		VimSetEnabled(true);
	}
	//SciInitThemes(hwnd);
	if (DarkMode_IsActive()) {
		DarkMode_UseDarkScrollBar(hwnd);
	}
	if (bEditLayoutRTL) {
		SetWindowLayoutRTL(hwnd, true);
	}

	Style_InitDefaultColor();
	SciCall_SetTechnology(iRenderingTechnology);
	SciCall_SetBidirectional(iBidirectional);
	SciCall_SetIMEInteraction(bUseInlineIME);
	SciCall_SetPasteConvertEndings(true);
	SciCall_SetModEventMask(SC_MOD_INSERTTEXT | SC_MOD_DELETETEXT);
	SciCall_SetCommandEvents(false);
	SciCall_UsePopUp(SC_POPUP_NEVER);
	SciCall_SetScrollWidthTracking(true);
	SciCall_SetEndAtLastLine(iEndAtLastLine);
	SciCall_SetCaretSticky(SC_CARETSTICKY_OFF);
	SciCall_SetXCaretPolicy(CARET_SLOP | CARET_EVEN, 50);
	SciCall_SetYCaretPolicy(CARET_EVEN, 0);
	SciCall_SetMultipleSelection(iSelectOption & SelectOption_EnableMultipleSelection);
	SciCall_SetAdditionalSelectionTyping(true);
	SciCall_SetMultiPaste(SC_MULTIPASTE_EACH);
	SciCall_SetVirtualSpaceOptions(SCVS_RECTANGULARSELECTION);
	SciCall_SetAdditionalCaretsBlink(true);
	SciCall_SetAdditionalCaretsVisible(true);
	SciCall_SetIdleStyling(NP2_LEXER_IDLE_STYLING);

	SciCall_AssignCmdKey((SCK_NEXT + (SCMOD_CTRL << 16)), SCI_PARADOWN);
	SciCall_AssignCmdKey((SCK_PRIOR + (SCMOD_CTRL << 16)), SCI_PARAUP);
	SciCall_AssignCmdKey((SCK_NEXT + ((SCMOD_CTRL | SCMOD_SHIFT) << 16)), SCI_PARADOWNEXTEND);
	SciCall_AssignCmdKey((SCK_PRIOR + ((SCMOD_CTRL | SCMOD_SHIFT) << 16)), SCI_PARAUPEXTEND);
	SciCall_AssignCmdKey((SCK_HOME + (SCMOD_NORM << 16)), SCI_VCHOMEWRAP);
	SciCall_AssignCmdKey((SCK_END + (SCMOD_NORM << 16)), SCI_LINEENDWRAP);
	SciCall_AssignCmdKey((SCK_HOME + (SCMOD_SHIFT << 16)), SCI_VCHOMEWRAPEXTEND);
	SciCall_AssignCmdKey((SCK_END + (SCMOD_SHIFT << 16)), SCI_LINEENDWRAPEXTEND);

	iRenderingTechnology = SciCall_GetTechnology();
	iBidirectional = SciCall_GetBidirectional();

	SciCall_SetZoom(iZoomLevel);
	// Tabs
	SciCall_SetTabWidth(tabSettings.globalTabWidth);
	SciCall_SetIndent(tabSettings.globalIndentWidth);
	SciCall_SetUseTabs(!tabSettings.globalTabsAsSpaces);
	SciCall_SetTabIndents(tabSettings.bTabIndents);
	SciCall_SetBackSpaceUnIndents(tabSettings.bBackspaceUnindents);

	// Indent Guides
	Style_SetIndentGuides(bShowIndentGuides);

	// Word wrap
	SciCall_SetWrapMode(fWordWrapG ? iWordWrapMode : SC_WRAP_NONE);
	EditSetWrapIndentMode(tabSettings.globalTabWidth, tabSettings.globalIndentWidth);
	SetWrapVisualFlags();

	if (bShowUnicodeControlCharacter) {
		EditShowUnicodeControlCharacter(true);
	}

	// current line
	SciCall_SetCaretLineVisibleAlways(true);
	SciCall_SetCaretLineHighlightSubLine(bHighlightCurrentSubLine);

	// Long Lines
	if (bMarkLongLines) {
		SciCall_SetEdgeMode((iLongLineMode == EDGE_LINE) ? EDGE_LINE : EDGE_BACKGROUND);
		Style_SetLongLineColors();
	} else {
		SciCall_SetEdgeMode(EDGE_NONE);
	}
	SciCall_SetEdgeColumn(iLongLinesLimitG);

	// Margins
	SciCall_SetMarginSensitive(MarginNumber_Bookmark, true);
	SciCall_SetMarginCursor(MarginNumber_Bookmark, SC_CURSORARROW);
	SciCall_SetMarginType(MarginNumber_CodeFolding, SC_MARGIN_SYMBOL);
	SciCall_SetMarginMask(MarginNumber_CodeFolding, SC_MASK_FOLDERS);
	SciCall_SetMarginSensitive(MarginNumber_CodeFolding, true);
	// only select sub line of wrapped line
	SciCall_SetMarginOptions(bWordWrapSelectSubLine ? SC_MARGINOPTION_SUBLINESELECT : SC_MARGINOPTION_NONE);
	// Code folding, Box tree
	SciCall_MarkerDefine(SC_MARKNUM_FOLDEROPEN, SC_MARK_BOXMINUS);
	SciCall_MarkerDefine(SC_MARKNUM_FOLDER, SC_MARK_BOXPLUS);
	SciCall_MarkerDefine(SC_MARKNUM_FOLDERSUB, SC_MARK_VLINE);
	SciCall_MarkerDefine(SC_MARKNUM_FOLDERTAIL, SC_MARK_LCORNER);
	SciCall_MarkerDefine(SC_MARKNUM_FOLDEREND, SC_MARK_BOXPLUSCONNECTED);
	SciCall_MarkerDefine(SC_MARKNUM_FOLDEROPENMID, SC_MARK_BOXMINUSCONNECTED);
	SciCall_MarkerDefine(SC_MARKNUM_FOLDERMIDTAIL, SC_MARK_TCORNER);
#if NP2_DEBUG_CODE_FOLDING
	SciCall_SetFoldFlags(SC_FOLDFLAG_LEVELNUMBERS);
#endif
	SciCall_SetAutomaticFold(SC_AUTOMATICFOLD_SHOW | SC_AUTOMATICFOLD_CLICK | SC_AUTOMATICFOLD_CHANGE);
	SciCall_FoldDisplayTextSetStyle(SC_FOLDDISPLAYTEXT_BOXED);
	const char *text = GetFoldDisplayEllipsis(SC_CP_UTF8, 0); // internal default encoding
	SciCall_SetDefaultFoldDisplayText(text);
	// highlight current folding block
	SciCall_MarkerEnableHighlight(bHighlightCurrentBlock);
	SciCall_BraceHighlightIndicator(true, IndicatorNumber_MatchBrace);
	SciCall_BraceBadLightIndicator(true, IndicatorNumber_MatchBraceError);

	// CallTip
	SciCall_SetMouseDwellTime((callTipInfo.showCallTip == ShowCallTip_None)? SC_TIME_FOREVER : CallTipDefaultMouseDwellTime);

	// Nonprinting characters
	SciCall_SetViewWS(bViewWhiteSpace ? SCWS_VISIBLEALWAYS : SCWS_INVISIBLE);
	SciCall_SetViewEOL(bViewEOLs);
	SciCall_SetAutoInsertMask(autoCompletionConfig.fAutoInsertMask);
}

void EditReplaceDocument(HANDLE pdoc) noexcept {
	const UINT cpEdit = SciCall_GetCodePage();
	SciCall_SetDocPointer(pdoc);
	// reduce reference count to 1
	SciCall_ReleaseDocument(pdoc);
	SciCall_SetCodePage(cpEdit);
	SciCall_SetEOLMode(iCurrentEOLMode);
}

//=============================================================================
//
// MsgCreate() - Handles WM_CREATE
//
//
LRESULT MsgCreate(HWND hwnd, WPARAM wParam, LPARAM lParam) noexcept {
	UNREFERENCED_PARAMETER(wParam);
	hwndMain = hwnd;
	g_uCurrentDPI = GetWindowDPI(hwnd);
	hmenuMain = GetMenu(hwnd);
	{
		// localized resource DLLs may not carry the newer menu item yet
		HMENU hmenuSettings = nullptr;
		const int iMenuCount = GetMenuItemCount(hmenuMain);
		for (int i = 0; i < iMenuCount; i++) {
			HMENU hmenuSub = GetSubMenu(hmenuMain, i);
			if (hmenuSub && GetMenuState(hmenuSub, IDM_SET_SYSTEM_INTEGRATION, MF_BYCOMMAND) != static_cast<UINT>(-1)) {
				hmenuSettings = hmenuSub;
				break;
			}
		}
		if (hmenuSettings && GetMenuState(hmenuSettings, IDM_FILE_ASSOCIATIONS, MF_BYCOMMAND) == static_cast<UINT>(-1)) {
			WCHAR szText[MAX_PATH];
			wcscpy(szText, L"File Type &Associations...");
			GetString(IDS_FILE_ASSOC_MENU, szText, COUNTOF(szText));
			AppendMenu(hmenuSettings, MF_SEPARATOR, 0, nullptr);
			AppendMenu(hmenuSettings, MF_STRING, IDM_FILE_ASSOCIATIONS, szText);
		}
	}
#if NP2_ENABLE_APP_LOCALIZATION_DLL
	// drop language entries whose resource DLL is not shipped
	PruneUnavailableLanguages(hmenuMain);
#endif
	hCurrentMonitor = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
	if (DarkMode_IsActive()) {
		DarkMode_SetDarkTitleBar(hwnd, TRUE);
	}
	Style_DetectBaseFontSize(hCurrentMonitor);

	// Setup edit control
	// create edit control with zero size to avoid
	// a white/black window fades out on startup when using Direct2D.
	EditCreate(hwnd);

	HINSTANCE hInstance = (AsPointer<LPCREATESTRUCT>(lParam))->hInstance;

	// Create Toolbar and Statusbar
	CreateBars(hwnd, hInstance);

	// Tab bar, hidden until a second document is opened
	CreateTabBar(hwnd, hInstance);
	// styles and fonts are loaded by now, pick up the configured label font
	TabBar_RefreshFont();

	// Window Initialization

	(void)CreateWindowEx(0,
		WC_STATIC,
		szCurFile,
		WS_CHILD | WS_CLIPSIBLINGS | WS_CLIPCHILDREN,
		0, 0, 0, 0,
		hwnd,
		AsPointer<HMENU, ULONG_PTR>(IDC_FILENAME),
		hInstance,
		nullptr);

	// Drag & Drop
#if 0//_WIN32_WINNT >= _WIN32_WINNT_WIN7
	// enable drop file onto non-client area for elevated Notepad5
	ChangeWindowMessageFilterEx(hwnd, WM_DROPFILES, MSGFLT_ADD, nullptr);
	ChangeWindowMessageFilterEx(hwnd, WM_COPYDATA, MSGFLT_ADD, nullptr);
	ChangeWindowMessageFilterEx(hwnd, 0x0049 /*WM_COPYGLOBALDATA*/, MSGFLT_ADD, nullptr);
#endif

	// File MRU
	const int flags = MRUFlags_FilePath | (static_cast<int>(flagRelativeFileMRU) * MRUFlags_RelativePath) | (static_cast<int>(flagPortableMyDocs) * MRUFlags_PortableMyDocs);
	mruFile.Init(MRU_KEY_RECENT_FILES, iMaxRecentFiles, flags, false);
	return 0;
}

//=============================================================================
//
// CreateBars() - Create Toolbar and Statusbar
//
// The colour key for the toolbar bitmaps is read from the bitmap itself instead
// of relying on CLR_DEFAULT: after the dark mode inversion the background turns
// white, and a key that does not match it leaves white blocks behind every glyph.
static COLORREF Toolbar_BitmapKeyColor(HBITMAP hbmp) noexcept {
	BITMAP bmp{};
	if (!GetObject(hbmp, sizeof(BITMAP), &bmp) || bmp.bmBits == nullptr) {
		return CLR_DEFAULT;
	}
	const BYTE *p = static_cast<const BYTE *>(bmp.bmBits);
	if (bmp.bmBitsPixel == 32) {
		const RGBQUAD q = *reinterpret_cast<const RGBQUAD *>(p);
		return RGB(q.rgbRed, q.rgbGreen, q.rgbBlue);
	}
	if (bmp.bmBitsPixel == 24) {
		// BMP stores the channels as B, G, R
		return RGB(p[2], p[1], p[0]);
	}
	return CLR_DEFAULT;
}

// An image list created with ILC_COLOR32 takes the alpha channel of a 32bpp
// bitmap and ignores the mask colour, so a bitmap whose alpha bytes are all 255
// (every BMP saved by GDI) is drawn opaque: the whole cell shows up as a black
// or white block with the glyph barely visible. Rebuild the bitmap with the
// background key colour turned into alpha 0 and everything else opaque, which
// makes the cells transparent no matter which theme painted them.
static HBITMAP Toolbar_BitmapToAlpha(HBITMAP hbmp, COLORREF crKey) noexcept {
	BITMAP bmp{};
	if (!GetObject(hbmp, sizeof(BITMAP), &bmp) || bmp.bmBits == nullptr ||
		(bmp.bmBitsPixel != 32 && bmp.bmBitsPixel != 24)) {
		return nullptr;
	}
	const int cx = bmp.bmWidth;
	const int cy = bmp.bmHeight < 0 ? -bmp.bmHeight : bmp.bmHeight;
	if (cx <= 0 || cy <= 0) {
		return nullptr;
	}
	BITMAPINFO bi{};
	bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bi.bmiHeader.biWidth = cx;
	bi.bmiHeader.biHeight = -cy;	// top-down, so row 0 is the top of the image
	bi.bmiHeader.biPlanes = 1;
	bi.bmiHeader.biBitCount = 32;
	bi.bmiHeader.biCompression = BI_RGB;
	void *pvBits = nullptr;
	HBITMAP hbmpAlpha = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &pvBits, nullptr, 0);
	if (hbmpAlpha == nullptr || pvBits == nullptr) {
		DeleteObject(hbmpAlpha);
		return nullptr;
	}
	const BYTE bKeyR = GetRValue(crKey);
	const BYTE bKeyG = GetGValue(crKey);
	const BYTE bKeyB = GetBValue(crKey);
	const BYTE *pSrc = static_cast<const BYTE *>(bmp.bmBits);
	const ptrdiff_t cbRowSrc = ((static_cast<ptrdiff_t>(bmp.bmWidth) * bmp.bmBitsPixel / 8 + 3) & ~ptrdiff_t(3));
	const bool bTopDown = bmp.bmHeight < 0;
	BYTE *pDst = static_cast<BYTE *>(pvBits);
	for (int y = 0; y < cy; y++) {
		const BYTE *src = pSrc + (bTopDown ? y : cy - 1 - y) * cbRowSrc;
		BYTE *dst = pDst + static_cast<ptrdiff_t>(y) * cx * 4;
		for (int x = 0; x < cx; x++) {
			const bool bKey = src[0] == bKeyB && src[1] == bKeyG && src[2] == bKeyR;
			dst[0] = src[0];
			dst[1] = src[1];
			dst[2] = src[2];
			dst[3] = bKey ? 0 : 255;
			src += bmp.bmBitsPixel / 8;
			dst += 4;
		}
	}
	return hbmpAlpha;
}

// A bitmap whose alpha channel varies is already a proper alpha image (the
// Lucide strips rendered by build\icons\render_icons.ps1 are). Those must be
// handed to the image list untouched: keying their background would turn every
// pixel transparent, because the whole strip is a single flat grey.
static bool Toolbar_BitmapHasAlpha(HBITMAP hbmp) noexcept {
	BITMAP bmp{};
	if (!GetObject(hbmp, sizeof(BITMAP), &bmp) || bmp.bmBits == nullptr || bmp.bmBitsPixel != 32) {
		return false;
	}
	const BYTE *p = static_cast<const BYTE *>(bmp.bmBits);
	const ptrdiff_t cpx = static_cast<ptrdiff_t>(bmp.bmWidth) * bmp.bmHeight;
	for (ptrdiff_t i = 0; i < cpx; i++) {
		if (p[i * 4 + 3] != 255) {
			return true;
		}
	}
	return false;
}

static void Toolbar_SetImageList(HWND hwndToolbar, HBITMAP hbmp, COLORREF crKey, WPARAM msgSetList) noexcept {
	BITMAP bmp{};
	GetObject(hbmp, sizeof(BITMAP), &bmp);
	HIMAGELIST himl = ImageList_Create(bmp.bmHeight, bmp.bmHeight, ILC_COLOR32 | ILC_MASK, 0, 0);
	if (Toolbar_BitmapHasAlpha(hbmp)) {
		ImageList_Add(himl, hbmp, nullptr);
	} else {
		HBITMAP hbmpAlpha = Toolbar_BitmapToAlpha(hbmp, crKey);
		if (hbmpAlpha != nullptr) {
			ImageList_Add(himl, hbmpAlpha, nullptr);
			DeleteObject(hbmpAlpha);
		} else {
			ImageList_AddMasked(himl, hbmp, crKey);
		}
	}
	SendMessage(hwndToolbar, msgSetList, 0, AsInteger<LPARAM>(himl));
}

// The wrapable toolbar reports the height it needs for its current width, but
// the band and the rebar keep the height they were created with, clipping every
// row that wrapped below the first.  Follow the toolbar height with the band.
static void ToolbarSyncHeight() noexcept {
	if (hwndToolbar == nullptr || hwndReBar == nullptr) {
		return;
	}
	RECT rcToolbar{};
	if (!GetWindowRect(hwndToolbar, &rcToolbar)) {
		return;
	}
	const int cyToolbar = rcToolbar.bottom - rcToolbar.top;
	if (cyToolbar <= 0) {
		return;
	}
	auto setBandHeight = [](int cyChild) noexcept {
		REBARBANDINFO band{};
		band.cbSize = sizeof(band);
		band.fMask = RBBIM_CHILDSIZE;
		band.cyMinChild = cyToolbarRow;
		band.cyChild = cyChild;
		band.cyMaxChild = 0x7FFF;
		band.cyIntegral = 1;
		SendMessage(hwndReBar, RB_SETBANDINFO, 0, AsInteger<LPARAM>(&band));
	};
	setBandHeight(cyToolbar);
	RECT rcBand{};
	SendMessage(hwndReBar, RB_GETRECT, 0, AsInteger<LPARAM>(&rcBand));
	// the rebar adds its own frame around the band height
	const int cyDelta = (rcBand.bottom - rcBand.top) - cyToolbar;
	if (cyDelta != 0) {
		setBandHeight(max(cyToolbar - cyDelta, cyToolbarRow));
	}
}

void CreateBars(HWND hwnd, HINSTANCE hInstance) noexcept {
	constexpr DWORD dwToolbarStyle = WS_TOOLBAR;
	hwndToolbar = CreateWindowEx(0, TOOLBARCLASSNAME, nullptr, dwToolbarStyle,
								 0, 0, 0, 0, hwnd, AsPointer<HMENU, ULONG_PTR>(IDC_TOOLBAR), hInstance, nullptr);

	SendMessage(hwndToolbar, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);

	bool internalBitmap = false;
	const int scale = iAutoScaleToolbar;
#if NP2_ENABLE_HIDPI_IMAGE_RESOURCE
	const UINT dpi = (scale > USER_DEFAULT_SCREEN_DPI) ? (g_uCurrentDPI + scale - USER_DEFAULT_SCREEN_DPI) : g_uCurrentDPI;
#else
	const int dpi = g_uCurrentDPI;
#endif
	// Add normal Toolbar Bitmap
	HBITMAP hbmp = nullptr;
	if (tchToolbarBitmap != nullptr) {
		hbmp = LoadBitmapFile(tchToolbarBitmap);
	}
	if (hbmp == nullptr) {
		internalBitmap = true;
		const int resource = GetBitmapResourceIdForDPI(IDB_TOOLBAR16, dpi);
		hbmp = static_cast<HBITMAP>(LoadImage(g_exeInstance, MAKEINTRESOURCE(resource), IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION));
	}
	// Dark mode: invert achromatic (dark gray) toolbar icon pixels to light so
	// they stay legible against the dark toolbar background. MakeDarkModeBitmap()
	// is a no-op for colorful icons, and it requires a DIB section (bmBits), so
	// it must run before the DPI resize below: ResizeImageForDPI() can return a
	// plain DDB where bmBits is null.
	// The decision is taken from the colour the band is actually painted with,
	// not from the dark mode flag: a light band that gets inverted icons ends up
	// drawing white line art on a white background, which is invisible.
	{
		const COLORREF crBack = DarkMode_GetRebarBackColor();
		const int iLuma = (GetRValue(crBack) * 30 + GetGValue(crBack) * 59 + GetBValue(crBack) * 11) / 100;
		if (iLuma < 128) {
			MakeDarkModeBitmap(hbmp);
		}
	}
	if (scale != 0) {
		hbmp = ResizeImageForDPI(hbmp, dpi);
	}
	// ResizeImageForDPI() can hand back a plain device dependent bitmap, whose
	// pixels live in the driver and are not readable through bmBits. Both the key
	// lookup and the alpha rebuild need the pixels, so force a DIB section here.
	{
		BITMAP bmpProbe{};
		GetObject(hbmp, sizeof(BITMAP), &bmpProbe);
		if (bmpProbe.bmBits == nullptr) {
			HBITMAP hbmpDib = static_cast<HBITMAP>(CopyImage(hbmp, IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION));
			if (hbmpDib != nullptr) {
				DeleteObject(hbmp);
				hbmp = hbmpDib;
			}
		}
	}

	BITMAP bmp;
	GetObject(hbmp, sizeof(BITMAP), &bmp);
	const COLORREF crKey = Toolbar_BitmapKeyColor(hbmp);
	Toolbar_SetImageList(hwndToolbar, hbmp, crKey, TB_SETIMAGELIST);

	if (internalBitmap) {
		HBITMAP hbmpCopy = static_cast<HBITMAP>(CopyImage(hbmp, IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION));
		const COLORREF backColor = DarkMode_GetRebarBackColor();
		// StopWatch watch;
		// watch.Start();
		const bool fProcessed = BitmapAlphaBlend(hbmpCopy, backColor, 0x80);
		// watch.Stop();
		// watch.ShowLog("BitmapAlphaBlend");
		if (fProcessed) {
			// BitmapAlphaBlend() only moves the colour towards the band, the alpha
			// channel survives, so the disabled list goes through the same helper
			Toolbar_SetImageList(hwndToolbar, hbmpCopy, Toolbar_BitmapKeyColor(hbmpCopy), TB_SETDISABLEDIMAGELIST);
		}
		DeleteObject(hbmpCopy);
	}
	DeleteObject(hbmp);

#if NP2_ENABLE_CUSTOMIZE_TOOLBAR_LABELS
	// Load toolbar labels
	IniSectionParser section;
	constexpr DWORD cchIniSection = MAX_INI_SECTION_SIZE_TOOLBAR_LABELS;

	WCHAR * const pIniSectionBuf = section.Init(COUNTOF(tbbMainWnd), cchIniSection);
	LoadIniSection(INI_SECTION_NAME_TOOLBAR_LABELS, pIniSectionBuf, cchIniSection);
	section.ParseArray(pIniSectionBuf, FALSE);

	for (UINT i = 0; i < section.count; i++) {
		const IniKeyValueNode &node = section.nodeList[i];
		const UINT n = static_cast<UINT>(wcstol(node.key, nullptr, 10));
		if (n == 0 || n >= COUNTOF(tbbMainWnd)) {
			continue;
		}

		LPCWSTR tchDesc = node.value;
		if (StrNotEmpty(tchDesc)) {
			tbbMainWnd[n].iString = SendMessage(hwndToolbar, TB_ADDSTRING, 0, AsInteger<LPARAM>(tchDesc));
			tbbMainWnd[n].fsStyle |= BTNS_AUTOSIZE | BTNS_SHOWTEXT;
		} else {
			tbbMainWnd[n].fsStyle &= ~(BTNS_AUTOSIZE | BTNS_SHOWTEXT);
		}
	}

	section.Free();
#endif // NP2_ENABLE_CUSTOMIZE_TOOLBAR_LABELS

	SendMessage(hwndToolbar, TB_SETEXTENDEDSTYLE, 0,
				SendMessage(hwndToolbar, TB_GETEXTENDEDSTYLE, 0, 0) | TBSTYLE_EX_MIXEDBUTTONS | TBSTYLE_EX_DRAWDDARROWS);

	if (Toolbar_SetButtons(hwndToolbar, tchToolbarButtons, tbbMainWnd, COUNTOF(tbbMainWnd)) == 0) {
		Toolbar_SetButtons(hwndToolbar, DefaultToolbarButtons, tbbMainWnd, COUNTOF(tbbMainWnd));
	}

	RECT rc;
	SendMessage(hwndToolbar, TB_GETITEMRECT, 0, AsInteger<LPARAM>(&rc));
	//SendMessage(hwndToolbar, TB_SETINDENT, 2, 0);

	cachedStatusItem.updateMask = ((1 << StatusItem_ItemCount) - 1) ^ (1 << StatusItem_Empty);
	GetString(IDS_STATUSITEM_FORMAT, cachedStatusItem.tchItemFormat, COUNTOF(cachedStatusItem.tchItemFormat));
	const DWORD dwStatusbarStyle = bShowStatusbar ? (WS_CHILD | WS_CLIPSIBLINGS | WS_VISIBLE) : (WS_CHILD | WS_CLIPSIBLINGS);
	hwndStatus = CreateStatusWindow(dwStatusbarStyle, nullptr, hwnd, IDC_STATUSBAR);

	// Create ReBar and add Toolbar
	const DWORD dwReBarStyle = bShowToolbar ? (WS_REBAR | WS_VISIBLE) : WS_REBAR;
	hwndReBar = CreateWindowEx(WS_EX_TOOLWINDOW, REBARCLASSNAME, nullptr, dwReBarStyle,
							   0, 0, 0, 0, hwnd, AsPointer<HMENU, ULONG_PTR>(IDC_REBAR), hInstance, nullptr);

	REBARINFO rbi;
	rbi.cbSize = sizeof(REBARINFO);
	rbi.fMask = 0;
	rbi.himl = nullptr;
	SendMessage(hwndReBar, RB_SETBARINFO, 0, AsInteger<LPARAM>(&rbi));

	const BOOL bIsAppThemed = IsAppThemed();
	REBARBANDINFO rbBand{};
	rbBand.cbSize = sizeof(REBARBANDINFO);
	rbBand.fMask = /*RBBIM_COLORS | RBBIM_TEXT | RBBIM_BACKGROUND | */
		RBBIM_STYLE | RBBIM_CHILD | RBBIM_CHILDSIZE /*| RBBIM_SIZE*/;
	// RBBS_VARIABLEHEIGHT lets the band grow to the wrapped toolbar height;
	// RBBS_NOGRIPPER replaces RBBS_FIXEDSIZE, which also forbade that resize
	rbBand.fStyle	 = /*RBBS_CHILDEDGE |*//* RBBS_BREAK |*/ RBBS_VARIABLEHEIGHT | RBBS_NOGRIPPER /*| RBBS_GRIPPERALWAYS*/;
	if (bIsAppThemed) {
		rbBand.fStyle |= RBBS_CHILDEDGE;
	}
	rbBand.hbmBack = nullptr;
	rbBand.lpText = const_cast<LPWSTR>(L"Toolbar");
	rbBand.hwndChild = hwndToolbar;
	// the band has to shrink with the window; the toolbar wraps inside the band
	rbBand.cxMinChild = 0;
	// a row is the item height: ToolbarSyncHeight() derives the band height from
	// the toolbar window, keeping this as the floor for a single row
	cyToolbarRow = rc.bottom - rc.top;
	rbBand.cyMinChild = cyToolbarRow;
	rbBand.cyChild = cyToolbarRow;
	rbBand.cyMaxChild = 0x7FFF;
	rbBand.cyIntegral = 1;
	rbBand.cx		= 0;
	SendMessage(hwndReBar, RB_INSERTBAND, static_cast<WPARAM>(-1), AsInteger<LPARAM>(&rbBand));

	SetWindowPos(hwndReBar, nullptr, 0, 0, 0, 0, SWP_NOZORDER);
	ToolbarSyncHeight();
	GetWindowRect(hwndReBar, &rc);
	cyReBar = rc.bottom - rc.top;
	cyReBarFrame = bIsAppThemed ? 0 : 2;
	DarkMode_ApplyToBars(hwndToolbar, hwndReBar, hwndStatus);
}

void RecreateBars(HWND hwnd, HINSTANCE hInstance) noexcept {
	Toolbar_GetButtons(hwndToolbar, TOOLBAR_COMMAND_BASE, tchToolbarButtons, COUNTOF(tchToolbarButtons));

	DestroyWindow(hwndToolbar);
	DestroyWindow(hwndReBar);
	DestroyWindow(hwndStatus);
	CreateBars(hwnd, hInstance);
}

//=============================================================================
//
// MsgDPIChanged() - Handle WM_DPICHANGED
//
//
void MsgDPIChanged(HWND hwnd, WPARAM wParam, LPARAM lParam) noexcept {
	g_uCurrentDPI = HIWORD(wParam);
	const RECT* const rc = AsPointer<RECT *>(lParam);
	const Sci_Line iVisTopLine = SciCall_GetFirstVisibleLine();
	const Sci_Line iDocTopLine = SciCall_DocLineFromVisible(iVisTopLine);

	if (hThemeMenu) {
		CloseThemeData(hThemeMenu);
		hThemeMenu = nullptr;
	}
	bitmapCache.Invalidate();
	// recreate toolbar and statusbar
	RecreateBars(hwnd, g_hInstance);
	const int cx = rc->right - rc->left;
	const int cy = rc->bottom - rc->top;
	SetWindowPos(hwnd, nullptr, rc->left, rc->top, cx, cy, SWP_NOZORDER | SWP_NOACTIVATE);
	if (bShowToolbar) {
		// on Window 8.1 when move Notepad5 to another monitor with same scaling settings
		// WM_DPICHANGED is sent with same DPI, and WM_SIZE is not sent after WM_DPICHANGED.
		SetWindowPos(hwndReBar, nullptr, 0, 0, cx, cyReBar, SWP_NOZORDER);
	}

	Style_DetectBaseFontSize(hCurrentMonitor);
	Style_OnDPIChanged(pLexCurrent);
	SendMessage(hwndEdit, WM_DPICHANGED, wParam, lParam);
	UpdateLineNumberWidth();
	UpdateBookmarkMarginWidth();
	UpdateFoldMarginWidth();
	SciCall_SetFirstVisibleLine(iVisTopLine);
	SciCall_EnsureVisible(iDocTopLine);
	UpdateToolbar();
	UpdateStatusbar();
}

//=============================================================================
//
// MsgThemeChanged() - Handle WM_THEMECHANGED
//
//
void MsgThemeChanged(HWND hwnd, WPARAM wParam, LPARAM lParam) noexcept {
	UNREFERENCED_PARAMETER(wParam);
	UNREFERENCED_PARAMETER(lParam);

	if (hThemeMenu) {
		CloseThemeData(hThemeMenu);
		hThemeMenu = nullptr;
	}
	// reinitialize edit frame
	DWORD dwExStyle = GetWindowExStyle(hwndEdit);
	if (IsAppThemed()) {
		dwExStyle &= ~WS_EX_CLIENTEDGE;
	} else {
		dwExStyle |= WS_EX_CLIENTEDGE;
	}
	SetWindowExStyle(hwndEdit, dwExStyle);
	SetWindowPos(hwndEdit, nullptr, 0, 0, 0, 0, SWP_NOZORDER | SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE);

	// recreate toolbar and statusbar
	HINSTANCE hInstance = GetWindowInstance(hwnd);
	RecreateBars(hwnd, hInstance);

	RECT rc;
	GetClientRect(hwnd, &rc);
	SendMessage(hwnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM(rc.right, rc.bottom));
	UpdateToolbar();
	UpdateStatusbar();
	VimRefreshTheme();

	// owner drawn tab items pick their colours from the theme; repaint the strip
	if (hwndTab != nullptr) {
		InvalidateRect(hwndTab, nullptr, TRUE);
	}
	// the panes are plain controls with a palette of their own, so a theme change
	// has to be pushed into them explicitly: the sidebar list and the de/light
	// preview styles otherwise keep the look they had at creation time
	SidebarApplyTheme();
	if (hwndSidebar != nullptr) {
		InvalidateRect(hwndSidebar, nullptr, TRUE);
	}
	if (hwndSidebarHeader != nullptr) {
		InvalidateRect(hwndSidebarHeader, nullptr, TRUE);
	}
	if (hwndPreviewHeader != nullptr) {
		InvalidateRect(hwndPreviewHeader, nullptr, TRUE);
	}
	if (hwndPreview != nullptr) {
		PreviewSetupStyles();
		PreviewRender();
	}
}

//=============================================================================
//
// MsgSize() - Handles WM_SIZE
//
//
void MsgSize(HWND hwnd, WPARAM wParam, LPARAM lParam) noexcept {
	UNREFERENCED_PARAMETER(hwnd);
	if (wParam == SIZE_MINIMIZED) {
		return;
	}

	constexpr int x = 0;
	int y = 0;

	const int cx = LOWORD(lParam);
	int cy = HIWORD(lParam);

	if (bShowToolbar) {
		/*
		SendMessage(hwndToolbar, WM_SIZE, 0, 0);
		GetWindowRect(hwndToolbar, &rc);
		y = (rc.bottom - rc.top);
		cy -= (rc.bottom - rc.top);
		*/

		//SendMessage(hwndToolbar, TB_GETITEMRECT, 0, (LPARAM)&rc);
		SetWindowPos(hwndReBar, nullptr, 0, 0, cx, cyReBar, SWP_NOZORDER);
		// the width change may wrap the toolbar onto more rows (or fold it back
		// into one): grow/shrink the band and pick up the resulting rebar height
		ToolbarSyncHeight();
		RECT rcReBar{};
		if (GetWindowRect(hwndReBar, &rcReBar)) {
			cyReBar = rcReBar.bottom - rcReBar.top;
		}
		// the ReBar automatically sets the correct height
		// calling SetWindowPos() with the height of one toolbar button
		// causes the control not to temporarily use the whole client area
		// and prevents flickering

		//GetWindowRect(hwndReBar, &rc);
		y = cyReBar + cyReBarFrame;		 // define
		cy -= cyReBar + cyReBarFrame;	 // border
	}

	if (bShowStatusbar) {
		DisableDelayedStatusBarRedraw();
		SendMessage(hwndStatus, WM_SIZE, 0, 0);
		RECT rc;
		GetWindowRect(hwndStatus, &rc);
		cy -= (rc.bottom - rc.top);
	}

	// the docked panes take their slices off the editor, on the left and on the
	// right; their widths are worked out first so the tab strip can be kept
	// between them instead of running across the pane captions
	// the splitter gutter: wide enough to grab, and it sits entirely beside the pane
	// it resizes (a half covered handle was the reason the preview looked like it
	// could not be dragged at all)
	const int cxSplit = MulDiv(PaneSplitterWidth96, static_cast<int>(g_uCurrentDPI), 96);
	// the editor only needs a narrow strip left: the preview splitter is how a wide
	// pane is asked for, and preview only mode keeps no editor at all
	const int cxMinEditor = bPreviewOnly ? 0 : MulDiv(EditorMinWidth96, static_cast<int>(g_uCurrentDPI), 96);
	int cxSidebar = 0;
	if (hwndSidebar != nullptr && bSidebarVisible) {
		cxSidebar = iSidebarWidth;
		if (cxSidebar > cx - cxMinEditor) {
			cxSidebar = cx - cxMinEditor;
		}
		if (cxSidebar < 0) {
			cxSidebar = 0;
		}
	}
	const int cxSidebarTotal = (cxSidebar > 0) ? cxSidebar + cxSplit : 0;

	int cxPreview = 0;
	if (hwndPreview != nullptr && bPreviewVisible) {
		// no gutter is laid out while the pane covers the window
		const int cxGutter = bPreviewOnly ? 0 : cxSplit;
		cxPreview = bPreviewOnly ? cx - cxSidebarTotal : iPreviewWidth;
		if (cxPreview > cx - cxSidebarTotal - cxGutter - cxMinEditor) {
			cxPreview = cx - cxSidebarTotal - cxGutter - cxMinEditor;
		}
		if (cxPreview < 0) {
			cxPreview = 0;
		}
	}
	const int cxPreviewTotal = (cxPreview > 0) ? cxPreview + (bPreviewOnly ? 0 : cxSplit) : 0;

	// the panes start right under the toolbar and use the full height, the tab
	// strip is only laid out over the editor in between
	const int yPanes = y;
	const int cyPanes = cy;

	// The strip is laid out even while it is hidden: a hidden strip that keeps the
	// width it had when the preview was off comes back as a full width band over the
	// preview, with the item rects of that width still in place. Only the space it
	// takes is conditional on being shown.
	if (hwndTab != nullptr) {
		const bool bTabShown = IsWindowVisible(hwndTab) != FALSE;
		RECT rcTabOld{};
		GetWindowRect(hwndTab, &rcTabOld);
		MapWindowPoints(HWND_DESKTOP, hwndMain, reinterpret_cast<POINT *>(&rcTabOld), 2);
		const int cyTab = cyTabStrip;
		const int cxTab = max(cx - cxSidebarTotal - cxPreviewTotal, 0);
		SetWindowPos(hwndTab, nullptr, x + cxSidebarTotal, y, cxTab, cyTab, SWP_NOZORDER | SWP_NOACTIVATE);
		// fixed owner draw items take their size from here; the control ignores it
		// while its own window is still 0x0, so re-apply it after every resize
		TabApplyItemWidth();
		// A width change also has to re-place the items, not just resize them:
		// comctl32 keeps the scroll offset it used to bring the active tab into
		// view, and once the window gets narrower that offset can push every tab
		// outside the visible band - the strip then reads as empty, or as a row of
		// lone close buttons sitting where the old item rects were. Re-selecting the
		// active tab scrolls it back into view, and repainting the strip whole
		// discards whatever the previous geometry left behind.
		if (cxTab > 0) {
			SendMessage(hwndTab, TCM_SETCURSEL, s_iTabActive, 0);
			InvalidateRect(hwndTab, nullptr, TRUE);
		}
		RECT rcTabNew{};
		GetWindowRect(hwndTab, &rcTabNew);
		MapWindowPoints(HWND_DESKTOP, hwndMain, reinterpret_cast<POINT *>(&rcTabNew), 2);
		if (!EqualRect(&rcTabOld, &rcTabNew)) {
			// Whatever the strip covered before this resize belongs to nobody now: the
			// band above the preview header is window background, and the header itself
			// has not moved, so the old tab frames and their close crosses stay behind as
			// a row of x marks - visible only after the pane gets narrower, which is why
			// it showed up as "dragging the window leaves a row of crosses over the
			// preview". Repaint the whole strip row across the window, children included,
			// instead of guessing which window owns which stale pixel.
			RECT rcBand{};
			GetClientRect(hwndMain, &rcBand);
			rcBand.top = rcTabNew.top;
			rcBand.bottom = rcTabNew.bottom;
			rcBand.left = 0;
			RedrawWindow(hwndMain, &rcBand, nullptr,
				RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
		}
		if (bTabShown) {
			y += cyTab;
			cy -= cyTab;
		}
	}

	const int cyHeader = PaneHeaderHeight();
	if (cxSidebar > 0) {
		if (hwndSidebarHeader != nullptr) {
			SetWindowPos(hwndSidebarHeader, HWND_TOP, x, yPanes, cxSidebar, cyHeader, SWP_NOACTIVATE);
			ShowWindow(hwndSidebarHeader, SW_SHOWNA);
		}
		SetWindowPos(hwndSidebar, nullptr, x, yPanes + cyHeader, cxSidebar, max(cyPanes - cyHeader, 0),
			SWP_NOZORDER | SWP_NOACTIVATE);
	} else {
		cxSidebar = 0;
	}
	if (hwndSidebarSplitter != nullptr) {
		if (cxSidebarTotal > 0) {
			SetWindowPos(hwndSidebarSplitter, HWND_TOP, x + cxSidebar, yPanes, cxSplit, cyPanes,
				SWP_NOACTIVATE);
			ShowWindow(hwndSidebarSplitter, SW_SHOWNA);
		} else {
			ShowWindow(hwndSidebarSplitter, SW_HIDE);
		}
	}

	if (cxPreview > 0) {
		if (hwndPreviewHeader != nullptr) {
			SetWindowPos(hwndPreviewHeader, HWND_TOP, x + cx - cxPreview, yPanes, cxPreview, cyHeader, SWP_NOACTIVATE);
			ShowWindow(hwndPreviewHeader, SW_SHOWNA);
		}
		SetWindowPos(hwndPreview, nullptr, x + cx - cxPreview, yPanes + cyHeader, cxPreview,
			max(cyPanes - cyHeader, 0), SWP_NOZORDER | SWP_NOACTIVATE);
	} else {
		cxPreview = 0;
	}
	if (hwndPreviewSplitter != nullptr) {
		if (cxPreviewTotal > 0 && !bPreviewOnly) {
			SetWindowPos(hwndPreviewSplitter, HWND_TOP, x + cx - cxPreview - cxSplit, yPanes, cxSplit, cyPanes,
				SWP_NOACTIVATE);
			ShowWindow(hwndPreviewSplitter, SW_SHOWNA);
		} else {
			ShowWindow(hwndPreviewSplitter, SW_HIDE);
		}
	}

	SetWindowPos(hwndEdit, nullptr, x + cxSidebarTotal, y, cx - cxSidebarTotal - cxPreviewTotal, cy,
		SWP_NOZORDER | SWP_NOACTIVATE);
	// preview only: the pane covers the editor, and leaving that mode brings it back
	if (bPreviewOnly) {
		ShowWindow(hwndEdit, SW_HIDE);
	} else if (!IsWindowVisible(hwndEdit)) {
		ShowWindow(hwndEdit, SW_SHOWNA);
	}

	// resize Statusbar items
	UpdateStatusbar();
}

void UpdateStatusBarCache(int item) noexcept {
	cachedStatusItem.updateMask |= (1 << item);
	switch (item) {
	case StatusItem_Lexer:
		cachedStatusItem.pszLexerName = Style_GetCurrentLexerName(cachedStatusItem.tchLexerName, MAX_EDITLEXER_NAME_SIZE);
		break;

	case StatusItem_Encoding:
		cachedStatusItem.pszEncoding = Encoding_GetLabel(iCurrentEncoding);
		break;

	case StatusItem_EolMode:
		cachedStatusItem.pszEolMode = (iCurrentEOLMode == SC_EOL_LF) ? L"LF" : ((iCurrentEOLMode == SC_EOL_CR) ? L"CR" : L"CR+LF");
		break;

	case StatusItem_OvrMode: {
		const BOOL overType = SciCall_GetOvertype();
		cachedStatusItem.overType = overType;
		cachedStatusItem.pszOvrMode = overType ? L"OVR" : L"INS";
	} break;

	case StatusItem_Zoom:
		wsprintf(cachedStatusItem.tchZoom, L"%i%%", iZoomLevel);
		break;
	}
}

#if NP2_ENABLE_APP_LOCALIZATION_DLL
void ValidateUILangauge() noexcept {
	const LANGID subLang = SUBLANGID(uiLanguage);
	switch (PRIMARYLANGID(uiLanguage)) {
	case LANG_ENGLISH:
		languageMenu = IDM_LANG_ENGLISH_US;
		break;
	case LANG_CHINESE:
		languageMenu = IsChineseTraditionalSubLang(subLang)? IDM_LANG_CHINESE_TRADITIONAL : IDM_LANG_CHINESE_SIMPLIFIED;
		break;
	case LANG_FRENCH:
		languageMenu = IDM_LANG_FRENCH_FRANCE;
		break;
	case LANG_GERMAN:
		languageMenu = IDM_LANG_GERMAN;
		break;
	case LANG_ITALIAN:
		languageMenu = IDM_LANG_ITALIAN;
		break;
	case LANG_JAPANESE:
		languageMenu = IDM_LANG_JAPANESE;
		break;
	case LANG_KOREAN:
		languageMenu = IDM_LANG_KOREAN;
		break;
	case LANG_POLISH:
		languageMenu = IDM_LANG_POLISH;
		break;
	case LANG_PORTUGUESE:
		languageMenu = IDM_LANG_PORTUGUESE_BRAZIL;
		break;
	case LANG_RUSSIAN:
		languageMenu = IDM_LANG_RUSSIAN;
		break;
	case LANG_SLOVENIAN:
		languageMenu = IDM_LANG_SLOVENIAN;
		break;
	case LANG_NEUTRAL:
	default:
		languageMenu = IDM_LANG_USER_DEFAULT;
		uiLanguage = LANG_USER_DEFAULT;
		break;
	}
}

static bool LangIdFromMenu(int menu, LANGID &lang) noexcept {
	switch (menu) {
	case IDM_LANG_USER_DEFAULT:
		lang = LANG_USER_DEFAULT;
		break;
	case IDM_LANG_ENGLISH_US:
		lang = MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_US);
		break;
	case IDM_LANG_CHINESE_SIMPLIFIED:
		lang = MAKELANGID(LANG_CHINESE, SUBLANG_CHINESE_SIMPLIFIED);
		break;
	case IDM_LANG_CHINESE_TRADITIONAL:
		lang = MAKELANGID(LANG_CHINESE, SUBLANG_CHINESE_TRADITIONAL);
		break;
	case IDM_LANG_FRENCH_FRANCE:
		lang = MAKELANGID(LANG_FRENCH, SUBLANG_FRENCH);
		break;
	case IDM_LANG_GERMAN:
		lang = MAKELANGID(LANG_GERMAN, SUBLANG_GERMAN);
		break;
	case IDM_LANG_ITALIAN:
		lang = MAKELANGID(LANG_ITALIAN, SUBLANG_ITALIAN);
		break;
	case IDM_LANG_JAPANESE:
		lang = MAKELANGID(LANG_JAPANESE, SUBLANG_DEFAULT);
		break;
	case IDM_LANG_KOREAN:
		lang = MAKELANGID(LANG_KOREAN, SUBLANG_DEFAULT);
		break;
	case IDM_LANG_POLISH:
		lang = MAKELANGID(LANG_POLISH, SUBLANG_DEFAULT);
		break;
	case IDM_LANG_PORTUGUESE_BRAZIL:
		lang = MAKELANGID(LANG_PORTUGUESE, SUBLANG_PORTUGUESE_BRAZILIAN);
		break;
	case IDM_LANG_RUSSIAN:
		lang = MAKELANGID(LANG_RUSSIAN, SUBLANG_DEFAULT);
		break;
	case IDM_LANG_SLOVENIAN:
		lang = MAKELANGID(LANG_SLOVENIAN, SUBLANG_DEFAULT);
		break;
	default:
		return false;
	}
	return true;
}

void SetUILanguage(int menu) noexcept {
	LANGID lang;
	if (!LangIdFromMenu(menu, lang)) {
		lang = uiLanguage;
	}

	if (uiLanguage == lang) {
		return;
	}

	const int result = MsgBoxInfo(MB_YESNOCANCEL, IDS_CHANGE_LANG_RESTART);
	if (result != IDCANCEL) {
		languageMenu = menu;
		uiLanguage = lang;
		IniSetInt(INI_SECTION_NAME_FLAGS, L"UILanguage", lang);
		if (result == IDYES) {
			PostWMCommand(hwndMain, IDM_FILE_RESTART);
		}
	}
}

// Locate the "Language" submenu, wherever the menu resource puts it.
static HMENU FindLanguagePopup(HMENU hmenu) noexcept {
	const int count = GetMenuItemCount(hmenu);
	for (int i = 0; i < count; i++) {
		HMENU hsub = GetSubMenu(hmenu, i);
		if (hsub == nullptr) {
			continue;
		}
		if (GetMenuState(hsub, IDM_LANG_USER_DEFAULT, MF_BYCOMMAND) != static_cast<UINT>(-1)) {
			return hsub;
		}
		if (HMENU hdeeper = FindLanguagePopup(hsub)) {
			return hdeeper;
		}
	}
	return nullptr;
}

static bool IsLanguageMenuAvailable(int menu) noexcept {
	if (menu == IDM_LANG_USER_DEFAULT || menu == IDM_LANG_ENGLISH_US) {
		return true; // built-in resources, always usable
	}
	LANGID lang;
	if (!LangIdFromMenu(menu, lang)) {
		return false;
	}
	const HMODULE h = LoadLocalizedResourceDLL(lang, WC_Notepad5 L".dll");
	if (h == nullptr) {
		return false;
	}
	FreeLibrary(h);
	return true;
}

// Remove language entries whose resource DLL is not shipped. The English folder
// build has no locale\zh-Hans\, so "中文(简体)" used to sit in the menu and
// silently fall back to English after a restart.
void PruneUnavailableLanguages(HMENU hmenu) noexcept {
	static bool bPruned = false;
	if (bPruned) {
		return;
	}
	HMENU hlang = FindLanguagePopup(hmenu);
	if (hlang == nullptr) {
		return;
	}
	bPruned = true;
	for (int id = IDM_LANG_USER_DEFAULT; id <= IDM_LANG_LAST_LANGUAGE; id++) {
		if (!IsLanguageMenuAvailable(id)) {
			DeleteMenu(hlang, static_cast<UINT>(id), MF_BYCOMMAND);
		}
	}
	if (!IsLanguageMenuAvailable(languageMenu)) {
		languageMenu = IDM_LANG_ENGLISH_US;
	}
}
#endif

bool IsIMEInNativeMode() noexcept {
	bool result = false;
	HIMC himc = ImmGetContext(hwndEdit);
	if (himc) {
		if (ImmGetOpenStatus(himc)) {
			DWORD dwConversion = IME_CMODE_ALPHANUMERIC;
			DWORD dwSentence = IME_SMODE_NONE;
			if (ImmGetConversionStatus(himc, &dwConversion, &dwSentence)) {
				result = dwConversion != IME_CMODE_ALPHANUMERIC;
			}
		}
		ImmReleaseContext(hwndEdit, himc);
	}
	return result;
}

void MsgNotifyZoom() noexcept {
	const Sci_Line iVisTopLine = SciCall_GetFirstVisibleLine();
	const Sci_Line iDocTopLine = SciCall_DocLineFromVisible(iVisTopLine);
	iZoomLevel = SciCall_GetZoom();

#if 0
	char buf[64];
	sprintf(buf, "Zoom: %d%%", iZoomLevel);
	ShowNotificationA(SC_NOTIFICATIONPOSITION_CENTER, buf);
#endif

	// See https://sourceforge.net/p/scintilla/bugs/2118/
	// set minimum visual tab width to 1 when font size smaller than 3.5pt.
	SciCall_SetTabMinimumWidth((iZoomLevel < 40)? 1 : 2);

	UpdateStatusBarCache(StatusItem_Zoom);
	Style_OnDPIChanged(pLexCurrent);
	UpdateLineNumberWidth();
	UpdateBookmarkMarginWidth();
	UpdateFoldMarginWidth();
	SciCall_SetFirstVisibleLine(iVisTopLine);
	SciCall_EnsureVisible(iDocTopLine);
	UpdateStatusbar();
}

//=============================================================================
//
// MsgInitMenu() - Handles WM_INITMENU
//
//
void MsgInitMenu(HWND hwnd, WPARAM wParam, LPARAM lParam) noexcept {
	UNREFERENCED_PARAMETER(lParam);
	HMENU hmenu = AsPointer<HMENU>(wParam);

	const bool hasPath = StrNotEmpty(szCurFile);
	static const uint16_t menuRequiresPath[] = {
		CMD_RECODEDEFAULT,
		CMD_RELOADANSI,
		CMD_RELOADNOFILEVARS,
		CMD_RELOADOEM,
		CMD_RELOADUTF8,
		IDM_FILE_ADDTOFAV,
		IDM_FILE_CREATELINK,
		IDM_FILE_LAUNCH,
		IDM_FILE_OPEN_CONTAINING_FOLDER,
		IDM_FILE_PROPERTIES,
		IDM_FILE_READONLY_FILE,
		IDM_FILE_REVERT,
		IDM_FILE_UPDATE_TIMESTAMP,
		IDM_RECODE_SELECT,
	};
	for (unsigned k = 0; k < COUNTOF(menuRequiresPath); k++) {
		EnableCmd(hmenu, menuRequiresPath[k], hasPath);
	}

	const bool changed = IsDocumentModified();
	EnableCmd(hmenu, IDM_FILE_SAVE, changed);
	// a single tab with no changes keeps Save All greyed out, like Save
	EnableCmd(hmenu, IDM_FILE_SAVEALL, TabsAnyModified());
	EnableCmd(hmenu, IDM_FILE_SAVEORIGINALTIMESTAMP, changed);
#if defined(_WIN64)
	DisableCmd(hmenu, IDM_FILE_LARGE_FILE_MODE, bLargeFileMode);
	DisableCmd(hmenu, IDM_FILE_LARGE_FILE_MODE_RELOAD, bLargeFileMode);
#endif
	EnableCmd(hmenu, IDM_FILE_RELAUNCH_ELEVATED, IsVistaAndAbove() && !fIsElevated);
	CheckCmd(hmenu, IDM_FILE_READONLY_FILE, bReadOnlyFile);
	CheckCmd(hmenu, IDM_FILE_READONLY_MODE, bReadOnlyMode);

	int i = IDM_ENCODING_ANSI - 1;
	if (iCurrentEncoding <= CPI_UTF8SIGN) {
		constexpr UINT mask = ((IDM_ENCODING_ANSI - IDM_ENCODING_ANSI + 1) << CPI_DEFAULT*4)
			| ((IDM_ENCODING_UNICODE - IDM_ENCODING_ANSI + 1) << CPI_UNICODEBOM*4)
			| ((IDM_ENCODING_UNICODEREV - IDM_ENCODING_ANSI + 1) << CPI_UNICODEBEBOM*4)
			| ((IDM_ENCODING_UTF8 - IDM_ENCODING_ANSI + 1) << CPI_UTF8*4)
			| ((IDM_ENCODING_UTF8SIGN - IDM_ENCODING_ANSI + 1) << CPI_UTF8SIGN*4);
		i += (mask >> (iCurrentEncoding*4)) & 15;
	}
	CheckMenuRadioItem(hmenu, IDM_ENCODING_ANSI, IDM_ENCODING_UTF8SIGN, i, MF_BYCOMMAND);

	i = IDM_LINEENDINGS_CRLF + iCurrentEOLMode;
	CheckMenuRadioItem(hmenu, IDM_LINEENDINGS_CRLF, IDM_LINEENDINGS_LF, i, MF_BYCOMMAND);

	EnableCmd(hmenu, IDM_EDIT_UNDO, SciCall_CanUndo());
	EnableCmd(hmenu, IDM_EDIT_REDO, SciCall_CanRedo());

	OpenClipboard(hwnd);
	EnableCmd(hmenu, IDM_EDIT_CLEARCLIPBOARD, CountClipboardFormats());
	CloseClipboard();

	const bool nonEmpty = SciCall_GetLength() != 0;
	static const uint16_t menuRequiresDoc[] = {
		BME_EDIT_BOOKMARKCLEAR,
		BME_EDIT_BOOKMARKNEXT,
		BME_EDIT_BOOKMARKPREV,
		BME_EDIT_BOOKMARKSELECT,
		BME_EDIT_BOOKMARKTOGGLE,
		CMD_CTRLBACK,
		CMD_CTRLDEL,
		CMD_OPEN_CONTAINING_FOLDER,
		CMD_OPEN_PATH_OR_LINK,
		CMD_TIMESTAMPS,
		IDM_EDIT_CLEARDOCUMENT,
		IDM_EDIT_COMPLETEWORD,
		IDM_EDIT_COPY,
		IDM_EDIT_COPYALL,
		IDM_EDIT_CUT,
		IDM_EDIT_DELETE,
		IDM_EDIT_DELETELINELEFT,
		IDM_EDIT_DELETELINERIGHT,
		IDM_EDIT_FIND,
		IDM_EDIT_FINDMATCHINGBRACE,
		IDM_EDIT_FINDNEXT,
		IDM_EDIT_FINDPREV,
		IDM_EDIT_GOTOLINE,
		IDM_EDIT_GOTO_BLOCK_END,
		IDM_EDIT_GOTO_BLOCK_START,
		IDM_EDIT_GOTO_NEXT_BLOCK,
		IDM_EDIT_GOTO_NEXT_BLOCK,
		IDM_EDIT_GOTO_NEXT_SIBLING_BLOCK,
		IDM_EDIT_GOTO_PREVIOUS_BLOCK,
		IDM_EDIT_GOTO_PREV_SIBLING_BLOCK,
		IDM_EDIT_REPLACE,
		IDM_EDIT_REPLACENEXT,
		IDM_EDIT_SAVEFIND,
		IDM_EDIT_SELECTALL,
		IDM_EDIT_SELECTLINE,
		IDM_EDIT_SELECTLINE_BLOCK,
		IDM_EDIT_SELECTWORD,
		IDM_EDIT_SELTODOCEND,
		IDM_EDIT_SELTODOCSTART,
		IDM_EDIT_SELTOMATCHINGBRACE,
		IDM_EDIT_SELTONEXT,
		IDM_EDIT_SELTOPREV,
	};
	for (unsigned k = 0; k < COUNTOF(menuRequiresDoc); k++) {
		EnableCmd(hmenu, menuRequiresDoc[k], nonEmpty);
	}

	const bool hasSel = !SciCall_IsSelectionEmpty();
	static const uint16_t menuRequiresSelection[] = {
		// IDM_EDIT_COPY_BINARY,
		// IDM_EDIT_CUT_BINARY,
		CMD_CUSTOM_ACTION1,
		CMD_CUSTOM_ACTION2,
		CMD_JUMP2SELEND,
		CMD_JUMP2SELSTART,
		CMD_ONLINE_SEARCH_BING,
		CMD_ONLINE_SEARCH_GOOGLE,
		CMD_ONLINE_SEARCH_WIKI,
		CMD_CALCULATE_EXPR,
		CMD_EVALUATE_JS_EXPR,
		IDM_EDIT_BASE64_DECODE,
		IDM_EDIT_BASE64_DECODE_AS_HEX,
		IDM_EDIT_BASE64_ENCODE,
		IDM_EDIT_BASE64_HTML_EMBEDDED_IMAGE,
		IDM_EDIT_BASE64_SAFE_ENCODE,
		IDM_EDIT_CHAR2HEX,
		IDM_EDIT_COLUMNWRAP,
		IDM_EDIT_CONVERTLOWERCASE,
		IDM_EDIT_CONVERTSPACES,
		IDM_EDIT_CONVERTSPACES2,
		IDM_EDIT_CONVERTTABS,
		IDM_EDIT_CONVERTTABS2,
		IDM_EDIT_CONVERTUPPERCASE,
		IDM_EDIT_COPYADD,
		IDM_EDIT_COPYRTF,
		IDM_EDIT_ESCAPECCHARS,
		IDM_EDIT_HEX2CHAR,
		IDM_EDIT_INVERTCASE,
		IDM_EDIT_JOINLINES,
		IDM_EDIT_JOINLINESEX,
		IDM_EDIT_MAP_BENGALI_LATIN,
		IDM_EDIT_MAP_CYRILLIC_LATIN,
		IDM_EDIT_MAP_DEVANAGARI_LATIN,
		IDM_EDIT_MAP_FULLWIDTH,
		IDM_EDIT_MAP_HALFWIDTH,
		IDM_EDIT_MAP_HANGUL_DECOMPOSITION,
		IDM_EDIT_MAP_HANJA_HANGUL,
		IDM_EDIT_MAP_HIRAGANA,
		IDM_EDIT_MAP_KATAKANA,
		IDM_EDIT_MAP_MALAYALAM_LATIN,
		IDM_EDIT_MAP_SIMPLIFIED_CHINESE,
		IDM_EDIT_MAP_TRADITIONAL_CHINESE,
		IDM_EDIT_NUM2BIN,
		IDM_EDIT_NUM2DEC,
		IDM_EDIT_NUM2HEX,
		IDM_EDIT_NUM2OCT,
		IDM_EDIT_SENTENCECASE,
		IDM_EDIT_SHOW_HEX,
		IDM_EDIT_SPLITLINES,
		IDM_EDIT_TITLECASE,
		IDM_EDIT_UNESCAPECCHARS,
		IDM_EDIT_URLCOMPONENTENCODE,
		IDM_EDIT_URLDECODE,
		IDM_EDIT_URLENCODE,
		IDM_EDIT_XHTML_ESCAPE_CHAR,
		IDM_EDIT_XHTML_UNESCAPE_CHAR,
		IDM_VIEW_SHOWEXCERPT,
	};
	for (unsigned k = 0; k < COUNTOF(menuRequiresSelection); k++) {
		EnableCmd(hmenu, menuRequiresSelection[k], hasSel);
	}

	const bool canPaste = SciCall_CanPaste();
	EnableCmd(hmenu, IDM_EDIT_PASTE, canPaste);
	//EnableCmd(hmenu, IDM_EDIT_PASTE_BINARY, canPaste);
	EnableCmd(hmenu, IDM_EDIT_SWAP, hasSel || canPaste);

	i = EditGetSelectedLineCount() > 1;
	EnableCmd(hmenu, IDM_EDIT_SORTLINES, i);
	EnableCmd(hmenu, IDM_EDIT_REMOVEDUPLICATELINE, i);
	EnableCmd(hmenu, IDM_EDIT_MERGEDUPLICATELINE, i);

	i = pLexCurrent->lexerAttr;
	EnableCmd(hmenu, IDM_EDIT_CODE_COMPRESS, (i & LexerAttr_CodePretty));
	EnableCmd(hmenu, IDM_EDIT_CODE_PRETTY, (i & LexerAttr_CodePretty));
	DisableCmd(hmenu, IDM_EDIT_LINECOMMENT, (i & LexerAttr_NoLineComment));
	DisableCmd(hmenu, IDM_EDIT_STREAMCOMMENT, (i & LexerAttr_NoBlockComment));

	CheckCmd(hmenu, IDM_VIEW_SHOW_FOLDING, bShowCodeFolding);
	CheckCmd(hmenu, IDM_VIEW_USEDEFAULT_CODESTYLE, pLexCurrent->bUseDefaultCodeStyle);
	i = IDM_VIEW_STYLE_THEME_SYSTEM + 1 + styleThemeSetting;
	CheckMenuRadioItem(hmenu, IDM_VIEW_STYLE_THEME_SYSTEM, IDM_VIEW_STYLE_THEME_DARK, i, MF_BYCOMMAND);

	CheckCmd(hmenu, IDM_VIEW_SIDEBAR, bSidebarVisible);
	CheckCmd(hmenu, IDM_VIEW_MARKDOWN_PREVIEW, bPreviewVisible);
	CheckCmd(hmenu, IDM_VIEW_PREVIEW_ONLY, bPreviewOnly);
	// the whole window of preview is meaningless for a document that is not Markdown
	DisableCmd(hmenu, IDM_VIEW_PREVIEW_ONLY, !PreviewIsMarkdownDocument());
	CheckCmd(hmenu, IDM_VIEW_VIM_MODE, VimIsEnabled());
	CheckCmd(hmenu, IDM_VIEW_WORDWRAP, fvCurFile.fWordWrap);
	i = IDM_VIEW_FONTQUALITY_DEFAULT + iFontQuality;
	CheckMenuRadioItem(hmenu, IDM_VIEW_FONTQUALITY_DEFAULT, IDM_VIEW_FONTQUALITY_CLEARTYPE, i, MF_BYCOMMAND);
	CheckCmd(hmenu, IDM_VIEW_CARET_STYLE_BLOCK_OVR, bBlockCaretForOVRMode);
	i = IDM_VIEW_CARET_STYLE_BLOCK + static_cast<int>(iCaretStyle);
	CheckMenuRadioItem(hmenu, IDM_VIEW_CARET_STYLE_BLOCK, IDM_VIEW_CARET_STYLE_WIDTH3, i, MF_BYCOMMAND);
	CheckCmd(hmenu, IDM_VIEW_CARET_STYLE_NOBLINK, iCaretBlinkPeriod == 0);
	UncheckCmd(hmenu, IDM_VIEW_CARET_STYLE_SELECTION, bBlockCaretOutSelection);
	CheckCmd(hmenu, IDM_VIEW_LONGLINEMARKER, bMarkLongLines);
	CheckCmd(hmenu, IDM_VIEW_TABSASSPACES, fvCurFile.bTabsAsSpaces);
	CheckCmd(hmenu, IDM_VIEW_SHOWINDENTGUIDES, bShowIndentGuides);
	CheckCmd(hmenu, IDM_VIEW_LINENUMBERS, bShowLineNumbers);
	CheckCmd(hmenu, IDM_VIEW_MARGIN, bShowBookmarkMargin);
	CheckCmd(hmenu, IDM_VIEW_CHANGE_HISTORY_MARKER, iChangeHistoryMarker);
	CheckCmd(hmenu, IDM_VIEW_AUTOCOMPLETION_IGNORECASE, autoCompletionConfig.bIgnoreCase);
	CheckCmd(hmenu, IDM_SET_LATEX_INPUT_METHOD, autoCompletionConfig.bLaTeXInputMethod);
	CheckCmd(hmenu, IDM_SET_MULTIPLE_SELECTION, iSelectOption & SelectOption_EnableMultipleSelection);
	CheckCmd(hmenu, IDM_SET_SELECTIONASFINDTEXT, iSelectOption & SelectOption_CopySelectionAsFindText);
	CheckCmd(hmenu, IDM_SET_PASTEBUFFERASFINDTEXT, iSelectOption & SelectOption_CopyPasteBufferAsFindText);
	CheckCmd(hmenu, IDM_SET_UNDO_REDO_SELECTION, iSelectOption & SelectOption_UndoRedoRememberSelection);
	i = IDM_LINE_SELECTION_MODE_NONE + iLineSelectionMode;
	CheckMenuRadioItem(hmenu, IDM_LINE_SELECTION_MODE_NONE, IDM_LINE_SELECTION_MODE_OLDVS, i, MF_BYCOMMAND);

	UncheckCmd(hmenu, IDM_VIEW_MARKOCCURRENCES_OFF, bMarkOccurrences & MarkOccurrences_Enable);
	CheckCmd(hmenu, IDM_VIEW_MARKOCCURRENCES_CASE, bMarkOccurrences & MarkOccurrences_MatchCase);
	CheckCmd(hmenu, IDM_VIEW_MARKOCCURRENCES_WORD, bMarkOccurrences & MarkOccurrences_WholeWord);
	CheckCmd(hmenu, IDM_VIEW_MARKOCCURRENCES_BOOKMARK, bMarkOccurrences & MarkOccurrences_Bookmark);
	EnableCmd(hmenu, IDM_VIEW_MARKOCCURRENCES_CASE, bMarkOccurrences & MarkOccurrences_Enable);
	EnableCmd(hmenu, IDM_VIEW_MARKOCCURRENCES_WORD, bMarkOccurrences & MarkOccurrences_Enable);
	EnableCmd(hmenu, IDM_VIEW_MARKOCCURRENCES_BOOKMARK, bMarkOccurrences & MarkOccurrences_Enable);
	i = IDM_VIEW_SHOWCALLTIP_OFF + static_cast<int>(callTipInfo.showCallTip);
	CheckMenuRadioItem(hmenu, IDM_VIEW_SHOWCALLTIP_OFF, IDM_VIEW_SHOWCALLTIP_ABGR, i, MF_BYCOMMAND);

	CheckCmd(hmenu, IDM_VIEW_SHOWWHITESPACE, bViewWhiteSpace);
	CheckCmd(hmenu, IDM_VIEW_SHOWEOLS, bViewEOLs);
	CheckCmd(hmenu, IDM_VIEW_WORDWRAPSYMBOLS, bShowWordWrapSymbols);
	EnableCmd(hmenu, IDM_VIEW_UNICODE_CONTROL_CHAR, iCurrentEncoding != CPI_DEFAULT);
	CheckCmd(hmenu, IDM_VIEW_UNICODE_CONTROL_CHAR, bShowUnicodeControlCharacter);
	CheckCmd(hmenu, IDM_VIEW_MENU, bShowMenu);
	CheckCmd(hmenu, IDM_VIEW_TOOLBAR, bShowToolbar);
	EnableCmd(hmenu, IDM_VIEW_CUSTOMIZE_TOOLBAR, bShowToolbar);
	CheckCmd(hmenu, IDM_VIEW_AUTO_SCALE_TOOLBAR, iAutoScaleToolbar);
#if NP2_ENABLE_HIDPI_IMAGE_RESOURCE
	CheckCmd(hmenu, IDM_VIEW_USE_LARGE_TOOLBAR, iAutoScaleToolbar > USER_DEFAULT_SCREEN_DPI);
#endif
	CheckCmd(hmenu, IDM_VIEW_STATUSBAR, bShowStatusbar);
#if NP2_ENABLE_APP_LOCALIZATION_DLL
	PruneUnavailableLanguages(hmenu);
	CheckMenuRadioItem(hmenu, IDM_LANG_USER_DEFAULT, IDM_LANG_LAST_LANGUAGE, languageMenu, MF_BYCOMMAND);
#endif
	CheckCmd(hmenu, IDM_VIEW_FULLSCREEN_ON_START, iFullScreenMode & FullScreenMode_OnStartup);
	CheckCmd(hmenu, IDM_VIEW_FULLSCREEN_HIDE_TITLE, iFullScreenMode & FullScreenMode_HideCaption);

	CheckCmd(hmenu, IDM_VIEW_MATCHBRACES, bMatchBraces);
	CheckCmd(hmenu, IDM_VIEW_HIGHLIGHTCURRENT_BLOCK, bHighlightCurrentBlock);
	i = IDM_VIEW_HIGHLIGHTCURRENTLINE_NONE + static_cast<int>(iHighlightCurrentLine);
	CheckMenuRadioItem(hmenu, IDM_VIEW_HIGHLIGHTCURRENTLINE_NONE, IDM_VIEW_HIGHLIGHTCURRENTLINE_FRAME, i, MF_BYCOMMAND);
	CheckCmd(hmenu, IDM_VIEW_HIGHLIGHTCURRENTLINE_SUBLINE, bHighlightCurrentSubLine);

	CheckCmd(hmenu, IDM_VIEW_REUSEWINDOW, bReuseWindow);
	CheckCmd(hmenu, IDM_VIEW_OPENINNEWTAB, bOpenInNewTab);
	CheckCmd(hmenu, IDM_VIEW_REMEMBERCARET, bRememberCaretPos);
	CheckCmd(hmenu, IDM_VIEW_TABDBLCLK_NEW, bTabBarDoubleClickNew);
	CheckCmd(hmenu, IDM_VIEW_STICKY_WINDOW_POSITION, bStickyWindowPosition);
	DisableCmd(hmenu, IDM_VIEW_CLEARWINPOS, bStickyWindowPosition);
	CheckCmd(hmenu, IDM_VIEW_SINGLEFILEINSTANCE, bSingleFileInstance);
	CheckCmd(hmenu, IDM_VIEW_ALWAYSONTOP, IsTopMost());
	CheckCmd(hmenu, IDM_VIEW_MINTOTRAY, bMinimizeToTray);
	CheckCmd(hmenu, IDM_VIEW_TRANSPARENT, bTransparentMode == TransparentMode_Always);
	CheckCmd(hmenu, IDM_VIEW_TRANSPARENT_INACTIVE, bTransparentMode == TransparentMode_Inactive);
	i = IDM_VIEW_SCROLLPASTLASTLINE_ONE + iEndAtLastLine;
	CheckMenuRadioItem(hmenu, IDM_VIEW_SCROLLPASTLASTLINE_ONE, IDM_VIEW_SCROLLPASTLASTLINE_QUARTER, i, MF_BYCOMMAND);

	// Rendering Technology
#if _WIN32_WINNT < _WIN32_WINNT_WIN7
	DisableCmd(hmenu, IDM_SET_RENDER_TECH_D3D, true);
#endif
	i = IDM_SET_RENDER_TECH_GDI + iRenderingTechnology;
	CheckMenuRadioItem(hmenu, IDM_SET_RENDER_TECH_GDI, IDM_SET_RENDER_TECH_D3D, i, MF_BYCOMMAND);
	// RTL Layout
	CheckCmd(hmenu, IDM_SET_RTL_LAYOUT_EDIT, bEditLayoutRTL);
	CheckCmd(hmenu, IDM_SET_RTL_LAYOUT_OTHER, bWindowLayoutRTL);
	// Bidirectional
	i = iRenderingTechnology != SC_TECHNOLOGY_DEFAULT;
	EnableCmd(hmenu, IDM_SET_BIDIRECTIONAL_L2R, i);
	EnableCmd(hmenu, IDM_SET_BIDIRECTIONAL_R2L, i);
	i = IDM_SET_BIDIRECTIONAL_NONE + iBidirectional;
	CheckMenuRadioItem(hmenu, IDM_SET_BIDIRECTIONAL_NONE, IDM_SET_BIDIRECTIONAL_R2L, i, MF_BYCOMMAND);

	CheckCmd(hmenu, IDM_SET_USE_INLINE_IME, bUseInlineIME);

	CheckCmd(hmenu, IDM_VIEW_NOSAVERECENT, bSaveRecentFiles);
	CheckCmd(hmenu, IDM_VIEW_NOSAVEFINDREPL, bSaveFindReplace);
	CheckCmd(hmenu, IDM_SET_RESTORE_SESSION, bRestoreSession);
	CheckCmd(hmenu, IDM_VIEW_SAVEBEFORERUNNINGTOOLS, bSaveBeforeRunningTools);
	CheckCmd(hmenu, IDM_SET_OPEN_FOLDER_MATEPATH, bOpenFolderWithMatepath);

	CheckCmd(hmenu, IDM_VIEW_CHANGENOTIFY, (iFileWatchingMode != FileWatchingMode_None));
	CheckCmd(hmenu, IDM_SET_FILE_AUTOSAVE, (iAutoSaveOption & AutoSaveOption_Periodic) && dwAutoSavePeriod != 0);

	if (StrNotEmpty(szTitleExcerpt)) {
		i = IDM_VIEW_SHOWEXCERPT;
	} else {
		i = IDM_VIEW_SHOWFILENAMEONLY + static_cast<int>(iPathNameFormat);
	}
	CheckMenuRadioItem(hmenu, IDM_VIEW_SHOWFILENAMEONLY, IDM_VIEW_SHOWEXCERPT, i, MF_BYCOMMAND);

	i = IDM_VIEW_NOESCFUNC + static_cast<int>(iEscFunction);
	CheckMenuRadioItem(hmenu, IDM_VIEW_NOESCFUNC, IDM_VIEW_ESCEXIT, i, MF_BYCOMMAND);

	CheckCmd(hmenu, IDM_VIEW_SAVESETTINGS, bSaveSettings);

	Style_UpdateSchemeMenu(hmenu);
}

static void ConvertLineEndings(int iNewEOLMode) noexcept {
	iCurrentEOLMode = iNewEOLMode;
	SciCall_SetEOLMode(iNewEOLMode);
	EditEnsureConsistentLineEndings();
	UpdateStatusBarCache(StatusItem_EolMode);
	UpdateWindowTitle();
	UpdateStatusbar();
}

static inline bool IsBraceMatchChar(uint32_t ch) noexcept {
#if 0
	return ch == '(' || ch == ')'
		|| ch == '[' || ch == ']'
		|| ch == '{' || ch == '}'
		|| ch == '<' || ch == '>';
#else
	// see GenerateBraceMatchTable() in tools/GenerateTable.py
	static const uint32_t table[8] = { 0, 0x50000300, 0x28000000, 0x28000000 };
	return BitTestEx(table, ch);
#endif
}

static inline void HandleTabCompletion() noexcept {
	SciCall_TabCompletion((autoCompletionConfig.bLaTeXInputMethod * TAB_COMPLETION_LATEX) | TAB_COMPLETION_DEFAULT);
}

//=============================================================================
//
// MsgCommand() - Handles WM_COMMAND
//
//
LRESULT MsgCommand(HWND hwnd, WPARAM wParam, LPARAM lParam) {
	UNREFERENCED_PARAMETER(lParam);

	switch (LOWORD(wParam)) {
	case IDT_FILE_NEW:
	case IDM_FILE_NEW:
		FileLoad(FileLoadFlag_New, L"");
		break;

	case IDT_FILE_OPEN:
	case IDM_FILE_OPEN:
		FileLoad(FileLoadFlag_Default, L"");
		break;

	case IDM_FILE_REVERT:
		if (StrNotEmpty(szCurFile)) {
			if (IsDocumentModified() && MsgBoxWarn(MB_OKCANCEL, IDS_ASK_REVERT) != IDOK) {
				return 0;
			}

			iWeakSrcEncoding = iCurrentEncoding;
			FileLoad(static_cast<FileLoadFlag>(FileLoadFlag_DontSave | FileLoadFlag_Reload), szCurFile);
		}
		break;

	case IDT_FILE_SAVE:
	case IDM_FILE_SAVE:
		FileSave(FileSaveFlag_SaveAlways);
		break;

	case IDT_FILE_SAVEALL:
	case IDM_FILE_SAVEALL:
		TabsSaveAll(false);
		break;

	case IDT_FILE_SAVEAS:
	case IDM_FILE_SAVEAS:
		FileSave(static_cast<FileSaveFlag>(FileSaveFlag_SaveAlways | FileSaveFlag_SaveAs));
		break;

	case IDM_FILE_SAVEBACKUP:
		AutoSave_DoWork(FileSaveFlag_SaveAlways);
		break;

	case IDT_FILE_SAVECOPY:
	case IDM_FILE_SAVECOPY:
		FileSave(static_cast<FileSaveFlag>(FileSaveFlag_SaveAlways | FileSaveFlag_SaveAs | FileSaveFlag_SaveCopy));
		break;

	case IDM_FILE_SAVEORIGINALTIMESTAMP:
		FileSave(static_cast<FileSaveFlag>(FileSaveFlag_SaveAlways | FileSaveFlag_OriginalTimestamp));
		break;

	case IDM_FILE_UPDATE_TIMESTAMP:
		if (StrNotEmpty(szCurFile)) {
			EditFileIOStatus status{};
			EditSaveFile(szCurFile, FileSaveFlag_OriginalTimestamp | FileSaveFlag_UpdateTimestamp, status);
			InstallFileWatching(false);
		}
		break;

	case IDM_FILE_READONLY_FILE:
		if (StrNotEmpty(szCurFile)) {
			DWORD dwFileAttributes = GetFileAttributes(szCurFile);
			if (dwFileAttributes != INVALID_FILE_ATTRIBUTES) {
				if (bReadOnlyFile) {
					dwFileAttributes = (dwFileAttributes & ~FILE_ATTRIBUTE_READONLY);
				} else {
					dwFileAttributes |= FILE_ATTRIBUTE_READONLY;
				}
				if (!SetFileAttributes(szCurFile, dwFileAttributes)) {
					MsgBoxWarn(MB_OK, IDS_READONLY_MODIFY, szCurFile);
				}
			} else {
				MsgBoxWarn(MB_OK, IDS_READONLY_MODIFY, szCurFile);
			}

			dwFileAttributes = GetFileAttributes(szCurFile);
			bReadOnlyFile = (dwFileAttributes != INVALID_FILE_ATTRIBUTES) && (dwFileAttributes & FILE_ATTRIBUTE_READONLY);
			if (!bReadOnlyFile && bReadOnlyMode) {
				bReadOnlyMode = false;
				SciCall_SetReadOnly(false);
			}
			UpdateWindowTitle();
		}
		break;

	case IDM_FILE_READONLY_MODE:
		bReadOnlyMode = !bReadOnlyMode;
		SciCall_SetReadOnly(bReadOnlyMode);
		UpdateWindowTitle();
		break;

	case IDT_FILE_BROWSE:
	case IDM_FILE_BROWSE:
		TryBrowseFile(hwnd, szCurFile, true);
		break;

	case IDM_FILE_NEWWINDOW:
	case IDM_FILE_NEWWINDOW2:
	case IDT_FILE_NEWWINDOW:
	case IDM_FILE_RESTART: {
		const bool emptyWind = LOWORD(wParam) == IDM_FILE_NEWWINDOW || LOWORD(wParam) == IDT_FILE_NEWWINDOW;
		if (!emptyWind && bSaveBeforeRunningTools && !FileSave(FileSaveFlag_Ask)) {
			break;
		}

		WCHAR szModuleName[MAX_PATH];
		GetModuleFileName(nullptr, szModuleName, COUNTOF(szModuleName));
		LPWSTR szParameters = static_cast<LPWSTR>(NP2HeapAlloc(sizeof(WCHAR) * 1024));
		const RelaunchOption option = emptyWind ? static_cast<RelaunchOption>(RelaunchOption_NewWindow | RelaunchOption_EmptyWindow) : RelaunchOption_NewWindow;
		GetRelaunchParameters(szParameters, szCurFile, option);

		SHELLEXECUTEINFO sei;
		memset(&sei, 0, sizeof(SHELLEXECUTEINFO));
		sei.cbSize = sizeof(SHELLEXECUTEINFO);
		sei.fMask = SEE_MASK_NOZONECHECKS;
		sei.hwnd = hwnd;
		sei.lpVerb = nullptr;
		sei.lpFile = szModuleName;
		sei.lpParameters = szParameters;
		sei.lpDirectory = g_wchWorkingDirectory;
		sei.nShow = SW_SHOWNORMAL;

		const BOOL result = ShellExecuteEx(&sei);
		NP2HeapFree(szParameters);
		if (result && LOWORD(wParam) == IDM_FILE_RESTART) {
			DestroyWindow(hwnd);
		}
	}
	break;

	case IDM_FILE_RELAUNCH_ELEVATED:
		flagRelaunchElevated = RelaunchElevatedFlag_Manual;
		if (RelaunchElevated()) {
			DestroyWindow(hwnd);
		}
		break;

	case IDM_FILE_OPEN_CONTAINING_FOLDER:
		OpenContainingFolder(hwnd, szCurFile, true);
		break;

	case IDT_FILE_LAUNCH:
	case IDM_FILE_LAUNCH: {
		if (StrIsEmpty(szCurFile)) {
			break;
		}

		if (bSaveBeforeRunningTools && !FileSave(FileSaveFlag_Ask)) {
			break;
		}

		WCHAR wchDirectory[MAX_PATH] = L"";
		if (StrNotEmpty(szCurFile)) {
			lstrcpy(wchDirectory, szCurFile);
			PathRemoveFileSpec(wchDirectory);
		}

		SHELLEXECUTEINFO sei;
		memset(&sei, 0, sizeof(SHELLEXECUTEINFO));

		sei.cbSize = sizeof(SHELLEXECUTEINFO);
		sei.fMask = 0;
		sei.hwnd = hwnd;
		sei.lpVerb = nullptr;
		sei.lpFile = szCurFile;
		sei.lpParameters = nullptr;
		sei.lpDirectory = wchDirectory;
		sei.nShow = SW_SHOWNORMAL;

		ShellExecuteEx(&sei);
	}
	break;

	case IDM_FILE_RUN: {
		if (bSaveBeforeRunningTools && !FileSave(FileSaveFlag_Ask)) {
			break;
		}

		WCHAR tchCmdLine[MAX_PATH + 4];
		lstrcpy(tchCmdLine, szCurFile);
		PathQuoteSpaces(tchCmdLine);

		RunDlg(hwnd, tchCmdLine);
	}
	break;

	case IDM_FILE_OPENWITH:
		if (bSaveBeforeRunningTools && !FileSave(FileSaveFlag_Ask)) {
			break;
		}
		OpenWithDlg(hwnd, szCurFile);
		break;

	case IDM_FILE_PAGESETUP:
		EditPrintSetup(hwnd);
		break;

	case IDT_FILE_PRINT:
	case IDM_FILE_PRINT: {
		SHFILEINFO shfi;
		const auto action = (LOWORD(wParam) == IDM_FILE_PRINT)? static_cast<NotepadReplacementAction>(lParam) : NotepadReplacementAction_None;

		if (StrNotEmpty(szCurFile)) {
			SHGetFileInfo2(szCurFile, 0, &shfi, sizeof(SHFILEINFO), SHGFI_DISPLAYNAME);
		} else {
			GetString(IDS_UNTITLED, shfi.szDisplayName, COUNTOF(shfi.szDisplayName));
		}

		if (!EditPrint(hwnd, shfi.szDisplayName, static_cast<int>(action) & TRUE)) {
			MsgBoxWarn(MB_OK, IDS_PRINT_ERROR, shfi.szDisplayName);
		} else if (action > NotepadReplacementAction_Default) {
			SendWMCommand(hwnd, IDM_FILE_EXIT);
		}
	}
	break;

	case IDM_FILE_PROPERTIES: {
		if (StrIsEmpty(szCurFile)) {
			break;
		}

		SHELLEXECUTEINFO sei;
		memset(&sei, 0, sizeof(SHELLEXECUTEINFO));

		sei.cbSize = sizeof(SHELLEXECUTEINFO);
		sei.fMask = SEE_MASK_INVOKEIDLIST;
		sei.hwnd = hwnd;
		sei.lpVerb = L"properties";
		sei.lpFile = szCurFile;
		sei.nShow = SW_SHOWNORMAL;

		ShellExecuteEx(&sei);
	}
	break;

	case IDM_FILE_CREATELINK: {
		if (StrIsEmpty(szCurFile)) {
			break;
		}

		if (!PathCreateDeskLnk(szCurFile)) {
			MsgBoxWarn(MB_OK, IDS_ERR_CREATELINK);
		}
	}
	break;

	case IDT_FILE_OPENFAV:
	case IDM_FILE_OPENFAV: {
		WCHAR tchSelItem[MAX_PATH];
		if (FavoritesDlg(hwnd, tchSelItem)) {
			PathGetLnkPath(tchSelItem, tchSelItem);
			if (PathIsDirectory(tchSelItem)) {
				WCHAR tchFile[MAX_PATH];

				if (OpenFileDlg(tchFile, COUNTOF(tchFile), tchSelItem)) {
					FileLoad(FileLoadFlag_Default, tchFile);
				}
			} else {
				FileLoad(FileLoadFlag_Default, tchSelItem);
			}
		}
	} break;

	case IDT_FILE_ADDTOFAV:
	case IDM_FILE_ADDTOFAV:
		if (StrNotEmpty(szCurFile)) {
			SHFILEINFO shfi;
			SHGetFileInfo2(szCurFile, 0, &shfi, sizeof(SHFILEINFO), SHGFI_DISPLAYNAME);
			AddToFavDlg(hwnd, shfi.szDisplayName, szCurFile);
		}
		break;

	case IDM_FILE_MANAGEFAV: {
		SHELLEXECUTEINFO sei;
		memset(&sei, 0, sizeof(SHELLEXECUTEINFO));

		sei.cbSize = sizeof(SHELLEXECUTEINFO);
		sei.fMask = 0;
		sei.hwnd = hwnd;
		sei.lpVerb = L"open";
		sei.lpFile = tchFavoritesDir;
		sei.lpParameters = nullptr;
		sei.lpDirectory = nullptr;
		sei.nShow = SW_SHOWNORMAL;

		// Run favorites directory
		ShellExecuteEx(&sei);
	}
	break;

	case IDM_FILE_RECENT: {
		WCHAR tchFile[MAX_PATH];
		if (FileMRUDlg(hwnd, tchFile)) {
			FileLoad(FileLoadFlag_Default, tchFile);
		}
	} break;

	case IDT_FILE_EXIT:
	case IDM_FILE_EXIT:
		ExitApplication(hwnd);
		break;

	case IDM_FILE_CLOSE:
		TabCloseActive();
		break;

	case IDM_ENCODING_ANSI:
	case IDM_ENCODING_UNICODE:
	case IDM_ENCODING_UNICODEREV:
	case IDM_ENCODING_UTF8:
	case IDM_ENCODING_UTF8SIGN:
	case IDM_ENCODING_SELECT: {
		int iNewEncoding = iCurrentEncoding;
		if (LOWORD(wParam) == IDM_ENCODING_SELECT) {
			if (!SelectEncodingDlg(hwnd, &iNewEncoding, IDS_SELRECT_CURRENT_ENCODING)) {
				break;
			}
		} else {
			constexpr UINT mask = (CPI_DEFAULT << 4*(IDM_ENCODING_ANSI - IDM_ENCODING_ANSI))
				| (CPI_UNICODEBOM << 4*(IDM_ENCODING_UNICODE - IDM_ENCODING_ANSI))
				| (CPI_UNICODEBEBOM << 4*(IDM_ENCODING_UNICODEREV - IDM_ENCODING_ANSI))
				| (CPI_UTF8 << 4*(IDM_ENCODING_UTF8 - IDM_ENCODING_ANSI))
				| (CPI_UTF8SIGN << 4*(IDM_ENCODING_UTF8SIGN - IDM_ENCODING_ANSI));
			iNewEncoding = (mask >> (4*(LOWORD(wParam) - IDM_ENCODING_ANSI))) & 15;
		}

		if (EditSetNewEncoding(iCurrentEncoding, iNewEncoding, flagSetEncoding)) {
			if (SciCall_GetLength() == 0) {
				iCurrentEncoding = iNewEncoding;
				if (StrIsEmpty(szCurFile) || Encoding_HasBOM(iNewEncoding) == Encoding_HasBOM(iOriginalEncoding)) {
					iOriginalEncoding = iNewEncoding;
				}
			} else {
				if (iCurrentEncoding == CPI_DEFAULT || iNewEncoding == CPI_DEFAULT) {
					iOriginalEncoding = CPI_NONE;
				}
				iCurrentEncoding = iNewEncoding;
			}

			UpdateStatusBarCache(StatusItem_Encoding);
			// no Scintilla notification when internal encoding is still UTF-8
			UpdateToolbar();
			UpdateStatusbar();
			UpdateWindowTitle();
		}
	}
	break;

	case IDM_RECODE_SELECT:
		if (StrNotEmpty(szCurFile)) {
			int iNewEncoding = iCurrentEncoding;
			if (iNewEncoding < CPI_UTF7) {
				constexpr UINT mask = ((CPI_NONE + 1) << 4*CPI_DEFAULT) // unknown encoding
					| ((CPI_OEM + 1) << 4*CPI_OEM)
					| ((CPI_UNICODE + 1) << 4*CPI_UNICODEBOM)
					| ((CPI_UNICODEBE + 1) << 4*CPI_UNICODEBEBOM)
					| ((CPI_UNICODE + 1) << 4*CPI_UNICODE)
					| ((CPI_UNICODEBE + 1) << 4*CPI_UNICODEBE)
					| ((CPI_UTF8 + 1) << 4*CPI_UTF8)
					| ((CPI_UTF8 + 1) << 4*CPI_UTF8SIGN);
				iNewEncoding = ((mask >> (4*iNewEncoding)) & 15) - 1;
			}

			if (IsDocumentModified() && MsgBoxWarn(MB_OKCANCEL, IDS_ASK_RECODE) != IDOK) {
				return 0;
			}

			if (SelectEncodingDlg(hwnd, &iNewEncoding, IDS_SELRECT_RELOAD_ENCODING)) {
				iSrcEncoding = iNewEncoding;
				FileLoad(static_cast<FileLoadFlag>(FileLoadFlag_DontSave | FileLoadFlag_Reload), szCurFile);
			}
		}
		break;

	case IDM_ENCODING_SETDEFAULT:
		SelectDefEncodingDlg(hwnd);
		break;

	case IDM_LINEENDINGS_CRLF:
	case IDM_LINEENDINGS_LF:
	case IDM_LINEENDINGS_CR: {
		const int iNewEOLMode = LOWORD(wParam) - IDM_LINEENDINGS_CRLF;
		ConvertLineEndings(iNewEOLMode);
	}
	break;

	case IDM_LINEENDINGS_SETDEFAULT:
		SelectDefLineEndingDlg(hwnd);
		break;

	case IDT_EDIT_UNDO:
	case IDM_EDIT_UNDO:
		SciCall_Undo();
		break;

	case IDT_EDIT_REDO:
	case IDM_EDIT_REDO:
		SciCall_Redo();
		break;

	case IDT_EDIT_CUT:
	case IDM_EDIT_CUT:
		bLastCopyFromMe = true;
		if (SciCall_IsSelectionEmpty() && iLineSelectionMode != LineSelectionMode_None) {
			const int mode = iLineSelectionMode;
			Sci_Position iCurrentPos = SciCall_GetCurrentPos();
			const Sci_Position iCol = SciCall_GetColumn(iCurrentPos) + 1;
			SciCall_LineCut(mode & LineSelectionMode_VisualStudio);
			iCurrentPos = SciCall_GetCurrentPos();
			const Sci_Line iCurLine = SciCall_LineFromPosition(iCurrentPos);
			EditJumpTo(iCurLine + (mode != LineSelectionMode_OldVisualStudio), iCol);
		} else {
			SciCall_Cut(false);
		}
		break;

	//case IDM_EDIT_CUT_BINARY:
	//	bLastCopyFromMe = true;
	//	SciCall_Cut(true);
	//	break;

	case IDT_EDIT_COPY:
	case IDM_EDIT_COPY:
		bLastCopyFromMe = true;
		if (SciCall_IsSelectionEmpty() && iLineSelectionMode != LineSelectionMode_None) {
			SciCall_LineCopy(iLineSelectionMode & LineSelectionMode_VisualStudio);
		} else {
			SciCall_Copy(false);
		}
		UpdateToolbar();
		break;

	//case IDM_EDIT_COPY_BINARY:
	//	bLastCopyFromMe = true;
	//	SciCall_Copy(true);
	//	UpdateToolbar();
	//	break;

	case IDM_EDIT_COPYALL:
		bLastCopyFromMe = true;
		SciCall_CopyRange(0, SciCall_GetLength());
		UpdateToolbar();
		break;

	case IDM_EDIT_COPYADD:
		bLastCopyFromMe = true;
		EditCopyAppend(hwnd);
		UpdateToolbar();
		break;

	case IDT_EDIT_PASTE:
	case IDM_EDIT_PASTE:
	//case IDM_EDIT_PASTE_BINARY:
		SciCall_Paste(LOWORD(wParam) == IDM_EDIT_PASTE_BINARY);
		break;

	case IDM_EDIT_SWAP:
		if (SciCall_IsSelectionEmpty()) {
			const Sci_Position iPos = SciCall_GetCurrentPos();
			SciCall_Paste(false);
			const Sci_Position iNewPos = SciCall_GetCurrentPos();
			SciCall_SetSel(iPos, iNewPos);
			SendWMCommand(hwnd, IDM_EDIT_CLEARCLIPBOARD);
		} else {
			UINT len = 0;
			char *pClip = EditGetClipboardText(len);
			if (pClip == nullptr) {
				break;
			}
			bLastCopyFromMe = true;
			Sci_Position iPos = SciCall_GetCurrentPos();
			Sci_Position iAnchor = SciCall_GetAnchor();
			SciCall_BeginUndoAction();
			SciCall_Cut(false);
			SciCall_ReplaceSel(pClip);
			NP2HeapFree(pClip);
			if (iPos > iAnchor) {
				iPos = iAnchor + len;
			} else {
				iAnchor = iPos + len;
			}
			SciCall_SetSel(iAnchor, iPos);
			SciCall_EndUndoAction();
		}
		break;

	case IDT_EDIT_DELETE:
	case IDM_EDIT_DELETE:
		SciCall_Clear();
		break;

	case IDM_EDIT_CLEARDOCUMENT:
		SciCall_ClearAll();
		break;

	case IDM_EDIT_CLEARCLIPBOARD:
		if (OpenClipboard(hwnd)) {
			if (CountClipboardFormats() > 0) {
				EmptyClipboard();
				UpdateToolbar();
			}
			CloseClipboard();
		}
		break;

	case IDM_EDIT_SELECTALL:
		SciCall_SelectAll();
		break;

	case IDM_EDIT_SELECTWORD:
		EditSelectWord();
		break;

	case IDM_EDIT_SELECTLINE:
	case IDM_EDIT_SELECTLINE_BLOCK:
		EditSelectLines(LOWORD(wParam) == IDM_EDIT_SELECTLINE_BLOCK, iLineSelectionMode & LineSelectionMode_VisualStudio);
		break;

	case IDM_EDIT_MOVELINEUP:
		EditMoveUp();
		break;

	case IDM_EDIT_MOVELINEDOWN:
		EditMoveDown();
		break;

	case IDM_EDIT_LINETRANSPOSE:
		SciCall_LineTranspose();
		break;

	case IDM_EDIT_DUPLICATELINE:
		SciCall_LineDuplicate();
		break;

	case IDM_EDIT_REMOVEDUPLICATELINE:
	case IDM_EDIT_MERGEDUPLICATELINE:
		BeginWaitCursor();
		EditSortLines(static_cast<EditSortFlag>(EditSortFlag_DontSort | ((LOWORD(wParam) == IDM_EDIT_REMOVEDUPLICATELINE) ? EditSortFlag_RemoveDuplicate : EditSortFlag_MergeDuplicate)));
		EndWaitCursor();
		break;

	case IDM_EDIT_CUTLINE:
		bLastCopyFromMe = true;
		SciCall_LineCut(iLineSelectionMode & LineSelectionMode_VisualStudio);
		break;

	case IDM_EDIT_COPYLINE:
		bLastCopyFromMe = true;
		SciCall_LineCopy(iLineSelectionMode & LineSelectionMode_VisualStudio);
		UpdateToolbar();
		break;

	case IDM_EDIT_DELETELINE:
		SciCall_LineDelete();
		break;

	case IDM_EDIT_DELETELINELEFT:
		SciCall_DelLineLeft();
		break;

	case IDM_EDIT_DELETELINERIGHT:
		SciCall_DelLineRight();
		break;

	case IDM_EDIT_UNINDENT:
		SciCall_LineDedent();
		break;

	case IDM_EDIT_INDENT:
		SciCall_LineIndent();
		break;

	case IDM_EDIT_ENCLOSESELECTION:
		EditEncloseSelectionDlg(hwnd);
		break;

	case IDM_EDIT_SELECTIONDUPLICATE:
		SciCall_SelectionDuplicate();
		break;

	case IDM_EDIT_PADWITHSPACES:
		BeginWaitCursor();
		EditPadWithSpaces(false, false);
		EndWaitCursor();
		break;

	case IDM_EDIT_STRIP1STCHAR:
		BeginWaitCursor();
		EditStripFirstCharacter();
		EndWaitCursor();
		break;

	case IDM_EDIT_STRIPLASTCHAR:
		BeginWaitCursor();
		EditStripLastCharacter();
		EndWaitCursor();
		break;

	case IDM_EDIT_TRIMLINES:
		BeginWaitCursor();
		EditStripTrailingBlanks(false);
		EndWaitCursor();
		break;

	case IDM_EDIT_TRIMLEAD:
		BeginWaitCursor();
		EditStripLeadingBlanks(false);
		EndWaitCursor();
		break;

	case IDM_EDIT_COMPRESSWS:
		BeginWaitCursor();
		EditCompressSpaces();
		EndWaitCursor();
		break;

	case IDM_EDIT_MERGEBLANKLINES:
	case IDM_EDIT_REMOVEBLANKLINES:
		BeginWaitCursor();
		EditRemoveBlankLines(LOWORD(wParam) == IDM_EDIT_MERGEBLANKLINES);
		EndWaitCursor();
		break;

	case IDM_EDIT_MODIFYLINES:
		EditModifyLinesDlg(hwnd);
		break;

	case IDM_EDIT_ALIGN:
		if (EditAlignDlg(hwnd, &iAlignMode)) {
			BeginWaitCursor();
			EditAlignText(iAlignMode);
			EndWaitCursor();
		}
		break;

	case IDM_EDIT_SORTLINES:
		if (EditSortDlg(hwnd, &iSortOptions)) {
			BeginWaitCursor();
			EditSortLines(iSortOptions);
			EndWaitCursor();
		}
		break;

	case IDM_EDIT_COLUMNWRAP:
		if (ColumnWrapDlg(hwnd)) {
			BeginWaitCursor();
			EditWrapToColumn(iWrapColumn);
			EndWaitCursor();
		}
		break;

	case IDM_EDIT_SPLITLINES:
		BeginWaitCursor();
		SciCall_TargetFromSelection();
		SciCall_LinesSplit(0);
		EndWaitCursor();
		break;

	case IDM_EDIT_JOINLINES:
		BeginWaitCursor();
		SciCall_TargetFromSelection();
		SciCall_LinesJoin();
		EndWaitCursor();
		break;

	case IDM_EDIT_JOINLINESEX:
		BeginWaitCursor();
		EditJoinLinesEx();
		EndWaitCursor();
		break;

	case IDM_EDIT_CONVERTUPPERCASE:
	case IDM_EDIT_CONVERTLOWERCASE:
		BeginWaitCursor();
		// see CaseMapping in Editor.h
		SciCall_CustomCaseMapping(LOWORD(wParam) - IDM_EDIT_CONVERTUPPERCASE + 1);
		EndWaitCursor();
		break;

	case IDM_EDIT_CHAR2HEX:
	case IDM_EDIT_HEX2CHAR:
	case IDM_EDIT_ESCAPECCHARS:
	case IDM_EDIT_UNESCAPECCHARS:
	case IDM_EDIT_XHTML_ESCAPE_CHAR:
	case IDM_EDIT_XHTML_UNESCAPE_CHAR:
	case IDM_EDIT_INVERTCASE:
	case IDM_EDIT_TITLECASE:
	case IDM_EDIT_SENTENCECASE:
	case IDM_EDIT_MAP_FULLWIDTH:
	case IDM_EDIT_MAP_HALFWIDTH:
	case IDM_EDIT_MAP_SIMPLIFIED_CHINESE:
	case IDM_EDIT_MAP_TRADITIONAL_CHINESE:
	case IDM_EDIT_MAP_HIRAGANA:
	case IDM_EDIT_MAP_KATAKANA:
	case IDM_EDIT_MAP_MALAYALAM_LATIN:
	case IDM_EDIT_MAP_DEVANAGARI_LATIN:
	case IDM_EDIT_MAP_CYRILLIC_LATIN:
	case IDM_EDIT_MAP_BENGALI_LATIN:
	case IDM_EDIT_MAP_HANGUL_DECOMPOSITION:
		BeginWaitCursor();
		SciCall_CustomCaseMapping(LOWORD(wParam));
		EndWaitCursor();
		break;

	case IDM_EDIT_MAP_HANJA_HANGUL:
		// implemented in ScintillaWin::SelectionToHangul().
		SendMessage(hwndEdit, WM_IME_KEYDOWN, VK_HANJA, 0);
		break;

	case IDM_EDIT_CONVERTTABS:
	case IDM_EDIT_CONVERTTABS2:
		BeginWaitCursor();
		EditTabsToSpaces(fvCurFile.iTabWidth, LOWORD(wParam) == IDM_EDIT_CONVERTTABS2);
		EndWaitCursor();
		break;

	case IDM_EDIT_CONVERTSPACES:
	case IDM_EDIT_CONVERTSPACES2:
		BeginWaitCursor();
		EditSpacesToTabs(fvCurFile.iTabWidth, LOWORD(wParam) == IDM_EDIT_CONVERTSPACES2);
		EndWaitCursor();
		break;

	case IDM_EDIT_INSERT_XMLTAG:
		EditInsertTagDlg(hwnd);
		break;

	case IDM_EDIT_INSERT_GUID: {
		GUID guid;
		if (S_OK == CoCreateGuid(&guid)) {
			char guidBuf[40]{};
			sprintf(guidBuf, "%08x-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x",
					static_cast<unsigned int>(guid.Data1), guid.Data2, guid.Data3,
					guid.Data4[0], guid.Data4[1],
					guid.Data4[2], guid.Data4[3], guid.Data4[4],
					guid.Data4[5], guid.Data4[6], guid.Data4[7]
				   );
			SciCall_ReplaceSel(guidBuf);
		}
	}
	break;

	case IDM_INSERT_UNICODE_LRM:
	case IDM_INSERT_UNICODE_RLM:
	case IDM_INSERT_UNICODE_ZWJ:
	case IDM_INSERT_UNICODE_ZWNJ:
	case IDM_INSERT_UNICODE_LRE:
	case IDM_INSERT_UNICODE_RLE:
	case IDM_INSERT_UNICODE_LRO:
	case IDM_INSERT_UNICODE_RLO:
	case IDM_INSERT_UNICODE_PDF:
	case IDM_INSERT_UNICODE_NADS:
	case IDM_INSERT_UNICODE_NODS:
	case IDM_INSERT_UNICODE_ASS:
	case IDM_INSERT_UNICODE_ISS:
	case IDM_INSERT_UNICODE_AAFS:
	case IDM_INSERT_UNICODE_IAFS:
	case IDM_INSERT_UNICODE_RS:
	case IDM_INSERT_UNICODE_US:
	case IDM_INSERT_UNICODE_LS:
	case IDM_INSERT_UNICODE_PS:
	case IDM_INSERT_UNICODE_ZWSP:
	case IDM_INSERT_UNICODE_WJ:
	case IDM_INSERT_UNICODE_LRI:
	case IDM_INSERT_UNICODE_RLI:
	case IDM_INSERT_UNICODE_FSI:
	case IDM_INSERT_UNICODE_PDI:
	case IDM_INSERT_UNICODE_ALM:
	case IDM_INSERT_UNICODE_SHY:
		EditInsertUnicodeControlCharacter(LOWORD(wParam));
		break;

	case IDM_EDIT_INSERT_ENCODING: {
		char msz[40] = {'\0'};
		const char *enc = mEncoding[iCurrentEncoding].pszParseNames;
		const char *sep = strchr(enc, ',');
		if (sep != nullptr) {
			strncpy(msz, enc, min<size_t>(sep - enc, COUNTOF(msz) - 1));
		} else {
			WideCharToMultiByte(CP_UTF8, 0, cachedStatusItem.pszEncoding, -1, msz, COUNTOF(msz), nullptr, nullptr);
		}
		if (pLexCurrent->iLexer == SCLEX_PYTHON || pLexCurrent->iLexer == SCLEX_RUBY) {
			const Sci_Position iCurrentPos = SciCall_GetCurrentPos();
			const Sci_Line iCurLine = SciCall_LineFromPosition(iCurrentPos);
			const Sci_Position iCurrentLinePos = iCurrentPos - SciCall_PositionFromLine(iCurLine);
			if (iCurLine < 2 && iCurrentLinePos == 0) {
				char cmsz[128];
				sprintf(cmsz, "#-*- coding: %s -*-", msz);
				SciCall_ReplaceSel(cmsz);
				break;
			}
		}
		SciCall_ReplaceSel(msz);
	}
	break;

	case IDM_EDIT_INSERT_SHEBANG:
		EditInsertScriptShebangLine();
		break;

	case IDM_EDIT_INSERT_SHORTDATE:
	case IDM_EDIT_INSERT_LONGDATE:
		EditInsertDateTime(LOWORD(wParam) == IDM_EDIT_INSERT_SHORTDATE);
		break;

	case IDM_EDIT_INSERT_LOC_DATE:
	case IDM_EDIT_INSERT_LOC_DATETIME: {
		SYSTEMTIME lt;
		char mszBuf[40];
		// Local
		GetLocalTime(&lt);
		if (LOWORD(wParam) == IDM_EDIT_INSERT_LOC_DATE) {
			sprintf(mszBuf, "%04d-%02d-%02d", lt.wYear, lt.wMonth, lt.wDay);
		} else {
			sprintf(mszBuf, "%04d-%02d-%02d %02d:%02d:%02d", lt.wYear, lt.wMonth, lt.wDay, lt.wHour, lt.wMinute, lt.wSecond);
		}
		SciCall_ReplaceSel(mszBuf);
	}
	break;

	case IDM_EDIT_INSERT_UTC_DATETIME: {
		SYSTEMTIME lt;
		char mszBuf[40];
		// UTC
		GetSystemTime(&lt);
		sprintf(mszBuf, "%04d-%02d-%02dT%02d:%02d:%02dZ", lt.wYear, lt.wMonth, lt.wDay, lt.wHour, lt.wMinute, lt.wSecond);
		SciCall_ReplaceSel(mszBuf);
	}
	break;

	// https://www.frenk.com/2009/12/convert-filetime-to-unix-timestamp/
	case IDM_EDIT_INSERT_TIMESTAMP:		// second	1000 milli
	case IDM_EDIT_INSERT_TIMESTAMP_MS:	// milli	1000 micro
	case IDM_EDIT_INSERT_TIMESTAMP_US:	// micro 	1000 nano
	case IDM_EDIT_INSERT_TIMESTAMP_NS: {// nano
		char mszBuf[40];
		FILETIME ft;
		// Windows timestamp in 100-nanosecond
#if _WIN32_WINNT >= _WIN32_WINNT_WIN8
		GetSystemTimePreciseAsFileTime(&ft);
#else
		GetSystemTimeAsFileTime(&ft);
#endif
		uint64_t timestamp = (static_cast<uint64_t>(ft.dwHighDateTime) << 32) | ft.dwLowDateTime;
		// Between Jan 1, 1601 and Jan 1, 1970 there are 11644473600 seconds
		timestamp -= UINT64_C(11644473600) * 1000 * 1000 * 10;
		switch (LOWORD(wParam)) {
		case IDM_EDIT_INSERT_TIMESTAMP:		// second	1000 milli
			timestamp /= 1000U * 1000 * 10;
			break;
		case IDM_EDIT_INSERT_TIMESTAMP_MS:	// milli	1000 micro
			timestamp /= 1000U * 10;
			break;
		case IDM_EDIT_INSERT_TIMESTAMP_US:	// micro 	1000 nano
			timestamp /= 10U;
			break;
		case IDM_EDIT_INSERT_TIMESTAMP_NS:	// nano
			timestamp *= 100U;
			break;
		}
		sprintf(mszBuf, "%" PRIu64, timestamp);
		SciCall_ReplaceSel(mszBuf);
	}
	break;

	case CMD_INSERTFILENAME_NOEXT:
	case IDM_EDIT_INSERT_FILENAME:
	case IDM_EDIT_INSERT_PATHNAME:
	case CMD_COPYFILENAME_NOEXT:
	case CMD_COPYFILENAME:
	case CMD_COPYPATHNAME: {
		SHFILEINFO shfi;
		WCHAR *pszInsert = shfi.szDisplayName;

		const int cmd = LOWORD(wParam);
		if (StrNotEmpty(szCurFile)) {
			if (cmd == IDM_EDIT_INSERT_FILENAME || cmd == CMD_COPYFILENAME || cmd == CMD_INSERTFILENAME_NOEXT || cmd == CMD_COPYFILENAME_NOEXT) {
				SHGetFileInfo2(szCurFile, 0, &shfi, sizeof(SHFILEINFO), SHGFI_DISPLAYNAME);
			} else {
				pszInsert = szCurFile;
			}
		} else {
			GetString(IDS_UNTITLED, shfi.szDisplayName, COUNTOF(shfi.szDisplayName));
		}
		if (cmd == CMD_INSERTFILENAME_NOEXT || cmd == CMD_COPYFILENAME_NOEXT) {
			PathRemoveExtension(pszInsert);
		}

		if (cmd == CMD_COPYFILENAME || cmd == CMD_COPYFILENAME_NOEXT || cmd == CMD_COPYPATHNAME) {
			SetClipData(hwnd, pszInsert);
		} else {
			char mszBuf[MAX_PATH * kMaxMultiByteCount];
			const UINT cpEdit = SciCall_GetCodePage();
			WideCharToMultiByte(cpEdit, 0, pszInsert, -1, mszBuf, COUNTOF(mszBuf), nullptr, nullptr);
			//const Sci_Position iSelStart = SciCall_GetSelectionStart();
			SciCall_ReplaceSel(mszBuf);
			//SciCall_SetAnchor(iSelStart);
		}
	}
	break;

	case IDM_EDIT_LINECOMMENT:
		EditToggleCommentLine(false);
		break;

	case IDM_EDIT_STREAMCOMMENT:
		EditToggleCommentBlock(false);
		break;

	case IDM_EDIT_URLENCODE:
	case IDM_EDIT_URLCOMPONENTENCODE:
		EditURLEncode(LOWORD(wParam) == IDM_EDIT_URLCOMPONENTENCODE);
		break;

	case IDM_EDIT_URLDECODE:
		EditURLDecode();
		break;

	case IDM_EDIT_SHOW_HEX:
		BeginWaitCursor();
		EditShowHex();
		EndWaitCursor();
		break;

	case IDM_EDIT_SHOW_CHAR_INFO:
		EditShowCharacterInfo();
		break;

	case IDM_EDIT_COPYRTF:
	case IDM_EDIT_CODE_COMPRESS:
	case IDM_EDIT_CODE_PRETTY:
		BeginWaitCursor();
		EditFormatCode(LOWORD(wParam));
		EndWaitCursor();
		break;

	case IDM_EDIT_BASE64_ENCODE:
	case IDM_EDIT_BASE64_SAFE_ENCODE:
	case IDM_EDIT_BASE64_HTML_EMBEDDED_IMAGE:
		BeginWaitCursor();
		EditBase64Encode(static_cast<Base64EncodingFlag>(LOWORD(wParam) - IDM_EDIT_BASE64_ENCODE));
		EndWaitCursor();
		break;

	case IDM_EDIT_BASE64_DECODE:
	case IDM_EDIT_BASE64_DECODE_AS_HEX:
		BeginWaitCursor();
		EditBase64Decode(LOWORD(wParam) == IDM_EDIT_BASE64_DECODE_AS_HEX);
		EndWaitCursor();
		break;

	case IDM_EDIT_NUM2HEX:
	case IDM_EDIT_NUM2DEC:
	case IDM_EDIT_NUM2BIN:
	case IDM_EDIT_NUM2OCT:
		EditConvertNumRadix(LOWORD(wParam));
		break;

	case IDM_EDIT_FINDMATCHINGBRACE:
	case IDM_EDIT_SELTOMATCHINGBRACE: {
		Sci_Position iBrace2 = INVALID_POSITION;
		Sci_Position iCurPos = SciCall_GetCurrentPos();
		Sci_Position iPos = iCurPos;
		int ch = SciCall_GetCharAt(iPos);
		if (IsBraceMatchChar(ch)) {
			iBrace2 = SciCall_BraceMatch(iPos);
		} else { // Try one before
			iPos = SciCall_PositionBefore(iPos);
			ch = SciCall_GetCharAt(iPos);
			if (IsBraceMatchChar(ch)) {
				iBrace2 = SciCall_BraceMatch(iPos);
			}
		}
		if (iBrace2 >= 0) {
			if (LOWORD(wParam) == IDM_EDIT_FINDMATCHINGBRACE) {
				SciCall_GotoPos(iBrace2);
				break;
			}
			Sci_Position iAnchorPos = SciCall_GetAnchor();
			const Sci_Position iMinPos = min(iAnchorPos, iCurPos);
			const Sci_Position iMaxPos = max(iAnchorPos, iCurPos);
			if (iBrace2 > iPos) {
				iAnchorPos = min(iPos, iMinPos);
				iCurPos = max(iBrace2 + 1, iMaxPos);
			} else {
				iAnchorPos = max(iPos + 1, iMaxPos);
				iCurPos = min(iBrace2, iMinPos);
			}
			SciCall_SetSel(iAnchorPos, iCurPos);
		}
	}
	break;

	// Main Bookmark Functions
	case BME_EDIT_BOOKMARKNEXT:
	case BME_EDIT_BOOKMARKPREV: {
		const Sci_Position iPos = SciCall_GetCurrentPos();
		const Sci_Line iLine = SciCall_LineFromPosition(iPos);

		Sci_Line iNextLine;
		if (LOWORD(wParam) == BME_EDIT_BOOKMARKNEXT) {
			iNextLine = SciCall_MarkerNext(iLine + 1, MarkerBitmask_Bookmark);
			if (iNextLine < 0) {
				iNextLine = SciCall_MarkerNext(0, MarkerBitmask_Bookmark);
			}
		} else {
			iNextLine = SciCall_MarkerPrevious(iLine - 1, MarkerBitmask_Bookmark);
			if (iNextLine < 0) {
				const Sci_Line iLines = SciCall_GetLineCount();
				iNextLine = SciCall_MarkerPrevious(iLines, MarkerBitmask_Bookmark);
			}
		}

		if (iNextLine >= 0) {
			editMarkAll.ignoreSelectionUpdate = true;
			SciCall_EnsureVisible(iNextLine);
			SciCall_GotoLine(iNextLine);
			SciCall_SetYCaretPolicy(CARET_SLOP | CARET_STRICT | CARET_EVEN, 10);
			SciCall_ScrollCaret();
			SciCall_SetYCaretPolicy(CARET_EVEN, 0);
		}
	}
	break;

	case BME_EDIT_BOOKMARKTOGGLE:
		EditToggleBookmarkAt(-1);
		break;

	case BME_EDIT_BOOKMARKSELECT:
		EditBookmarkSelectAll();
		break;

	case BME_EDIT_BOOKMARKCLEAR:
		SciCall_MarkerDeleteAll(MarkerNumber_Bookmark);
		break;

	case IDT_VIEW_PREVIEW:
	case IDM_VIEW_MARKDOWN_PREVIEW:
		PreviewShow(!bPreviewVisible);
		break;

	case IDM_VIEW_PREVIEW_ONLY:
		PreviewOnlySet(!bPreviewOnly);
		break;

	case IDM_VIEW_SIDEBAR:
	case IDT_VIEW_SIDEBAR:
		SidebarShow(!bSidebarVisible);
		break;

	case IDM_VIEW_VIM_MODE:
	case IDT_VIEW_VIM_MODE: {
		const bool bEnableVim = !VimIsEnabled();
		VimSetEnabled(bEnableVim);
		IniSetInt(INI_SECTION_NAME_SETTINGS, L"VimMode", bEnableVim ? 1 : 0);
		UpdateToolbar();
		break;
	}

	case IDM_EDIT_FINDINFILES:
		EditFindInFilesDlg(hwnd);
		break;

	case IDT_EDIT_FIND:
	case IDT_EDIT_REPLACE:
	case IDM_EDIT_FIND:
	case IDM_EDIT_REPLACE: {
		const bool bReplace = (LOWORD(wParam) == IDM_EDIT_REPLACE) || (LOWORD(wParam) == IDT_EDIT_REPLACE);
		if (hDlgFindReplace == nullptr) {
			hDlgFindReplace = EditFindReplaceDlg(hwnd, efrData, bReplace);
		} else {
			if (bReplace != (GetDlgItem(hDlgFindReplace, IDC_REPLACETEXT) != nullptr)) {
				SendWMCommand(hDlgFindReplace, IDC_TOGGLEFINDREPLACE);
				DestroyWindow(hDlgFindReplace);
				hDlgFindReplace = EditFindReplaceDlg(hwnd, efrData, bReplace);
			} else {
				SetForegroundWindow(hDlgFindReplace);
				SendMessage(hDlgFindReplace, APPM_COPYDATA, 0, 0);
			}
		}
	}
	break;

	case IDM_EDIT_FINDNEXT:
	case IDM_EDIT_FINDPREV:
	case IDM_EDIT_REPLACENEXT:
	case IDM_EDIT_SELTONEXT:
	case IDM_EDIT_SELTOPREV:
		if (SciCall_GetLength() == 0) {
			break;
		}

		if (!efrData.HasFindText() && LOWORD(wParam) != IDM_EDIT_REPLACENEXT) {
			EditSaveSelectionAsFindText(efrData, IDM_EDIT_SAVEFIND, false);
			if (!efrData.HasFindText()) {
				SendWMCommand(hwnd, IDM_EDIT_FIND);
				break;
			}
		}

		switch (LOWORD(wParam)) {
		case IDM_EDIT_FINDNEXT:
			EditFindNext(efrData, false);
			break;

		case IDM_EDIT_FINDPREV:
			EditFindPrev(efrData, false);
			break;

		case IDM_EDIT_REPLACENEXT:
			if (efrData.ReplaceInitialized()) {
				EditReplace(efrData);
			} else {
				SendWMCommand(hwnd, IDM_EDIT_REPLACE);
			}
			break;

		case IDM_EDIT_SELTONEXT:
			EditFindNext(efrData, true);
			break;

		case IDM_EDIT_SELTOPREV:
			EditFindPrev(efrData, true);
			break;
		}
		break;

	case IDM_EDIT_SELTODOCEND:
		SciCall_SetSelectionEnd(SciCall_GetLength());
		break;
	case IDM_EDIT_SELTODOCSTART:
		SciCall_SetSelectionStart(0);
		break;

	case IDM_EDIT_COMPLETEWORD:
		EditCompleteWord(AutoCompleteCondition_Normal, true);
		break;

	case IDM_EDIT_GOTOLINE:
		EditLineNumDlg(hwnd);
		break;

	//case IDM_EDIT_NAVIGATE_BACKWARD:
	//case IDM_EDIT_NAVIGATE_FORWARD:
	//	break;

	case IDM_EDIT_GOTO_BLOCK_START:
	case IDM_EDIT_GOTO_BLOCK_END:
	case IDM_EDIT_GOTO_PREVIOUS_BLOCK:
	case IDM_EDIT_GOTO_NEXT_BLOCK:
	case IDM_EDIT_GOTO_PREV_SIBLING_BLOCK:
	case IDM_EDIT_GOTO_NEXT_SIBLING_BLOCK:
		EditGotoBlock(LOWORD(wParam));
		break;

	case IDT_VIEW_SCHEME:
	case IDM_VIEW_SCHEME:
	case IDM_VIEW_SCHEME_FAVORITE:
		Style_SelectLexerDlg(hwnd, LOWORD(wParam) == IDM_VIEW_SCHEME_FAVORITE);
		break;

	case IDT_VIEW_SCHEMECONFIG:
	case IDM_VIEW_SCHEME_CONFIG:
		Style_ConfigDlg(hwnd);
		break;

	case IDM_VIEW_USEDEFAULT_CODESTYLE:
		Style_ToggleUseDefaultCodeStyle();
		break;

	case IDM_VIEW_STYLE_THEME_SYSTEM:
	case IDM_VIEW_STYLE_THEME_LIGHT:
	case IDM_VIEW_STYLE_THEME_DARK:
		Style_OnStyleThemeChanged(hwnd, LOWORD(wParam) - IDM_VIEW_STYLE_THEME_LIGHT);
		break;

	case IDM_VIEW_DEFAULT_CODE_FONT:
	case IDM_VIEW_DEFAULT_TEXT_FONT:
		Style_SetDefaultFont(hwnd, LOWORD(wParam) == IDM_VIEW_DEFAULT_CODE_FONT);
		// the preview copies the editor font, so it has to be rebuilt right away
		// instead of waiting for the next keystroke
		PreviewSetupStyles();
		PreviewRender();
		break;

	case IDT_VIEW_WORDWRAP:
	case IDM_VIEW_WORDWRAP: {
		fWordWrapG = fvCurFile.fWordWrap = !fvCurFile.fWordWrap;
		SciCall_SetWrapMode(fvCurFile.fWordWrap ? iWordWrapMode : SC_WRAP_NONE);
		UpdateToolbar();
	} break;

	case IDM_VIEW_WORDWRAPSETTINGS:
		if (WordWrapSettingsDlg(hwnd)) {
			SciCall_SetWrapMode(fvCurFile.fWordWrap ? iWordWrapMode : SC_WRAP_NONE);
			SciCall_SetMarginOptions(bWordWrapSelectSubLine ? SC_MARGINOPTION_SUBLINESELECT : SC_MARGINOPTION_NONE);
			EditSetWrapIndentMode(fvCurFile.iTabWidth, fvCurFile.iIndentWidth);
			SetWrapVisualFlags();
			UpdateToolbar();
		}
		break;

	case IDM_VIEW_LONGLINEMARKER:
		bMarkLongLines = !bMarkLongLines;
		if (bMarkLongLines) {
			SciCall_SetEdgeMode((iLongLineMode == EDGE_LINE) ? EDGE_LINE : EDGE_BACKGROUND);
			Style_SetLongLineColors();
		} else {
			SciCall_SetEdgeMode(EDGE_NONE);
		}
		break;

	case IDM_VIEW_LONGLINESETTINGS:
		if (LongLineSettingsDlg(hwnd)) {
			bMarkLongLines = true;
			SciCall_SetEdgeMode((iLongLineMode == EDGE_LINE) ? EDGE_LINE : EDGE_BACKGROUND);
			Style_SetLongLineColors();
			SciCall_SetEdgeColumn(fvCurFile.iLongLinesLimit);
		}
		break;

	case IDM_VIEW_TABSASSPACES:
		SciCall_SetUseTabs(fvCurFile.bTabsAsSpaces);
		fvCurFile.mask |= FV_TABSASSPACES;
		fvCurFile.bTabsAsSpaces = !fvCurFile.bTabsAsSpaces;
		break;

	case IDM_VIEW_TABSETTINGS:
		if (TabSettingsDlg(hwnd)) {
			fvCurFile.Apply();
		}
		break;

	case IDM_VIEW_SHOWINDENTGUIDES:
		bShowIndentGuides = !bShowIndentGuides;
		Style_SetIndentGuides(bShowIndentGuides);
		break;

	case IDM_VIEW_LINENUMBERS:
		bShowLineNumbers = !bShowLineNumbers;
		UpdateLineNumberWidth();
		break;

	case IDM_VIEW_MARGIN:
		bShowBookmarkMargin = !bShowBookmarkMargin;
		UpdateBookmarkMarginWidth();
		Style_SetBookmark();
		break;

	case IDM_VIEW_CHANGE_HISTORY_MARKER:
		if (iChangeHistoryMarker != SC_CHANGE_HISTORY_DISABLED || !SciCall_CanUndo()) {
			iChangeHistoryMarker = (iChangeHistoryMarker == SC_CHANGE_HISTORY_DISABLED)? (SC_CHANGE_HISTORY_ENABLED | SC_CHANGE_HISTORY_MARKERS) : SC_CHANGE_HISTORY_DISABLED;
			UpdateBookmarkMarginWidth();
			SciCall_SetChangeHistory(iChangeHistoryMarker);
		}
		break;

	case IDM_VIEW_AUTOCOMPLETION_SETTINGS:
		if (AutoCompletionSettingsDlg(hwnd)) {
			if ((autoCompletionConfig.iCompleteOption & AutoCompletionOption_CompleteWord) == 0) {
				SciCall_AutoCCancel();
			}
		}
		break;

	case IDM_VIEW_AUTOCOMPLETION_IGNORECASE:
		autoCompletionConfig.bIgnoreCase = !autoCompletionConfig.bIgnoreCase;
		SciCall_AutoCCancel();
		break;

	case IDM_SET_LATEX_INPUT_METHOD:
		autoCompletionConfig.bLaTeXInputMethod = !autoCompletionConfig.bLaTeXInputMethod;
		break;

	case IDM_SET_MULTIPLE_SELECTION:
	case IDM_SET_SELECTIONASFINDTEXT:
	case IDM_SET_PASTEBUFFERASFINDTEXT:
	case IDM_SET_UNDO_REDO_SELECTION: {
		const int option = 1 << (LOWORD(wParam) - IDM_SET_MULTIPLE_SELECTION);
		if (iSelectOption & option) {
			iSelectOption &= ~option;
		} else {
			iSelectOption |= option;
		}
		if (option == SelectOption_EnableMultipleSelection) {
			SciCall_SetMultipleSelection(iSelectOption & SelectOption_EnableMultipleSelection);
		} else if (option == SelectOption_UndoRedoRememberSelection) {
			SciCall_SetUndoSelectionHistory((iSelectOption & SelectOption_UndoRedoRememberSelection) ? (SC_UNDO_SELECTION_HISTORY_ENABLED | SC_UNDO_SELECTION_HISTORY_SCROLL): SC_UNDO_SELECTION_HISTORY_DISABLED);
		}
	} break;

	case IDM_LINE_SELECTION_MODE_NONE:
	case IDM_LINE_SELECTION_MODE_VS:
	case IDM_LINE_SELECTION_MODE_NORMAL:
	case IDM_LINE_SELECTION_MODE_OLDVS:
		iLineSelectionMode = LOWORD(wParam) - IDM_LINE_SELECTION_MODE_NONE;
		if (iLineSelectionMode == LineSelectionMode_None) {
			SciCall_SetSelectionMode(SC_SEL_STREAM);
		}
		break;

	case IDM_VIEW_MARKOCCURRENCES_OFF:
	case IDM_VIEW_MARKOCCURRENCES_CASE:
	case IDM_VIEW_MARKOCCURRENCES_WORD:
	case IDM_VIEW_MARKOCCURRENCES_BOOKMARK: {
		const int mask = 1 << (LOWORD(wParam) - IDM_VIEW_MARKOCCURRENCES_OFF);
		if (bMarkOccurrences & mask) {
			bMarkOccurrences &= ~mask;
		} else {
			bMarkOccurrences |= mask;
		}
		if (bMarkOccurrences & MarkOccurrences_Enable) {
			editMarkAll.MarkAll(FALSE, bMarkOccurrences);
		} else {
			editMarkAll.Clear();
		}
		UpdateStatusbar();
	} break;

	case IDM_VIEW_SHOW_FOLDING:
		bShowCodeFolding = !bShowCodeFolding;
		UpdateFoldMarginWidth();
		UpdateToolbar();
		if (!bShowCodeFolding) {
			FoldToggleAll(FOLD_ACTION_EXPAND);
		}
		break;

	case IDT_VIEW_TOGGLEFOLDS:
	case IDM_VIEW_FOLD_DEFAULT:
		if (bShowCodeFolding) {
			FoldToggleDefault(FOLD_ACTION_SNIFF);
		}
		break;

	case IDM_VIEW_FOLD_ALL:
		if (bShowCodeFolding) {
			FoldToggleAll(FOLD_ACTION_SNIFF);
		}
		break;

	case IDM_VIEW_FOLD_CURRENT_BLOCK:
		if (bShowCodeFolding) {
			FoldToggleCurrentBlock(FOLD_ACTION_SNIFF);
		}
		break;

	case IDM_VIEW_FOLD_CURRENT_LEVEL:
		if (bShowCodeFolding) {
			FoldToggleCurrentLevel(FOLD_ACTION_SNIFF);
		}
		break;

	case IDM_VIEW_FOLD_LEVEL1:
	case IDM_VIEW_FOLD_LEVEL2:
	case IDM_VIEW_FOLD_LEVEL3:
	case IDM_VIEW_FOLD_LEVEL4:
	case IDM_VIEW_FOLD_LEVEL5:
	case IDM_VIEW_FOLD_LEVEL6:
	case IDM_VIEW_FOLD_LEVEL7:
	case IDM_VIEW_FOLD_LEVEL8:
	case IDM_VIEW_FOLD_LEVEL9:
	case IDM_VIEW_FOLD_LEVEL10:
		if (bShowCodeFolding) {
			FoldToggleLevel(LOWORD(wParam) - IDM_VIEW_FOLD_LEVEL1, FOLD_ACTION_SNIFF);
		}
		break;

	case IDM_VIEW_SHOWWHITESPACE:
		bViewWhiteSpace = !bViewWhiteSpace;
		SciCall_SetViewWS(bViewWhiteSpace ? SCWS_VISIBLEALWAYS : SCWS_INVISIBLE);
		break;

	case IDM_VIEW_SHOWEOLS:
		bViewEOLs = !bViewEOLs;
		SciCall_SetViewEOL(bViewEOLs);
		break;

	case IDM_VIEW_WORDWRAPSYMBOLS:
		bShowWordWrapSymbols = !bShowWordWrapSymbols;
		SetWrapVisualFlags();
		break;

	case IDM_VIEW_UNICODE_CONTROL_CHAR:
		bShowUnicodeControlCharacter = !bShowUnicodeControlCharacter;
		EditShowUnicodeControlCharacter(bShowUnicodeControlCharacter);
		InvalidateStyleRedraw();
		break;

	case IDM_VIEW_SHOWCALLTIP_OFF:
	case IDM_VIEW_SHOWCALLTIP_RGBA:
	case IDM_VIEW_SHOWCALLTIP_ARGB:
	case IDM_VIEW_SHOWCALLTIP_BGRA:
	case IDM_VIEW_SHOWCALLTIP_ABGR:
		callTipInfo.showCallTip = static_cast<ShowCallTip>(LOWORD(wParam) - IDM_VIEW_SHOWCALLTIP_OFF);
		SciCall_SetMouseDwellTime((callTipInfo.showCallTip == ShowCallTip_None)? SC_TIME_FOREVER : CallTipDefaultMouseDwellTime);
		break;

	case IDM_VIEW_MATCHBRACES:
		bMatchBraces = !bMatchBraces;
		if (bMatchBraces) {
			SCNotification scn;
			scn.nmhdr.hwndFrom = hwndEdit;
			scn.nmhdr.idFrom = IDC_EDIT;
			scn.nmhdr.code = SCN_UPDATEUI;
			scn.updated = SC_UPDATE_APP_CUSTOM;
			SendMessage(hwnd, WM_NOTIFY, IDC_EDIT, AsInteger<LPARAM>(&scn));
		} else {
			SciCall_BraceHighlight(INVALID_POSITION, INVALID_POSITION);
		}
		break;

	case IDM_VIEW_HIGHLIGHTCURRENT_BLOCK:
		bHighlightCurrentBlock = !bHighlightCurrentBlock;
		SciCall_MarkerEnableHighlight(bHighlightCurrentBlock);
		break;

	case IDM_VIEW_HIGHLIGHTCURRENTLINE_NONE:
	case IDM_VIEW_HIGHLIGHTCURRENTLINE_BACK:
	case IDM_VIEW_HIGHLIGHTCURRENTLINE_FRAME:
		iHighlightCurrentLine = static_cast<LineHighlightMode>(LOWORD(wParam) - IDM_VIEW_HIGHLIGHTCURRENTLINE_NONE);
		Style_HighlightCurrentLine();
		break;

	case IDM_VIEW_HIGHLIGHTCURRENTLINE_SUBLINE:
		bHighlightCurrentSubLine = !bHighlightCurrentSubLine;
		SciCall_SetCaretLineHighlightSubLine(bHighlightCurrentSubLine);
		break;

	case IDT_VIEW_ZOOMIN:
	case IDM_VIEW_ZOOMIN:
		SciCall_ZoomIn();
		break;

	case IDT_VIEW_ZOOMOUT:
	case IDM_VIEW_ZOOMOUT:
		SciCall_ZoomOut();
		break;

	case IDM_VIEW_ZOOM_LEVEL:
		ZoomLevelDlg(hwnd, false);
		break;

	case IDM_VIEW_RESETZOOM:
		SciCall_SetZoom(100);
		break;

	case IDM_VIEW_MENU:
		bShowMenu = !bShowMenu;
		SetMenu(hwnd, bShowMenu ? hmenuMain : nullptr);
		break;

	case IDM_VIEW_TOOLBAR:
		bShowToolbar = !bShowToolbar;
		if (bShowToolbar) {
			UpdateToolbar();
			ShowWindow(hwndReBar, SW_SHOW);
		} else {
			ShowWindow(hwndReBar, SW_HIDE);
		}
		SendWMSize(hwnd);
		break;

	case IDM_VIEW_CUSTOMIZE_TOOLBAR:
		SendMessage(hwndToolbar, TB_CUSTOMIZE, 0, 0);
		break;

	case IDM_VIEW_AUTO_SCALE_TOOLBAR:
		iAutoScaleToolbar = iAutoScaleToolbar ? 0 : USER_DEFAULT_SCREEN_DPI;
		MsgThemeChanged(hwnd, 0, 0);
		break;

#if NP2_ENABLE_HIDPI_IMAGE_RESOURCE
	case IDM_VIEW_USE_LARGE_TOOLBAR:
		// real on/off switch: the menu draws this as a check box, so a checked
		// entry must go back to the normal size on the next click. The old code
		// stepped 96 -> 144 -> 192 -> 96, which made the toolbar grow once more
		// before it returned to normal.
		if (iAutoScaleToolbar > USER_DEFAULT_SCREEN_DPI) {
			iAutoScaleToolbar = USER_DEFAULT_SCREEN_DPI;
		} else if (iAutoScaleToolbar == USER_DEFAULT_SCREEN_DPI) {
			// "auto scale" off is 0: enabling the large toolbar must still start
			// from the normal size
			iAutoScaleToolbar = USER_DEFAULT_SCREEN_DPI + USER_DEFAULT_SCREEN_DPI/2;
		} else {
			iAutoScaleToolbar = USER_DEFAULT_SCREEN_DPI + USER_DEFAULT_SCREEN_DPI/2;
		}
		MsgThemeChanged(hwnd, 0, 0);
		break;
#endif

	case IDM_VIEW_STATUSBAR:
		bShowStatusbar = !bShowStatusbar;
		if (bShowStatusbar) {
			ShowWindow(hwndStatus, SW_SHOW);
		} else {
			ShowWindow(hwndStatus, SW_HIDE);
		}
		SendWMSize(hwnd);
		break;

	case IDM_VIEW_CLEARWINPOS:
		ClearWindowPositionHistory();
		break;

	case IDM_VIEW_STICKY_WINDOW_POSITION:
		if (!bStickyWindowPosition) {
			SaveSettingsNow(false, true);
		}
		bStickyWindowPosition = !bStickyWindowPosition;
		IniSetBoolEx(INI_SECTION_NAME_FLAGS, L"StickyWindowPosition", bStickyWindowPosition, false);
		break;

	case IDM_VIEW_REUSEWINDOW:
		bReuseWindow = !bReuseWindow;
		IniSetBoolEx(INI_SECTION_NAME_FLAGS, L"ReuseWindow", bReuseWindow, false);
		break;

	case IDM_VIEW_OPENINNEWTAB:
		bOpenInNewTab = !bOpenInNewTab;
		IniSetBoolEx(INI_SECTION_NAME_FLAGS, L"OpenInNewTab", bOpenInNewTab, true);
		break;

	case IDM_VIEW_REMEMBERCARET:
		bRememberCaretPos = !bRememberCaretPos;
		break;

	case IDM_VIEW_TABDBLCLK_NEW:
		bTabBarDoubleClickNew = !bTabBarDoubleClickNew;
		break;

	case IDM_VIEW_SINGLEFILEINSTANCE:
		bSingleFileInstance = !bSingleFileInstance;
		IniSetBoolEx(INI_SECTION_NAME_FLAGS, L"SingleFileInstance", bSingleFileInstance, true);
		break;

	case IDT_VIEW_ALWAYSONTOP:
	case IDM_VIEW_ALWAYSONTOP:
		if (IsTopMost()) {
			bAlwaysOnTop = false;
			flagAlwaysOnTop = TripleBoolean_NotSet;
			SetWindowPos(hwnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
		} else {
			bAlwaysOnTop = true;
			flagAlwaysOnTop = TripleBoolean_NotSet;
			SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
		}
		UpdateToolbar();
		break;

	case IDM_VIEW_MINTOTRAY:
		bMinimizeToTray = !bMinimizeToTray;
		break;

	case IDM_VIEW_TRANSPARENT:
	case IDM_VIEW_TRANSPARENT_INACTIVE: {
		const TransparentMode mode = static_cast<TransparentMode>(LOWORD(wParam) - IDM_VIEW_TRANSPARENT + 1);
		bTransparentMode = (bTransparentMode != mode) ? mode : TransparentMode_None;
		SetWindowTransparentMode(hwnd, bTransparentMode == TransparentMode_Always, iOpacityLevel);
	} break;

	case IDM_VIEW_SCROLLPASTLASTLINE_NO:
	case IDM_VIEW_SCROLLPASTLASTLINE_ONE:
	case IDM_VIEW_SCROLLPASTLASTLINE_HALF:
	case IDM_VIEW_SCROLLPASTLASTLINE_THIRD:
	case IDM_VIEW_SCROLLPASTLASTLINE_QUARTER:
		iEndAtLastLine = LOWORD(wParam) - IDM_VIEW_SCROLLPASTLASTLINE_ONE;
		SciCall_SetEndAtLastLine(iEndAtLastLine);
		break;

	case IDM_SET_RENDER_TECH_GDI:
	case IDM_SET_RENDER_TECH_D2D:
	case IDM_SET_RENDER_TECH_D2DRETAIN:
	case IDM_SET_RENDER_TECH_D2DDC:
	case IDM_SET_RENDER_TECH_D3D: {
		const int back = iRenderingTechnology;
		iRenderingTechnology = LOWORD(wParam) - IDM_SET_RENDER_TECH_GDI;
		SciCall_SetTechnology(iRenderingTechnology);
		iRenderingTechnology = SciCall_GetTechnology();
		iBidirectional = SciCall_GetBidirectional();
		if (back != iRenderingTechnology) {
			UpdateLineNumberWidth();
			UpdateBookmarkMarginWidth();
			UpdateFoldMarginWidth();
		}
	}
	break;

	case IDM_SET_RTL_LAYOUT_EDIT:
		bEditLayoutRTL = !bEditLayoutRTL;
		if (bEditLayoutRTL && iRenderingTechnology != SC_TECHNOLOGY_DEFAULT) {
			SendWMCommand(hwnd, IDM_SET_RENDER_TECH_GDI);
		}
		SetWindowLayoutRTL(hwndEdit, bEditLayoutRTL);
		InvalidateStyleRedraw();
		break;

	case IDM_SET_RTL_LAYOUT_OTHER:
		bWindowLayoutRTL = !bWindowLayoutRTL;
		break;

	case IDM_SET_BIDIRECTIONAL_NONE:
	case IDM_SET_BIDIRECTIONAL_L2R:
	case IDM_SET_BIDIRECTIONAL_R2L:
		SciCall_SetBidirectional(LOWORD(wParam) - IDM_SET_BIDIRECTIONAL_NONE);
		iBidirectional = SciCall_GetBidirectional();
		break;

	case IDM_SET_USE_INLINE_IME:
		bUseInlineIME = bUseInlineIME? SC_IME_WINDOWED : SC_IME_INLINE;
		SciCall_SetIMEInteraction(bUseInlineIME);
		break;

	case IDM_VIEW_FONTQUALITY_DEFAULT:
	case IDM_VIEW_FONTQUALITY_NONE:
	case IDM_VIEW_FONTQUALITY_STANDARD:
	case IDM_VIEW_FONTQUALITY_CLEARTYPE:
		iFontQuality = LOWORD(wParam) - IDM_VIEW_FONTQUALITY_DEFAULT;
		SciCall_SetFontQuality(iFontQuality);
		break;

	case IDM_VIEW_CARET_STYLE_BLOCK_OVR:
		bBlockCaretForOVRMode = !bBlockCaretForOVRMode;
		Style_UpdateCaret();
		break;

	case IDM_VIEW_CARET_STYLE_BLOCK:
	case IDM_VIEW_CARET_STYLE_WIDTH1:
	case IDM_VIEW_CARET_STYLE_WIDTH2:
	case IDM_VIEW_CARET_STYLE_WIDTH3:
		iCaretStyle = static_cast<CaretStyle>(LOWORD(wParam) - IDM_VIEW_CARET_STYLE_BLOCK);
		Style_UpdateCaret();
		break;

	case IDM_VIEW_CARET_STYLE_NOBLINK:
		iCaretBlinkPeriod = (iCaretBlinkPeriod == 0)? -1 : 0;
		Style_UpdateCaret();
		break;

	case IDM_VIEW_CARET_STYLE_SELECTION:
		bBlockCaretOutSelection = !bBlockCaretOutSelection;
		Style_UpdateCaret();
		break;

	case IDM_VIEW_SHOWFILENAMEONLY:
	case IDM_VIEW_SHOWFILENAMEFIRST:
	case IDM_VIEW_SHOWFULLPATH:
		iPathNameFormat = static_cast<TitlePathNameFormat>(LOWORD(wParam) - IDM_VIEW_SHOWFILENAMEONLY);
		StrCpyEx(szTitleExcerpt, L"");
		UpdateWindowTitle();
		break;

	case IDM_VIEW_SHOWEXCERPT:
		EditGetExcerpt(szTitleExcerpt, COUNTOF(szTitleExcerpt));
		UpdateWindowTitle();
		break;

	case IDM_VIEW_NOSAVERECENT:
		bSaveRecentFiles = !bSaveRecentFiles;
		break;

	case IDM_VIEW_NOSAVEFINDREPL:
		bSaveFindReplace = !bSaveFindReplace;
		break;

	case IDM_SET_RESTORE_SESSION:
		bRestoreSession = !bRestoreSession;
		break;

	case IDM_VIEW_SAVEBEFORERUNNINGTOOLS:
		bSaveBeforeRunningTools = !bSaveBeforeRunningTools;
		break;

	case IDM_SET_OPEN_FOLDER_MATEPATH:
		bOpenFolderWithMatepath = !bOpenFolderWithMatepath;
		break;

	case IDM_VIEW_CHANGENOTIFY:
		if (ChangeNotifyDlg(hwnd)) {
			InstallFileWatching(false);
		}
		break;

	case IDM_SET_FILE_AUTOSAVE: {
		const DWORD backup = dwAutoSavePeriod;
		if (AutoSaveSettingsDlg(hwnd)) {
			if (iAutoSaveOption & AutoSaveOption_Periodic) {
				AutoSave_Start(backup != dwAutoSavePeriod);
			} else {
				AutoSave_Stop(FALSE);
			}
		}
	} break;

	case IDM_VIEW_NOESCFUNC:
	case IDM_VIEW_ESCMINIMIZE:
	case IDM_VIEW_ESCEXIT:
		iEscFunction = static_cast<EscFunction>(LOWORD(wParam) - IDM_VIEW_NOESCFUNC);
		break;

	case IDM_VIEW_SAVESETTINGS:
		bSaveSettings = !bSaveSettings;
		break;

	case IDM_VIEW_SAVESETTINGSNOW:
		SaveSettingsNow(false, false);
		break;

	case IDM_HELP_ABOUT:
		// EditDumpDocumentStyledText(szCurFile);
		ThemedDialogBox(g_hInstance, MAKEINTRESOURCE(IDD_ABOUT), hwnd, AboutDlgProc);
		break;

	case IDM_HELP_CHECK_UPDATE:
		if (CheckForUpdatesDlg(hwnd)) {
			DestroyWindow(hwnd);
		}
		break;

	case IDM_CMDLINE_HELP:
		DisplayCmdLineHelp(hwnd);
		break;

	case IDM_HELP_PROJECT_HOME:
	case IDM_HELP_LATEST_RELEASE:
	case IDM_HELP_LATEST_BUILD:
	case IDM_HELP_REPORT_ISSUE:
	case IDM_HELP_FEATURE_REQUEST:
	case IDM_HELP_ONLINE_WIKI:
		OpenHelpLink(hwnd, LOWORD(wParam));
		break;

	case IDM_VIEW_TOGGLE_FULLSCREEN:
		bInFullScreenMode = !bInFullScreenMode;
		ToggleFullScreenMode();
		break;

	case IDM_VIEW_FULLSCREEN_ON_START:
	case IDM_VIEW_FULLSCREEN_HIDE_TITLE: {
		const int config = 1 << (LOWORD(wParam) - IDM_VIEW_FULLSCREEN_ON_START);
		if (iFullScreenMode & config) {
			iFullScreenMode &= ~config;
		} else {
			iFullScreenMode |= config;
		}
		if (config != FullScreenMode_OnStartup && bInFullScreenMode) {
			ToggleFullScreenMode();
		}
	} break;

	case CMD_ESCAPE:
		if (SciCall_AutoCActive()) {
			SciCall_AutoCCancel();
		} else if (SciCall_CallTipActive()) {
			SciCall_CallTipCancel();
		} else if (bInFullScreenMode) {
			bInFullScreenMode = false;
			ToggleFullScreenMode();
		} else if (iEscFunction == EscFunction_Minimize) {
			SendMessage(hwnd, WM_SYSCOMMAND, SC_MINIMIZE, 0);
		} else if (iEscFunction == EscFunction_Exit) {
			ExitApplication(hwnd);
		}
		break;

	case CMD_SHIFTESC:
		ExitApplication(hwnd);
		break;

	// Newline with toggled auto indent setting
	case CMD_CTRLENTER:
		autoCompletionConfig.bIndentText = !autoCompletionConfig.bIndentText;
		SciCall_NewLine();
		autoCompletionConfig.bIndentText = !autoCompletionConfig.bIndentText;
		break;

	case CMD_CTRLBACK: {
		const Sci_Position iPos = SciCall_GetCurrentPos();
		const Sci_Position iAnchor = SciCall_GetAnchor();

		if (iPos != iAnchor) {
			SciCall_SetSel(iPos, iPos);
		} else {
			const Sci_Line iLine = SciCall_LineFromPosition(iPos);
			const Sci_Position iStartPos = SciCall_PositionFromLine(iLine);
			const Sci_Position iIndentPos = SciCall_GetLineIndentPosition(iLine);
			if (iPos == iStartPos) {
				SciCall_DeleteBack();
			} else if (iPos <= iIndentPos) {
				SciCall_DelLineLeft();
			} else {
				SciCall_DelWordLeft();
			}
		}
	}
	break;

	case CMD_CTRLDEL: {
		const Sci_Position iPos = SciCall_GetCurrentPos();
		const Sci_Position iAnchor = SciCall_GetAnchor();

		if (iPos != iAnchor) {
			SciCall_SetSel(iPos, iPos);
		} else {
			const Sci_Line iLine = SciCall_LineFromPosition(iPos);
			const Sci_Position iStartPos = SciCall_PositionFromLine(iLine);
			const Sci_Position iEndPos = SciCall_GetLineEndPosition(iLine);
			if (iStartPos != iEndPos) {
				SciCall_DelWordRight();
			} else {
				SciCall_LineDelete();
			}
		}
	}
	break;

	case CMD_TAB_COMPLETION:
		HandleTabCompletion();
		break;

	case CMD_CTRLTAB:
		SciCall_SetTabIndents(false);
		SciCall_SetUseTabs(true);
		SciCall_Tab();
		SciCall_SetUseTabs(!fvCurFile.bTabsAsSpaces);
		SciCall_SetTabIndents(fvCurFile.bTabIndents);
		break;

	case CMD_RECODEDEFAULT:
		if (StrNotEmpty(szCurFile)) {
			iSrcEncoding = iDefaultEncoding;
			if (iSrcEncoding < CPI_UTF7) {
				constexpr UINT mask = (CPI_DEFAULT << 4*CPI_DEFAULT)
					| (CPI_OEM << 4*CPI_OEM)
					| (CPI_UNICODE << 4*CPI_UNICODEBOM)
					| (CPI_UNICODEBE << 4*CPI_UNICODEBEBOM)
					| (CPI_UNICODE << 4*CPI_UNICODE)
					| (CPI_UNICODEBE << 4*CPI_UNICODEBE)
					| (CPI_UTF8 << 4*CPI_UTF8)
					| (CPI_UTF8 << 4*CPI_UTF8SIGN);
				iSrcEncoding = (mask >> (4*iSrcEncoding)) & 15;
			}
			FileLoad(FileLoadFlag_Reload, szCurFile);
		}
		break;

	case CMD_RELOADANSI:
	case CMD_RELOADOEM:
	case CMD_RELOADUTF8:
		if (StrNotEmpty(szCurFile)) {
			iSrcEncoding = LOWORD(wParam) - CMD_RELOADANSI;
			if (iSrcEncoding > CPI_OEM) {
				iSrcEncoding = CPI_UTF8;
			}
			FileLoad(FileLoadFlag_Reload, szCurFile);
		}
		break;

	case CMD_RELOADNOFILEVARS:
		if (StrNotEmpty(szCurFile)) {
			const bool _fNoFileVariables = fNoFileVariables;
			const bool _bNoEncodingTags = bNoEncodingTags;
			fNoFileVariables = false;
			bNoEncodingTags = false;
			FileLoad(FileLoadFlag_Reload, szCurFile);
			fNoFileVariables = _fNoFileVariables;
			bNoEncodingTags = _bNoEncodingTags;
		}
		break;

#if defined(_WIN64)
	case IDM_FILE_LARGE_FILE_MODE_RELOAD:
		if (StrNotEmpty(szCurFile)) {
			bLargeFileMode = true;
			iSrcEncoding = iCurrentEncoding;
			FileLoad(FileLoadFlag_Reload, szCurFile);
			bLargeFileMode = (SciCall_GetDocumentOptions() & SC_DOCUMENTOPTION_TEXT_LARGE) != 0;
		}
		if (!bLargeFileMode) {
			EditConvertToLargeMode();
		}
		break;
	case IDM_FILE_LARGE_FILE_MODE:
		EditConvertToLargeMode();
		break;
#endif

#if NP2_ENABLE_APP_LOCALIZATION_DLL
	case IDM_LANG_USER_DEFAULT:
	case IDM_LANG_ENGLISH_US:
	case IDM_LANG_CHINESE_SIMPLIFIED:
	case IDM_LANG_CHINESE_TRADITIONAL:
	case IDM_LANG_JAPANESE:
	case IDM_LANG_GERMAN:
	case IDM_LANG_ITALIAN:
	case IDM_LANG_KOREAN:
	case IDM_LANG_PORTUGUESE_BRAZIL:
	case IDM_LANG_FRENCH_FRANCE:
	case IDM_LANG_RUSSIAN:
	case IDM_LANG_POLISH:
	case IDM_LANG_SLOVENIAN:
		SetUILanguage(LOWORD(wParam));
		break;
#endif

	case CMD_TIMESTAMPS:
		EditUpdateTimestampMatchTemplate();
		break;

	case CMD_OPEN_PATH_OR_LINK:
		EditOpenSelection(OpenSelectionType_None);
		break;
	case CMD_OPEN_CONTAINING_FOLDER:
		EditOpenSelection(OpenSelectionType_ContainingFolder);
		break;
	case CMD_CALCULATE_EXPR:
	case CMD_EVALUATE_JS_EXPR:
		EditCalculateExpr(LOWORD(wParam));
		break;

	case CMD_ONLINE_SEARCH_GOOGLE:
	case CMD_ONLINE_SEARCH_BING:
	case CMD_ONLINE_SEARCH_WIKI:
	case CMD_CUSTOM_ACTION1:
	case CMD_CUSTOM_ACTION2:
		EditSelectionAction(LOWORD(wParam));
		break;

	case CMD_FINDNEXTSEL:
	case CMD_FINDPREVSEL:
	case IDM_EDIT_SAVEFIND:
		EditSaveSelectionAsFindText(efrData, LOWORD(wParam), true);
		break;

	case CMD_INCLINELIMIT:
	case CMD_DECLINELIMIT:
		if (!bMarkLongLines) {
			SendWMCommand(hwnd, IDM_VIEW_LONGLINEMARKER);
		} else {
			if (LOWORD(wParam) == CMD_INCLINELIMIT) {
				iLongLinesLimitG++;
			} else {
				iLongLinesLimitG--;
			}
			fvCurFile.iLongLinesLimit = iLongLinesLimitG = clamp(iLongLinesLimitG, 0, NP2_LONG_LINE_LIMIT);
			SciCall_SetEdgeColumn(fvCurFile.iLongLinesLimit);
		}
		break;

	case CMD_ENCLOSE_TRIPLE_SQ:
		EditEncloseSelection(L"'''", L"'''");
		break;
	case CMD_ENCLOSE_TRIPLE_DQ:
		EditEncloseSelection(L"\"\"\"", L"\"\"\"");
		break;
	case CMD_ENCLOSE_TRIPLE_BT:
		EditEncloseSelection(L"```", L"```");
		break;

	case CMD_INCREASENUM:
	case CMD_DECREASENUM:
		EditModifyNumber(LOWORD(wParam) == CMD_INCREASENUM);
		break;

	case CMD_JUMP2SELSTART:
	case CMD_JUMP2SELEND:
		if (!SciCall_IsRectangularSelection()) {
			const Sci_Position iAnchorPos = SciCall_GetAnchor();
			const Sci_Position iCursorPos = SciCall_GetCurrentPos();
			if ((LOWORD(wParam) == CMD_JUMP2SELSTART && iCursorPos > iAnchorPos) || (LOWORD(wParam) != CMD_JUMP2SELSTART && iCursorPos < iAnchorPos)) {
				const int mode = SciCall_GetSelectionMode();
				SciCall_SetSel(iCursorPos, iAnchorPos);
				SciCall_SetSelectionMode(mode);
				SciCall_ChooseCaretX();
			}
		}
		break;

	case CMD_COPYWINPOS: {
		WINDOWPLACEMENT wndpl;
		wndpl.length = sizeof(WINDOWPLACEMENT);
		GetWindowPlacement(hwnd, &wndpl);

		const int x = wndpl.rcNormalPosition.left;
		const int y = wndpl.rcNormalPosition.top;
		const int cx = wndpl.rcNormalPosition.right - wndpl.rcNormalPosition.left;
		const int cy = wndpl.rcNormalPosition.bottom - wndpl.rcNormalPosition.top;
		const BOOL maximized = IsZoomed(hwnd) || (wndpl.flags & WPF_RESTORETOMAXIMIZED);

		WCHAR wszWinPos[64];
		wsprintf(wszWinPos, L"/pos %i,%i,%i,%i,%i", x, y, cx, cy, maximized);

		SetClipData(hwnd, wszWinPos);
		UpdateToolbar();
	}
	break;

	case CMD_DEFAULTWINPOS:
		SnapToDefaultPos(hwnd);
		break;

	case CMD_OPENINIFILE:
		SaveAllSettings(false);
		FileLoad(FileLoadFlag_Default, szIniFile);
		break;

	case IDM_SET_SYSTEM_INTEGRATION:
		SystemIntegrationDlg(hwnd);
		break;

	case IDM_FILE_ASSOCIATIONS:
		FileAssocDlg(hwnd);
		break;

	default: {
		if (LOWORD(wParam) >= IDM_LEXER_TEXTFILE && LOWORD(wParam) < IDM_LEXER_LEXER_COUNT) {
			Style_SetLexerByLangIndex(LOWORD(wParam));
			// switching to or away from Markdown moves the preview pane with it
			PanelsFollowDocument();
			break;
		}

		const UINT index = LOWORD(wParam) - IDM_RECENT_HISTORY_START;
		if (index < MRU_MAXITEMS) {
			LPCWSTR path = mruFile.pszItems[index];
			if (path) {
				if (!PathIsFile(path)) {
					if (IDYES == MsgBoxWarn(MB_YESNO, IDS_ERR_MRUDLG)) {
						mruFile.DeleteFileFromStore(path, index);
					}
				} else {
					FileLoad(FileLoadFlag_Default, path);
				}
			}
		}
	} break;
	}

	return 0;
}

//=============================================================================
//
// MsgNotify() - Handles WM_NOTIFY
//
//
LRESULT MsgNotify(HWND hwnd, WPARAM wParam, LPARAM lParam) {
	UNREFERENCED_PARAMETER(wParam);

	LPNMHDR pnmh = AsPointer<LPNMHDR>(lParam);
	const SCNotification * const scn = AsPointer<SCNotification *>(lParam);

	switch (pnmh->idFrom) {
	case IDC_SIDEBAR:
		if (pnmh->code == NM_DBLCLK
			|| (pnmh->code == LVN_KEYDOWN && AsPointer<const NMLVKEYDOWN *>(lParam)->wVKey == VK_RETURN)) {
			SidebarOpenSelected();
			return TRUE;
		}
		break;

	case IDC_TABS:
		switch (pnmh->code) {
		case TCN_SELCHANGE:
			TabSwitchTo(TabCtrl_GetCurSel(hwndTab));
			return TRUE;
		}
		break;

	case IDC_EDIT:
		switch (pnmh->code) {
		case SCN_UPDATEUI: {
			const unsigned updated = scn->updated;
			if (updated & SC_UPDATE_V_SCROLL) {
				// scroll the pane along with the editor
				PreviewSyncScroll();
			}
			if (updated & ~(SC_UPDATE_V_SCROLL | SC_UPDATE_H_SCROLL)) {
				UpdateToolbar();
				if (updated & SC_UPDATE_LINE_COUNT) {
					UpdateLineNumberWidth();
				}

				if (updated & SC_UPDATE_SELECTION) {
					const int overType = scn->listType;
					cachedStatusItem.updateMask |= (1 << StatusItem_Character) | (1 << StatusItem_Column)
						| (1 << StatusItem_Selection) | (1 << StatusItem_SelectedLine);
					if (overType != cachedStatusItem.overType) {
						cachedStatusItem.updateMask |= (1 << StatusItem_OvrMode);
						cachedStatusItem.overType = overType;
						cachedStatusItem.pszOvrMode = overType ? L"OVR" : L"INS";
					}

					// mark occurrences of text currently selected
					if (editMarkAll.ignoreSelectionUpdate) {
						editMarkAll.ignoreSelectionUpdate = false;
					} else if (bMarkOccurrences & MarkOccurrences_Enable) {
						if (SciCall_IsSelectionEmpty()) {
							if (editMarkAll.matchCount) {
								editMarkAll.Clear();
							}
						} else {
							editMarkAll.MarkAll((updated & SC_UPDATE_TEXT), bMarkOccurrences);
						}
					}
				} else if (updated & SC_UPDATE_TEXT) {
					// cachedStatusItem.updateMask is already set in SCN_MODIFIED.
					if (editMarkAll.matchCount) {
						editMarkAll.MarkAll(TRUE, bMarkOccurrences);
					}
				}
				if (cachedStatusItem.updateMask) {
					UpdateStatusbar();
				}

				// Brace Match
				if (bMatchBraces) {
					Sci_Position iPos = SciCall_GetCurrentPos();
					int ch = SciCall_GetCharAt(iPos);
					if (IsBraceMatchChar(ch)) {
						const Sci_Position iBrace2 = SciCall_BraceMatch(iPos);
						if (iBrace2 >= 0) {
							const Sci_Position col1 = SciCall_GetColumn(iPos);
							const Sci_Position col2 = SciCall_GetColumn(iBrace2);
							SciCall_BraceHighlight(iPos, iBrace2);
							SciCall_SetHighlightGuide(min(col1, col2));
						} else {
							SciCall_BraceBadLight(iPos);
							SciCall_SetHighlightGuide(0);
						}
					} else { // Try one before
						iPos = SciCall_PositionBefore(iPos);
						ch = SciCall_GetCharAt(iPos);
						if (IsBraceMatchChar(ch)) {
							const Sci_Position iBrace2 = SciCall_BraceMatch(iPos);
							if (iBrace2 >= 0) {
								const Sci_Position col1 = SciCall_GetColumn(iPos);
								const Sci_Position col2 = SciCall_GetColumn(iBrace2);
								SciCall_BraceHighlight(iPos, iBrace2);
								SciCall_SetHighlightGuide(min(col1, col2));
							} else {
								SciCall_BraceBadLight(iPos);
								SciCall_SetHighlightGuide(0);
							}
						} else {
							SciCall_BraceHighlight(INVALID_POSITION, INVALID_POSITION);
							SciCall_SetHighlightGuide(0);
						}
					}
				}
			}
		} break;

		case SCN_CHARADDED: {
			// fix cursor flash on typing when "Hide pointer while typing" is enabled
			// this prevents WM_SETCURSOR & WM_MOUSEMOVE send to Scintilla window
			DisableDelayedStatusBarRedraw();
			// ignore tentative input character and multiple selection, see Editor::InsertCharacter()
			if (scn->listType) {
				return 0;
			}
			const int ch = scn->ch;
			if (ch < 0x80) {
				// Auto indent
				if (ch == '\r' || ch == '\n') {
					// in CRLF mode handle LF only...
					if (autoCompletionConfig.bIndentText && ((SC_EOL_CRLF == iCurrentEOLMode && ch != '\n') || SC_EOL_CRLF != iCurrentEOLMode)) {
						EditAutoIndent();
					}
					return 0;
				}
				// Auto close tags
				if (ch == '>') {
					if (autoCompletionConfig.iCompleteOption & (AutoCompletionOption_CloseTags | AutoCompletionOption_CompleteWord)) {
						EditAutoCloseXMLTag();
					}
					return 0;
				}
				// Auto close braces/quotes, see GenerateAutoInsertMask() in tools/GenerateTable.py
				uint32_t index = ch - '\"';
				if (index == '{' - '\"' || (index < 63 && (UINT64_C(0x4200000004000461) & (UINT64_C(1) << index)))) {
					index = (index + (index >> 4)) & 15;
					index = (UINT64_C(0x102370000500064) >> (4*index)) & 15;
					if (autoCompletionConfig.fAutoInsertMask & (1U << index)) {
						EditAutoCloseBraceQuote(ch, static_cast<AutoInsertCharacter>(index));
					}
					return 0;
				}
			}

			// auto complete word
			if ((autoCompletionConfig.iCompleteOption & AutoCompletionOption_CompleteWord) == 0
				// ignore IME input
				|| (scn->characterSource != SC_CHARACTERSOURCE_DIRECT_INPUT && (ch >= 0x80 || (autoCompletionConfig.iCompleteOption & AutoCompletionOption_EnglishIMEModeOnly) != 0))
				|| !IsAutoCompletionWordCharacter(ch)
			) {
				return 0;
			}

			const int iCondition = SciCall_AutoCActive() ? AutoCompleteCondition_OnCharAdded : AutoCompleteCondition_Normal;
			EditCompleteWord(iCondition, false);
		}
		break;

		case SCN_AUTOCSELECTION:
		case SCN_USERLISTSELECTION: {
			if ((scn->listCompletionMethod == SC_AC_NEWLINE && !(autoCompletionConfig.fAutoCompleteFillUpMask & AutoCompleteFillUpMask_Enter))
			|| (scn->listCompletionMethod == SC_AC_TAB && !(autoCompletionConfig.fAutoCompleteFillUpMask & AutoCompleteFillUpMask_Tab))) {
				SciCall_AutoCCancel();
				if (scn->listCompletionMethod == SC_AC_NEWLINE) {
					SciCall_NewLine();
				} else {
					HandleTabCompletion();
				}
				return 0;
			}

			LPCSTR text = scn->text;
			// function/array/template/generic
			LPSTR braces = const_cast<LPSTR>(strpbrk(text, "([{<"));
			const Sci_Position iCurPos = SciCall_GetCurrentPos();
			Sci_Position offset;
			bool closeBrace = false;
			if (braces != nullptr) {
				Sci_Position iPos = iCurPos;
				int ch = SciCall_GetCharAt(iPos);
				while (ch == ' ' || ch == '\t') {
					++iPos;
					ch = SciCall_GetCharAt(iPos);
				}

				offset = braces - text + 1;
				const char brace = *braces;
				if (brace == ch) {
					*braces = L'\0'; // delete open and close braces
					offset += iPos - iCurPos;
				} else {
					const int chNext = (brace == '(') ? ')' : brace + 2;
					if (ch == chNext) {
						if (SciCall_BraceMatchNext(iPos, SciCall_PositionBefore(iCurPos)) < 0) {
							braces[1] = L'\0'; // delete close brace
						}
					} else {
						closeBrace = brace != '<' && braces[1] == chNext;
					}
				}
			} else {
				offset = strlen(text);
			}

			const Sci_Position iNewPos = scn->position + offset;
			SciCall_BeginUndoAction();
			SciCall_SetSel(scn->position, iCurPos);
			SciCall_ReplaceSel(text);
			SciCall_SetSel(iNewPos, iNewPos);
			if (closeBrace && EditIsOpenBraceMatched(iNewPos - 1, iNewPos + 1)) {
				SciCall_Clear(); // delete close brace
			}
			SciCall_EndUndoAction();
			SciCall_AutoCCancel();
			if (scn->listCompletionMethod == SC_AC_TAB && autoCompletionConfig.bLaTeXInputMethod) {
				SciCall_TabCompletion(TAB_COMPLETION_LATEX);
			}
		}
		break;

		case SCN_AUTOCCHARDELETED:
			EditCompleteWord(AutoCompleteCondition_OnCharDeleted, false);
			break;

		case SCN_AUTOCCOMPLETED:
		case SCN_AUTOCCANCELLED:
			autoCompletionConfig.iPreviousItemCount = 0;
			break;

		case SCN_DWELLSTART:
			EditShowCallTip(scn->position);
			break;

		//case SCN_DWELLEND:
		//	break;

		case SCN_CALLTIPCLICK:
			EditClickCallTip(hwnd);
			break;

		case SCN_MODIFIED:
			// we only watch SC_MOD_INSERTTEXT | SC_MOD_DELETETEXT
			++dwCurrentDocReversion;
			UpdateStatusBarCacheLineColumn();
			AutoSave_Start(false);
			if (hwndPreview != nullptr && bPreviewVisible) {
				// rendering reads the editor document, so it must not run inside this
				// notification; a short timer keeps small documents (the usual Markdown
				// note) feeling live while large ones still get a coarser debounce
				const Sci_Position cchDoc = SciCall_GetLength();
				SetTimer(hwndMain, ID_PREVIEWTIMER, (cchDoc < 256*1024) ? 30 : 250, nullptr);
			}
			break;

		case SCN_ZOOM:
			MsgNotifyZoom();
			break;

		case SCN_SAVEPOINTREACHED:
			bDocumentModified = false;
			iOriginalEncoding = iCurrentEncoding;
			UpdateDocumentModificationStatus();
			break;

		case SCN_MARGINCLICK:
			switch (scn->margin) {
#if 0
			case MarginNumber_CodeFolding:
				FoldClickAt(scn->position, scn->modifiers);
				break;
#endif
			case MarginNumber_Bookmark:
				if (bShowBookmarkMargin) {
					EditToggleBookmarkAt(scn->position);
				}
				break;
			}
			break;

		case SCN_KEY:
			// Also see the corresponding patch??? in scintilla\src\Editor.cxx
			if (bShowCodeFolding) {
				FoldAltArrow(scn->ch, scn->modifiers);
			}
			break;

		case SCN_SAVEPOINTLEFT:
			bDocumentModified = true;
			UpdateDocumentModificationStatus();
			break;

		case SCN_CODEPAGECHANGED:
			EditOnCodePageChanged(scn->oldCodePage, bShowUnicodeControlCharacter, efrData);
			break;

		case SCN_HOTSPOTCLICK:
		case SCN_INDICATORCLICK:
			if ((scn->modifiers & SCMOD_CTRL)) {
				// disable multiple selection to avoid two carets after Ctrl + click
				SciCall_SetMultipleSelection(false);
				SciCall_SetSel(scn->position, scn->position);
				EditOpenSelection(OpenSelectionType_None);
				const Sci_Position iAnchorPos = SciCall_GetAnchor();
				const Sci_Position iCurrentPos = SciCall_GetCurrentPos();
				PostMessage(hwnd, APPM_POST_HOTSPOTCLICK, iAnchorPos, iCurrentPos);
			}
			break;

#if 0
		case SCN_NEEDSHOWN: {
			const Sci_Line lineStart = SciCall_LineFromPosition(scn->position);
			const Sci_Line lineEnd = SciCall_LineFromPosition(scn->position + scn->length);
			//printf("SCN_NEEDSHOWN %zd %zd\n", lineStart, lineEnd);
			FoldExpandRange(lineStart, lineEnd);
		} break;
#endif
		}
		break;

	case IDC_TOOLBAR:
		switch (pnmh->code) {
		case TBN_BEGINADJUST:
			DialogHook_Start(DialogRefData_CustomizeToolbar);
			break;
		case TBN_ENDADJUST:
			DialogHook_Stop();
			UpdateToolbar();
			// a customized button set can be wider or narrower: re-wrap the toolbar
			SendWMSize(hwnd);
			break;

		case TBN_QUERYDELETE:
		case TBN_QUERYINSERT:
			return TRUE;

		case TBN_GETBUTTONINFO: {
			LPTBNOTIFY lpTbNotify = AsPointer<LPTBNOTIFY>(lParam);
			if (static_cast<UINT>(lpTbNotify->iItem) < COUNTOF(tbbMainWnd)) {
				WCHAR tch[128];
				GetString(tbbMainWnd[lpTbNotify->iItem].idCommand, tch, COUNTOF(tch));
				lstrcpyn(lpTbNotify->pszText, tch, lpTbNotify->cchText);
				memcpy(&lpTbNotify->tbButton, &tbbMainWnd[lpTbNotify->iItem], sizeof(TBBUTTON));
				return TRUE;
			}
		}
		return FALSE;

		case TBN_RESET:
			Toolbar_SetButtons(hwndToolbar, DefaultToolbarButtons, tbbMainWnd, COUNTOF(tbbMainWnd));
			return FALSE;

		case TBN_DROPDOWN: {
			LPTBNOTIFY lpTbNotify = AsPointer<LPTBNOTIFY>(lParam);
			HMENU hmenu = nullptr;
			HMENU subMenu = nullptr;
			if (lpTbNotify->iItem == IDT_FILE_OPEN) {
				static_assert(IDM_RECENT_HISTORY_START + MRU_MAXITEMS == IDM_RECENT_HISTORY_END);
				if (bSaveRecentFiles && !mruFile.Loaded()) {
					mruFile.Load();
				}
				if (mruFile.iSize <= 0) {
					return TBDDRET_TREATPRESSED;
				}
				hmenu = subMenu = CreatePopupMenu();
				bitmapCache.StartUse();
				MENUITEMINFO mii;
				mii.cbSize = sizeof(MENUITEMINFO);
				mii.fMask = MIIM_ID | MIIM_STRING | MIIM_BITMAP;
				const int count = min(mruFile.iSize, MRU_MAXITEMS);
				for (int i = 0; i < count; i++) {
					LPCWSTR path = mruFile.pszItems[i];
					HBITMAP hbmp = bitmapCache.Get(path);
					mii.wID = i + IDM_RECENT_HISTORY_START;
					mii.dwTypeData = const_cast<LPWSTR>(path);
					mii.hbmpItem = hbmp;
					InsertMenuItem(subMenu, i, TRUE, &mii);
				}
			} else {
				hmenu = LoadMenu(g_hInstance, MAKEINTRESOURCE(IDR_POPUPMENU));
				subMenu = GetSubMenu(hmenu, IDP_POPUP_SUBMENU_FOLD);
			}
			TPMPARAMS tpm;
			tpm.cbSize = sizeof(TPMPARAMS);
			SendMessage(hwndToolbar, TB_GETRECT, lpTbNotify->iItem, AsInteger<LPARAM>(&tpm.rcExclude));
			MapWindowPoints(hwndToolbar, HWND_DESKTOP, reinterpret_cast<LPPOINT>(&tpm.rcExclude), 2);
			TrackPopupMenuEx(subMenu,
							TPM_LEFTALIGN | TPM_LEFTBUTTON | TPM_VERTICAL,
							tpm.rcExclude.left, tpm.rcExclude.bottom, hwnd, &tpm);
			DestroyMenu(hmenu);
		}
		return FALSE;

		case NM_CUSTOMDRAW:
			return DarkMode_ToolbarCustomDraw(lParam);
		}
		break;

	case IDC_STATUSBAR:
		switch (pnmh->code) {
		case NM_CLICK: {
			LPNMMOUSE pnmm = AsPointer<LPNMMOUSE>(lParam);
			switch (pnmm->dwItemSpec) {
			case StatusItem_EolMode:
				EditEnsureConsistentLineEndings();
				return TRUE;

			case StatusItem_Zoom:
				ZoomLevelDlg(hwnd, true);
				return TRUE;

			default:
				return FALSE;
			}
		}

		case NM_DBLCLK: {
			LPNMMOUSE pnmm = AsPointer<LPNMMOUSE>(lParam);
			switch (pnmm->dwItemSpec) {
			case StatusItem_Line:
				EditLineNumDlg(hwnd);
				return TRUE;

			case StatusItem_Find:
				SendWMCommand(hwnd, IDM_EDIT_FIND);
				return TRUE;

			case StatusItem_Encoding:
				SendWMCommand(hwnd, IDM_ENCODING_SELECT);
				return TRUE;

			case StatusItem_EolMode: {
				constexpr UINT mask = (SC_EOL_LF << 2*SC_EOL_CRLF) | (SC_EOL_CR << 2*SC_EOL_LF) | (SC_EOL_CRLF << 2*SC_EOL_CR);
				const int iNewEOLMode = (mask >> (iCurrentEOLMode << 1)) & 3;
				ConvertLineEndings(iNewEOLMode);
				return TRUE;
			}

			case StatusItem_Lexer:
				SendWMCommand(hwnd, (pLexCurrent->iLexer == SCLEX_CSV) ? IDM_LEXER_CSV : IDM_VIEW_SCHEME);
				return TRUE;

			case StatusItem_OvrMode:
				SciCall_EditToggleOvertype();
				return TRUE;

			default:
				return FALSE;
			}
		}
		break;

		}
		break;

	default:
		switch (pnmh->code) {
		case TTN_NEEDTEXT: {
			LPTOOLTIPTEXT pTTT = AsPointer<LPTOOLTIPTEXT>(lParam);
			if (pTTT->uFlags & TTF_IDISHWND) {
				//nop;
			} else {
				WCHAR tch[128];
				GetString(static_cast<UINT>(pnmh->idFrom), tch, COUNTOF(tch));
				lstrcpyn(pTTT->szText, tch, COUNTOF(pTTT->szText));
			}
		}
		break;

		}
		break;
	}

	return 0;
}

static void GetWindowPositionSectionName(HMONITOR hMonitor, WCHAR (&sectionName)[96]) noexcept {
	MONITORINFO mi;
	mi.cbSize = sizeof(mi);
	GetMonitorInfo(hMonitor, &mi);

	const int cxScreen = mi.rcMonitor.right - mi.rcMonitor.left;
	const int cyScreen = mi.rcMonitor.bottom - mi.rcMonitor.top;

	wsprintf(sectionName, L"%s %ix%i", INI_SECTION_NAME_WINDOW_POSITION, cxScreen, cyScreen);
}

//=============================================================================
//
// LoadSettings()
//
//
void LoadSettings() noexcept {
	IniSectionParser section;
	constexpr DWORD cchIniSection = MAX_INI_SECTION_SIZE_SETTINGS;
	WCHAR * const pIniSectionBuf= section.Init(128, cchIniSection);

	LoadIniSection(INI_SECTION_NAME_SETTINGS, pIniSectionBuf, cchIniSection);
	section.Parse(pIniSectionBuf);
	bSaveSettings = section.GetBool(L"SaveSettings", true);

	// TODO: sort loading order by item frequency to reduce UnsafeGetValue() calls
	LPCWSTR strValue = section.GetValue(L"OpenWithDir");
	if (StrIsEmpty(strValue)) {
		LPWSTR pszPath = nullptr;
		if (S_OK == SHGetKnownFolderPath(FOLDERID_Desktop, KF_FLAG_DEFAULT, nullptr, &pszPath)) {
			lstrcpy(tchOpenWithDir, pszPath);
			CoTaskMemFree(pszPath);
		}
	} else {
		PathAbsoluteFromApp(strValue, tchOpenWithDir);
	}

	strValue = section.GetValue(L"Favorites");
	if (StrIsEmpty(strValue)) {
		LPWSTR pszPath = nullptr;
		if (S_OK == SHGetKnownFolderPath(FOLDERID_Documents, KF_FLAG_DEFAULT, nullptr, &pszPath)) {
			lstrcpy(tchFavoritesDir, pszPath);
			CoTaskMemFree(pszPath);
		}
	} else {
		PathAbsoluteFromApp(strValue, tchFavoritesDir);
	}

	int iValue = section.GetInt(L"PathNameFormat", TitlePathNameFormat_NameFirst);
	iPathNameFormat = clamp(static_cast<TitlePathNameFormat>(iValue), TitlePathNameFormat_NameOnly, TitlePathNameFormat_FullPath);

	POINT pt;
	pt.x = section.GetInt(L"WindowPosX", 0);
	pt.y = section.GetInt(L"WindowPosY", 0);

	// sidebar width is stored in 96 dpi units so it survives monitor changes
	iValue = section.GetInt(L"SidebarWidth", 220);
	if (iValue >= SidebarMinWidth96 && iValue <= SidebarMaxWidth96) {
		iSidebarWidth96 = iValue;
	}
	iValue = section.GetInt(L"PreviewWidth", 460);
	if (iValue >= PreviewMinWidth96 && iValue <= PreviewMaxWidth96) {
		iPreviewWidth96 = iValue;
	}
	// the docked panes come back with the window, the handles exist by then
	bSidebarVisibleInit = section.GetBool(L"SidebarVisible", false);
	bPreviewVisibleInit = section.GetBool(L"PreviewVisible", false);
	// preview only stays a view mode of the running window: opening a session in it
	// hid the editor and spread the preview over the whole window, which is not a
	// state anybody wants to be greeted with on the next start
	bPreviewOnlyInit = false;
	bVimModeInit = section.GetBool(L"VimMode", false);

	iValue = section.GetInt(L"SaveRecentFiles", MRU_MAXITEMS << 1);
	bSaveRecentFiles = iValue & true;
	iMaxRecentFiles = max(iValue >> 1, MRU_MAXITEMS);
	bSaveFindReplace = section.GetBool(L"SaveFindReplace", false);
	// startup behaviour: the last session comes back by default, unsaved tabs included
	bRestoreSession = section.GetBool(L"RestoreSession", true);
	bRememberCaretPos = section.GetBool(L"RememberCaretPosition", true);
	bTabBarDoubleClickNew = section.GetBool(L"TabBarDoubleClickNewTab", true);
	iValue = section.GetInt(L"FindReplaceOption", FindReplaceOption_Default);
	iFindReplaceOption = iValue & 15;
	efrData.option = iValue >> 4;
	// The search flags (match case, whole word, regexp ...) and the search
	// options (backslash transform, wildcard) are settings, not search text:
	// always restore them, otherwise every checkbox in the Find and Replace
	// dialogs is cleared on the next start. SaveFindReplace still guards the
	// find/replace history text itself.
	iValue = section.GetInt(L"FindReplaceFlag", SCFIND_NONE);
	efrData.fuFlags = iValue & 1023;
	efrData.option |= iValue >> 10;
	bFindReplaceAllTabs = section.GetBool(L"FindReplaceAllTabs", false);

	fWordWrapG = section.GetBool(L"WordWrap", true);
	iValue = section.GetInt(L"WordWrapMode", SC_WRAP_AUTO);
	iWordWrapMode = clamp(iValue, SC_WRAP_WORD, SC_WRAP_AUTO);

	iValue = section.GetInt(L"WordWrapIndent", EditWrapIndent_DefaultValue);
	iWordWrapIndent = clamp<int>(iValue, EditWrapIndent_None, EditWrapIndent_MaxValue);

	iValue = section.GetInt(L"WordWrapSymbols", EditWrapSymbol_DefaultValue);
	iValue = clamp<int>(iValue, 0, EditWrapSymbol_MaxValue);
	iWordWrapSymbols = clamp<int>(iValue % 10, EditWrapSymbolBefore_None, EditWrapSymbolBefore_MaxValue) + (iValue / 10) * 10;

	bShowWordWrapSymbols = section.GetBool(L"ShowWordWrapSymbols", false);
	bWordWrapSelectSubLine = section.GetBool(L"WordWrapSelectSubLine", false);
	bShowUnicodeControlCharacter = section.GetBool(L"ShowUnicodeControlCharacter", false);

	bMatchBraces = section.GetBool(L"MatchBraces", true);
	bHighlightCurrentBlock = section.GetBool(L"HighlightCurrentBlock", true);
	iValue = section.GetInt(L"HighlightCurrentLine", 10 + LineHighlightMode_OutlineFrame);
	bHighlightCurrentSubLine = (iValue >= 10);
	iHighlightCurrentLine = clamp(static_cast<LineHighlightMode>(iValue % 10), LineHighlightMode_None, LineHighlightMode_OutlineFrame);
	bShowIndentGuides = section.GetBool(L"ShowIndentGuides", false);

	autoCompletionConfig.bIndentText = section.GetBool(L"AutoIndent", true);
	autoCompletionConfig.iCompleteOption = section.GetInt(L"AutoCompleteOption", AutoCompletionOption_Default);
	iValue = section.GetInt(L"AutoCompleteScope", AutoCompleteScope_Default);
	autoCompletionConfig.fCompleteScope = iValue & 15;
	autoCompletionConfig.fScanWordScope = iValue >> 4;
	iValue = section.GetInt(L"AutoCScanWordsTimeout", AUTOC_SCAN_WORDS_DEFAULT_TIMEOUT);
	autoCompletionConfig.dwScanWordsTimeout = max(iValue, AUTOC_SCAN_WORDS_MIN_TIMEOUT);
	autoCompletionConfig.bIgnoreCase = section.GetBool(L"AutoCIgnoreCase", false);
	autoCompletionConfig.bLaTeXInputMethod = section.GetBool(L"LaTeXInputMethod", false);
	iValue = section.GetInt(L"AutoCVisibleItemCount", 16);
	autoCompletionConfig.iVisibleItemCount = max(iValue, MIN_AUTO_COMPLETION_VISIBLE_ITEM_COUNT);
	iValue = section.GetInt(L"AutoCMinWordLength", 1);
	autoCompletionConfig.iMinWordLength = max(iValue, MIN_AUTO_COMPLETION_WORD_LENGTH);
	iValue = section.GetInt(L"AutoCMinNumberLength", 3);
	autoCompletionConfig.iMinNumberLength = max(iValue, MIN_AUTO_COMPLETION_NUMBER_LENGTH);
	autoCompletionConfig.fAutoCompleteFillUpMask = section.GetInt(L"AutoCFillUpMask", AutoCompleteFillUpMask_Default);
	autoCompletionConfig.fAutoInsertMask = section.GetInt(L"AutoInsertMask", AutoInsertMask_Default);
	iValue = section.GetInt(L"AsmLineCommentChar", AsmLineCommentChar_Semicolon);
	autoCompletionConfig.iAsmLineCommentChar = clamp<int>(iValue, AsmLineCommentChar_Semicolon, AsmLineCommentChar_At);
	strValue = section.GetValue(L"AutoCFillUpPunctuation");
	if (StrIsEmpty(strValue)) {
		lstrcpy(autoCompletionConfig.wszAutoCompleteFillUp, AUTO_COMPLETION_FILLUP_DEFAULT);
	} else {
		lstrcpyn(autoCompletionConfig.wszAutoCompleteFillUp, strValue, COUNTOF(autoCompletionConfig.wszAutoCompleteFillUp));
	}
	EditCompleteUpdateConfig();

	iSelectOption = section.GetInt(L"SelectOption", SelectOption_Default);
	iLineSelectionMode = section.GetInt(L"LineSelection", LineSelectionMode_VisualStudio);

	iValue = section.GetInt(L"TabWidth", TAB_WIDTH_4);
	tabSettings.globalTabWidth = clamp(iValue, TAB_WIDTH_MIN, TAB_WIDTH_MAX);
	iValue = section.GetInt(L"IndentWidth", INDENT_WIDTH_4);
	tabSettings.globalIndentWidth = clamp(iValue, INDENT_WIDTH_MIN, INDENT_WIDTH_MAX);
	tabSettings.globalTabsAsSpaces = section.GetBool(L"TabsAsSpaces", false);
	tabSettings.bTabIndents = section.GetBool(L"TabIndents", true);
	tabSettings.bBackspaceUnindents = static_cast<uint8_t>(section.GetInt(L"BackspaceUnindents", 2));
	tabSettings.bDetectIndentation = section.GetBool(L"DetectIndentation", true);
	// for toolbar state
	fvCurFile.bTabsAsSpaces = tabSettings.globalTabsAsSpaces;
	fvCurFile.fWordWrap = fWordWrapG;

	bMarkLongLines = section.GetBool(L"MarkLongLines", false);
	iValue = section.GetInt(L"LongLinesLimit", 80);
	iLongLinesLimitG = clamp(iValue, 0, NP2_LONG_LINE_LIMIT);
	iValue = section.GetInt(L"LongLineMode", EDGE_LINE);
	iLongLineMode = clamp(iValue, EDGE_LINE, EDGE_BACKGROUND);

	iValue = section.GetInt(L"ZoomLevel", 100);
	iZoomLevel = clamp(iValue, SC_MIN_ZOOM_LEVEL, SC_MAX_ZOOM_LEVEL);

	bShowBookmarkMargin = section.GetBool(L"ShowBookmarkMargin", false);
	bShowLineNumbers = section.GetBool(L"ShowLineNumbers", true);
	bShowCodeFolding = section.GetBool(L"ShowCodeFolding", true);
	iChangeHistoryMarker = section.GetInt(L"ChangeHistoryMarker", SC_CHANGE_HISTORY_DISABLED);
	bMarkOccurrences = section.GetInt(L"MarkOccurrences", MarkOccurrences_Enable);

	bViewWhiteSpace = section.GetBool(L"ViewWhiteSpace", false);
	bViewEOLs = section.GetBool(L"ViewEOLs", false);
	callTipInfo.showCallTip = static_cast<ShowCallTip>(section.GetInt(L"ShowCallTip", ShowCallTip_None));

	iValue = section.GetInt(L"DefaultEncoding", -1);
	iDefaultEncoding = Encoding_MapIniSetting(true, iValue);
	bSkipUnicodeDetection = section.GetBool(L"SkipUnicodeDetection", true);
	bLoadANSIasUTF8 = section.GetBool(L"LoadANSIasUTF8", true);
	bLoadASCIIasUTF8 = section.GetBool(L"LoadASCIIasUTF8", true);
	bLoadNFOasOEM = section.GetBool(L"LoadNFOasOEM", true);
	bNoEncodingTags = section.GetBool(L"NoEncodingTags", false);

	iValue = section.GetInt(L"DefaultEOLMode", 0);
	iDefaultEOLMode = clamp(iValue, SC_EOL_CRLF, SC_EOL_LF);

	bWarnLineEndings = section.GetBool(L"WarnLineEndings", true);
	bFixLineEndings = section.GetBool(L"FixLineEndings", false);
	bAutoStripBlanks = section.GetBool(L"FixTrailingBlanks", false);

	iValue = section.GetInt(L"PrintHeader", PrintHeaderOption_FilenameAndDate);
	iPrintHeader = clamp(static_cast<PrintHeaderOption>(iValue), PrintHeaderOption_FilenameAndDateTime, PrintHeaderOption_LeaveBlank);

	iValue = section.GetInt(L"PrintFooter", PrintFooterOption_PageNumber);
	iPrintFooter = clamp(static_cast<PrintFooterOption>(iValue), PrintFooterOption_PageNumber, PrintFooterOption_LeaveBlank);

	iValue = section.GetInt(L"PrintColorMode", SC_PRINT_COLOURONWHITE);
	iPrintColor = clamp(iValue, SC_PRINT_NORMAL, SC_PRINT_SCREENCOLOURS);

	iValue = section.GetInt(L"PrintZoom", 100);
	iPrintZoom = clamp(iValue, SC_MIN_ZOOM_LEVEL, SC_MAX_ZOOM_LEVEL);

	iValue = section.GetInt(L"PrintMarginLeft", -1);
	pageSetupMargin.left = max(iValue, -1);

	iValue = section.GetInt(L"PrintMarginTop", -1);
	pageSetupMargin.top = max(iValue, -1);

	iValue = section.GetInt(L"PrintMarginRight", -1);
	pageSetupMargin.right = max(iValue, -1);

	iValue = section.GetInt(L"PrintMarginBottom", -1);
	pageSetupMargin.bottom = max(iValue, -1);

	bSaveBeforeRunningTools = section.GetBool(L"SaveBeforeRunningTools", false);
	bOpenFolderWithMatepath = section.GetBool(L"OpenFolderWithMatepath", true);

	iValue = section.GetInt(L"FileWatchingMode", FileWatchingMode_AutoReload);
	iFileWatchingMode = clamp(static_cast<FileWatchingMode>(iValue), FileWatchingMode_None, FileWatchingMode_AutoReload);
	iFileWatchingOption = section.GetInt(L"FileWatchingOption", FileWatchingOption_None);
	bResetFileWatching = section.GetBool(L"ResetFileWatching", false);

	iAutoSaveOption = section.GetInt(L"AutoSaveOption", AutoSaveOption_Default);
	dwAutoSavePeriod = section.GetInt(L"AutoSavePeriod", AutoSaveDefaultPeriod);

	iValue = section.GetInt(L"EscFunction", EscFunction_None);
	iEscFunction = clamp(static_cast<EscFunction>(iValue), EscFunction_None, EscFunction_Exit);

	bAlwaysOnTop = section.GetBool(L"AlwaysOnTop", false);
	bMinimizeToTray = section.GetBool(L"MinimizeToTray", false);
	bTransparentMode = static_cast<TransparentMode>(section.GetInt(L"TransparentMode", TransparentMode_None));
	iValue = section.GetInt(L"EndAtLastLine", 1);
	iEndAtLastLine = clamp(iValue, 0, 4);
	bEditLayoutRTL = section.GetBool(L"EditLayoutRTL", false);
	bWindowLayoutRTL = section.GetBool(L"WindowLayoutRTL", false);

	iValue = section.GetInt(L"RenderingTechnology", SC_TECHNOLOGY_DEFAULT);
	iValue = clamp(iValue, SC_TECHNOLOGY_DEFAULT, SC_TECHNOLOGY_DIRECT_WRITE_1);
	iRenderingTechnology = bEditLayoutRTL ? SC_TECHNOLOGY_DEFAULT : iValue;

	iValue = section.GetInt(L"Bidirectional", SC_BIDIRECTIONAL_DISABLED);
	iBidirectional = clamp(iValue, SC_BIDIRECTIONAL_DISABLED, SC_BIDIRECTIONAL_R2L);

	iValue = section.GetInt(L"FontQuality", SC_EFF_QUALITY_DEFAULT);
	iFontQuality = clamp(iValue, SC_EFF_QUALITY_DEFAULT, SC_EFF_QUALITY_LCD_OPTIMIZED);

	iValue = section.GetInt(L"CaretStyle", CaretStyle_LineWidth1);
	bBlockCaretOutSelection = (iValue >= 100);
	iValue %= 100;
	bBlockCaretForOVRMode = (iValue >= 10);
	iCaretStyle = clamp(static_cast<CaretStyle>(iValue % 10), CaretStyle_Block, CaretStyle_LineWidth3);
	iCaretBlinkPeriod = section.GetInt(L"CaretBlinkPeriod", -1);
	bUseInlineIME = section.GetBool(L"UseInlineIME", false);

	strValue = section.GetValue(L"ToolbarButtons");
	if (StrIsEmpty(strValue)) {
		memcpy(tchToolbarButtons, DefaultToolbarButtons, sizeof(DefaultToolbarButtons));
	} else {
		lstrcpyn(tchToolbarButtons, strValue, COUNTOF(tchToolbarButtons));
	}

	bShowMenu = section.GetBool(L"ShowMenu", true);
	bShowToolbar = section.GetBool(L"ShowToolbar", true);
	iAutoScaleToolbar = section.GetInt(L"AutoScaleToolbar", USER_DEFAULT_SCREEN_DPI);
	bShowStatusbar = section.GetBool(L"ShowStatusbar", true);

	iValue = section.GetInt(L"FullScreenMode", FullScreenMode_Default);
	iFullScreenMode = iValue;
	bInFullScreenMode = iValue & FullScreenMode_OnStartup;

	// window position section
	{
		WCHAR sectionName[96];
		HMONITOR hMonitor = MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST);
		GetWindowPositionSectionName(hMonitor, sectionName);
		LoadIniSection(sectionName, pIniSectionBuf, cchIniSection);
		section.Parse(pIniSectionBuf);

		// ignore window position if /p was specified
		if (!flagPosParam) {
			wi.x	= section.GetInt(L"WindowPosX", CW_USEDEFAULT);
			wi.y	= section.GetInt(L"WindowPosY", CW_USEDEFAULT);
			wi.cx	= section.GetInt(L"WindowSizeX", CW_USEDEFAULT);
			wi.cy	= section.GetInt(L"WindowSizeY", CW_USEDEFAULT);
			wi.max	= section.GetBool(L"WindowMaximized", false);
		}

		auto &record = positionRecord;
		record.cxRunDlg = section.GetInt(L"RunDlgSizeX", 0);
		record.cxEncodingDlg = section.GetInt(L"EncodingDlgSizeX", 0);
		record.cyEncodingDlg = section.GetInt(L"EncodingDlgSizeY", 0);

		record.cxFileMRUDlg = section.GetInt(L"FileMRUDlgSizeX", 0);
		record.cyFileMRUDlg = section.GetInt(L"FileMRUDlgSizeY", 0);
		record.cxOpenWithDlg = section.GetInt(L"OpenWithDlgSizeX", 0);
		record.cyOpenWithDlg = section.GetInt(L"OpenWithDlgSizeY", 0);
		record.cxFavoritesDlg = section.GetInt(L"FavoritesDlgSizeX", 0);
		record.cyFavoritesDlg = section.GetInt(L"FavoritesDlgSizeY", 0);
		record.cxAddFavoritesDlg = section.GetInt(L"AddFavoritesDlgSizeX", 0);

		record.cxModifyLinesDlg = section.GetInt(L"ModifyLinesDlgSizeX", 0);
		record.cyModifyLinesDlg = section.GetInt(L"ModifyLinesDlgSizeY", 0);
		record.cxEncloseSelectionDlg = section.GetInt(L"EncloseSelectionDlgSizeX", 0);
		record.cyEncloseSelectionDlg = section.GetInt(L"EncloseSelectionDlgSizeY", 0);
		record.cxInsertTagDlg = section.GetInt(L"InsertTagDlgSizeX", 0);
		record.cyInsertTagDlg = section.GetInt(L"InsertTagDlgSizeY", 0);

		record.xFindReplaceDlg = section.GetInt(L"FindReplaceDlgPosX", 0);
		record.yFindReplaceDlg = section.GetInt(L"FindReplaceDlgPosY", 0);
		record.cxFindReplaceDlg = section.GetInt(L"FindReplaceDlgSizeX", 0);

		record.cxStyleSelectDlg = section.GetInt(L"StyleSelectDlgSizeX", 0);
		record.cyStyleSelectDlg = section.GetInt(L"StyleSelectDlgSizeY", 0);
		record.cxStyleCustomizeDlg = section.GetInt(L"StyleCustomizeDlgSizeX", 0);
		record.cyStyleCustomizeDlg = section.GetInt(L"StyleCustomizeDlgSizeY", 0);
	}

	section.Free();

	// Scintilla Styles
	Style_Load();
}

void SaveSettingsNow(bool bOnlySaveStyle, bool bQuiet) noexcept {
	bool bCreateFailure = false;
	{
		LPCWSTR section = bOnlySaveStyle ? INI_SECTION_NAME_STYLES : INI_SECTION_NAME_SETTINGS;
		if (WritePrivateProfileString(section, L"WriteTest", L"ok", szIniFile)) {
			BeginWaitCursor();
			StatusSetTextID(hwndStatus, STATUS_HELP, IDS_SAVINGSETTINGS);
			StatusSetSimple(hwndStatus, TRUE);
			InvalidateRect(hwndStatus, nullptr, TRUE);
			UpdateWindow(hwndStatus);
			if (CreateIniFile(szIniFile)) {
				if (bOnlySaveStyle) {
					Style_Save();
				} else {
					SaveSettings(true);
				}
			} else {
				bCreateFailure = true;
			}
			StatusSetSimple(hwndStatus, FALSE);
			EndWaitCursor();
			if (!bCreateFailure && !bQuiet) {
				MsgBoxInfo(MB_OK, IDS_SAVEDSETTINGS);
			}
		} else {
			dwLastIOError = GetLastError();
			MsgBoxLastError(MB_OK, IDS_WRITEINI_FAIL);
		}
	}
	if (bCreateFailure) {
		MsgBoxLastError(MB_OK, IDS_CREATEINI_FAIL);
	}
}

//=============================================================================
//
// SaveSettings()
//
//
void SaveSettings(bool bSaveSettingsNow) noexcept {
	if (!CreateIniFile(szIniFile)) {
		return;
	}

	if (!bSaveSettings && !bSaveSettingsNow) {
		IniSetBoolEx(INI_SECTION_NAME_SETTINGS, L"SaveSettings", bSaveSettings, true);
		return;
	}

	WCHAR wchTmp[MAX_PATH];
	WCHAR *pIniSectionBuf = static_cast<WCHAR *>(NP2HeapAlloc(sizeof(WCHAR) * MAX_INI_SECTION_SIZE_SETTINGS));
	if (!bStickyWindowPosition) {
		SaveWindowPosition(pIniSectionBuf);
		memset(pIniSectionBuf, 0, 2*sizeof(WCHAR));
	}

	IniSectionBuilder section = { pIniSectionBuf };
	section.SetBoolEx(L"SaveSettings", bSaveSettings, true);

	PathRelativeToApp(tchOpenWithDir, wchTmp, FILE_ATTRIBUTE_DIRECTORY, flagPortableMyDocs);
	section.SetString(L"OpenWithDir", wchTmp);
	PathRelativeToApp(tchFavoritesDir, wchTmp, FILE_ATTRIBUTE_DIRECTORY, flagPortableMyDocs);
	section.SetString(L"Favorites", wchTmp);
	section.SetIntEx(L"PathNameFormat", static_cast<int>(iPathNameFormat), TitlePathNameFormat_NameFirst);
	if (!bStickyWindowPosition) {
		section.SetInt(L"WindowPosX", wi.x);
		section.SetInt(L"WindowPosY", wi.y);
	}

	int iValue = (iMaxRecentFiles << 1) | static_cast<int>(bSaveRecentFiles);
	section.SetIntEx(L"SaveRecentFiles", iValue, MRU_MAXITEMS << 1);
	section.SetBoolEx(L"SaveFindReplace", bSaveFindReplace, false);
	section.SetBoolEx(L"RestoreSession", bRestoreSession, true);
	section.SetBoolEx(L"RememberCaretPosition", bRememberCaretPos, true);
	section.SetBoolEx(L"TabBarDoubleClickNewTab", bTabBarDoubleClickNew, true);
	iValue = iFindReplaceOption | ((efrData.option & FindReplaceOption_BehaviorMask) << 4);
	section.SetIntEx(L"FindReplaceOption", iValue, FindReplaceOption_Default);
	// always persisted, see the matching comment in LoadSettings()
	iValue = PackFindFlagOption(efrData.fuFlags, efrData.option, FindReplaceOption_MRUSaveMask);
	section.SetIntEx(L"FindReplaceFlag", iValue, SCFIND_NONE);
	section.SetBoolEx(L"FindReplaceAllTabs", bFindReplaceAllTabs, false);

	section.SetBoolEx(L"WordWrap", fWordWrapG, true);
	section.SetIntEx(L"WordWrapMode", iWordWrapMode, SC_WRAP_AUTO);
	section.SetIntEx(L"WordWrapIndent", iWordWrapIndent, EditWrapIndent_None);
	section.SetIntEx(L"WordWrapSymbols", iWordWrapSymbols, EditWrapSymbol_DefaultValue);
	section.SetBoolEx(L"ShowWordWrapSymbols", bShowWordWrapSymbols, false);
	section.SetBoolEx(L"WordWrapSelectSubLine", bWordWrapSelectSubLine, false);
	section.SetBoolEx(L"ShowUnicodeControlCharacter", bShowUnicodeControlCharacter, false);
	section.SetBoolEx(L"MatchBraces", bMatchBraces, true);
	section.SetBoolEx(L"HighlightCurrentBlock", bHighlightCurrentBlock, true);
	iValue = static_cast<int>(iHighlightCurrentLine) + (static_cast<int>(bHighlightCurrentSubLine)*10);
	section.SetIntEx(L"HighlightCurrentLine", iValue, 10 + LineHighlightMode_OutlineFrame);
	section.SetBoolEx(L"ShowIndentGuides", bShowIndentGuides, false);

	section.SetBoolEx(L"AutoIndent", autoCompletionConfig.bIndentText, true);
	section.SetIntEx(L"AutoCompleteOption", autoCompletionConfig.iCompleteOption, AutoCompletionOption_Default);
	iValue = autoCompletionConfig.fCompleteScope | (autoCompletionConfig.fScanWordScope << 4);
	section.SetIntEx(L"AutoCompleteScope", iValue, AutoCompleteScope_Default);
	section.SetIntEx(L"AutoCScanWordsTimeout", autoCompletionConfig.dwScanWordsTimeout, AUTOC_SCAN_WORDS_DEFAULT_TIMEOUT);
	section.SetBoolEx(L"AutoCIgnoreCase", autoCompletionConfig.bIgnoreCase, false);
	section.SetBoolEx(L"LaTeXInputMethod", autoCompletionConfig.bLaTeXInputMethod, false);
	section.SetIntEx(L"AutoCVisibleItemCount", autoCompletionConfig.iVisibleItemCount, 16);
	section.SetIntEx(L"AutoCMinWordLength", autoCompletionConfig.iMinWordLength, 1);
	section.SetIntEx(L"AutoCMinNumberLength", autoCompletionConfig.iMinNumberLength, 3);
	section.SetIntEx(L"AutoCFillUpMask", autoCompletionConfig.fAutoCompleteFillUpMask, AutoCompleteFillUpMask_Default);
	section.SetIntEx(L"AutoInsertMask", autoCompletionConfig.fAutoInsertMask, AutoInsertMask_Default);
	section.SetIntEx(L"AsmLineCommentChar", autoCompletionConfig.iAsmLineCommentChar, AsmLineCommentChar_Semicolon);
	section.SetStringEx(L"AutoCFillUpPunctuation", autoCompletionConfig.wszAutoCompleteFillUp, AUTO_COMPLETION_FILLUP_DEFAULT);
	section.SetIntEx(L"SelectOption", iSelectOption, SelectOption_Default);
	section.SetIntEx(L"LineSelection", iLineSelectionMode, LineSelectionMode_VisualStudio);
	section.SetIntEx(L"TabWidth", tabSettings.globalTabWidth, TAB_WIDTH_4);
	section.SetIntEx(L"IndentWidth", tabSettings.globalIndentWidth, INDENT_WIDTH_4);
	section.SetBoolEx(L"TabsAsSpaces", tabSettings.globalTabsAsSpaces, false);
	section.SetBoolEx(L"TabIndents", tabSettings.bTabIndents, true);
	section.SetIntEx(L"BackspaceUnindents", tabSettings.bBackspaceUnindents, 2);
	section.SetBoolEx(L"DetectIndentation", tabSettings.bDetectIndentation, true);
	section.SetBoolEx(L"MarkLongLines", bMarkLongLines, false);
	section.SetIntEx(L"LongLinesLimit", iLongLinesLimitG, 80);
	section.SetIntEx(L"LongLineMode", iLongLineMode, EDGE_LINE);
	section.SetIntEx(L"ZoomLevel", iZoomLevel, 100);
	section.SetBoolEx(L"ShowBookmarkMargin", bShowBookmarkMargin, false);
	section.SetBoolEx(L"ShowLineNumbers", bShowLineNumbers, true);
	section.SetBoolEx(L"ShowCodeFolding", bShowCodeFolding, true);
	section.SetIntEx(L"ChangeHistoryMarker", iChangeHistoryMarker, SC_CHANGE_HISTORY_DISABLED);
	section.SetIntEx(L"MarkOccurrences", bMarkOccurrences, MarkOccurrences_Enable);
	section.SetBoolEx(L"ViewWhiteSpace", bViewWhiteSpace, false);
	section.SetBoolEx(L"ViewEOLs", bViewEOLs, false);
	section.SetIntEx(L"ShowCallTip", static_cast<int>(callTipInfo.showCallTip), ShowCallTip_None);

	if (iDefaultEncoding != CPI_GLOBAL_DEFAULT) {
		iValue = Encoding_MapIniSetting(false, iDefaultEncoding);
		section.SetInt(L"DefaultEncoding", iValue);
	}
	section.SetBoolEx(L"SkipUnicodeDetection", bSkipUnicodeDetection, true);
	section.SetBoolEx(L"LoadANSIasUTF8", bLoadANSIasUTF8, true);
	section.SetBoolEx(L"LoadASCIIasUTF8", bLoadASCIIasUTF8, true);
	section.SetBoolEx(L"LoadNFOasOEM", bLoadNFOasOEM, true);
	section.SetBoolEx(L"NoEncodingTags", bNoEncodingTags, false);

	section.SetIntEx(L"DefaultEOLMode", iDefaultEOLMode, 0);
	section.SetBoolEx(L"WarnLineEndings", bWarnLineEndings, true);
	section.SetBoolEx(L"FixLineEndings", bFixLineEndings, false);
	section.SetBoolEx(L"FixTrailingBlanks", bAutoStripBlanks, false);

	section.SetIntEx(L"PrintHeader", static_cast<int>(iPrintHeader), PrintHeaderOption_FilenameAndDate);
	section.SetIntEx(L"PrintFooter", static_cast<int>(iPrintFooter), PrintFooterOption_PageNumber);
	section.SetIntEx(L"PrintColorMode", iPrintColor, SC_PRINT_COLOURONWHITE);
	section.SetIntEx(L"PrintZoom", iPrintZoom, 100);
	section.SetIntEx(L"PrintMarginLeft", pageSetupMargin.left, -1);
	section.SetIntEx(L"PrintMarginTop", pageSetupMargin.top, -1);
	section.SetIntEx(L"PrintMarginRight", pageSetupMargin.right, -1);
	section.SetIntEx(L"PrintMarginBottom", pageSetupMargin.bottom, -1);

	section.SetBoolEx(L"SaveBeforeRunningTools", bSaveBeforeRunningTools, false);
	section.SetBoolEx(L"OpenFolderWithMatepath", bOpenFolderWithMatepath, true);

	section.SetIntEx(L"FileWatchingMode", iFileWatchingMode, FileWatchingMode_AutoReload);
	section.SetIntEx(L"FileWatchingOption", iFileWatchingOption, FileWatchingOption_None);
	section.SetBoolEx(L"ResetFileWatching", bResetFileWatching, false);
	section.SetIntEx(L"AutoSaveOption", iAutoSaveOption, AutoSaveOption_Default);
	section.SetIntEx(L"AutoSavePeriod", dwAutoSavePeriod, AutoSaveDefaultPeriod);
	section.SetIntEx(L"SidebarWidth", iSidebarWidth96, 220);
	section.SetIntEx(L"PreviewWidth", iPreviewWidth96, 460);
	section.SetBoolEx(L"SidebarVisible", bSidebarVisible, false);
	section.SetBoolEx(L"PreviewVisible", bPreviewVisible, false);
	section.SetBoolEx(L"VimMode", VimIsEnabled(), false);

	section.SetIntEx(L"EscFunction", static_cast<int>(iEscFunction), EscFunction_None);
	section.SetBoolEx(L"AlwaysOnTop", bAlwaysOnTop, false);
	section.SetBoolEx(L"MinimizeToTray", bMinimizeToTray, false);
	section.SetIntEx(L"TransparentMode", static_cast<int>(bTransparentMode), TransparentMode_None);
	section.SetIntEx(L"EndAtLastLine", iEndAtLastLine, 1);
	section.SetBoolEx(L"EditLayoutRTL", bEditLayoutRTL, false);
	section.SetBoolEx(L"WindowLayoutRTL", bWindowLayoutRTL, false);
	section.SetIntEx(L"RenderingTechnology", iRenderingTechnology, SC_TECHNOLOGY_DEFAULT);
	section.SetIntEx(L"Bidirectional", iBidirectional, SC_BIDIRECTIONAL_DISABLED);
	section.SetIntEx(L"FontQuality", iFontQuality, SC_EFF_QUALITY_DEFAULT);
	iValue = static_cast<int>(iCaretStyle) + static_cast<int>(bBlockCaretForOVRMode)*10 + static_cast<int>(bBlockCaretOutSelection)*100;
	section.SetIntEx(L"CaretStyle", iValue, CaretStyle_LineWidth1);
	section.SetIntEx(L"CaretBlinkPeriod", iCaretBlinkPeriod, -1);
	section.SetBoolEx(L"UseInlineIME", bUseInlineIME, false);
	Toolbar_GetButtons(hwndToolbar, TOOLBAR_COMMAND_BASE, tchToolbarButtons, COUNTOF(tchToolbarButtons));
	section.SetStringEx(L"ToolbarButtons", tchToolbarButtons, DefaultToolbarButtons);
	section.SetBoolEx(L"ShowMenu", bShowMenu, true);
	section.SetBoolEx(L"ShowToolbar", bShowToolbar, true);
	section.SetIntEx(L"AutoScaleToolbar", iAutoScaleToolbar, USER_DEFAULT_SCREEN_DPI);
	section.SetBoolEx(L"ShowStatusbar", bShowStatusbar, true);
	section.SetIntEx(L"FullScreenMode", iFullScreenMode, FullScreenMode_Default);

	SaveIniSection(INI_SECTION_NAME_SETTINGS, pIniSectionBuf);
	NP2HeapFree(pIniSectionBuf);
	// Scintilla Styles
	Style_Save();
}

void SaveWindowPosition(WCHAR *pIniSectionBuf) noexcept{
	IniSectionBuilder section = { pIniSectionBuf };

	WCHAR sectionName[96];
	GetWindowPositionSectionName(hCurrentMonitor, sectionName);

	// query window dimensions when window is not minimized
	if (!bInFullScreenMode && !IsIconic(hwndMain)) {
		WINDOWPLACEMENT wndpl;
		wndpl.length = sizeof(WINDOWPLACEMENT);
		GetWindowPlacement(hwndMain, &wndpl);

		wi.x = wndpl.rcNormalPosition.left;
		wi.y = wndpl.rcNormalPosition.top;
		wi.cx = wndpl.rcNormalPosition.right - wndpl.rcNormalPosition.left;
		wi.cy = wndpl.rcNormalPosition.bottom - wndpl.rcNormalPosition.top;
		wi.max = (IsZoomed(hwndMain) || (wndpl.flags & WPF_RESTORETOMAXIMIZED));
	}

	section.SetInt(L"WindowPosX", wi.x);
	section.SetInt(L"WindowPosY", wi.y);
	section.SetInt(L"WindowSizeX", wi.cx);
	section.SetInt(L"WindowSizeY", wi.cy);
	section.SetBoolEx(L"WindowMaximized", wi.max, false);

	const auto &record = positionRecord;
	section.SetIntEx(L"RunDlgSizeX", record.cxRunDlg, 0);
	section.SetIntEx(L"EncodingDlgSizeX", record.cxEncodingDlg, 0);
	section.SetIntEx(L"EncodingDlgSizeY", record.cyEncodingDlg, 0);

	section.SetIntEx(L"FileMRUDlgSizeX", record.cxFileMRUDlg, 0);
	section.SetIntEx(L"FileMRUDlgSizeY", record.cyFileMRUDlg, 0);
	section.SetIntEx(L"OpenWithDlgSizeX", record.cxOpenWithDlg, 0);
	section.SetIntEx(L"OpenWithDlgSizeY", record.cyOpenWithDlg, 0);
	section.SetIntEx(L"FavoritesDlgSizeX", record.cxFavoritesDlg, 0);
	section.SetIntEx(L"FavoritesDlgSizeY", record.cyFavoritesDlg, 0);
	section.SetIntEx(L"AddFavoritesDlgSizeX", record.cxAddFavoritesDlg, 0);

	section.SetIntEx(L"ModifyLinesDlgSizeX", record.cxModifyLinesDlg, 0);
	section.SetIntEx(L"ModifyLinesDlgSizeY", record.cyModifyLinesDlg, 0);
	section.SetIntEx(L"EncloseSelectionDlgSizeX", record.cxEncloseSelectionDlg, 0);
	section.SetIntEx(L"EncloseSelectionDlgSizeY", record.cyEncloseSelectionDlg, 0);
	section.SetIntEx(L"InsertTagDlgSizeX", record.cxInsertTagDlg, 0);
	section.SetIntEx(L"InsertTagDlgSizeY", record.cyInsertTagDlg, 0);

	section.SetIntEx(L"FindReplaceDlgPosX", record.xFindReplaceDlg, 0);
	section.SetIntEx(L"FindReplaceDlgPosY", record.yFindReplaceDlg, 0);
	section.SetIntEx(L"FindReplaceDlgSizeX", record.cxFindReplaceDlg, 0);

	section.SetIntEx(L"StyleSelectDlgSizeX", record.cxStyleSelectDlg, 0);
	section.SetIntEx(L"StyleSelectDlgSizeY", record.cyStyleSelectDlg, 0);
	section.SetIntEx(L"StyleCustomizeDlgSizeX", record.cxStyleCustomizeDlg, 0);
	section.SetIntEx(L"StyleCustomizeDlgSizeY", record.cyStyleCustomizeDlg, 0);

	SaveIniSection(sectionName, pIniSectionBuf);
}

void ClearWindowPositionHistory() noexcept {
	memset(&positionRecord, 0, sizeof(positionRecord));
	IniDeleteAllSection(INI_SECTION_NAME_WINDOW_POSITION);
}

//=============================================================================
//
// ParseCommandLine()
//
//
namespace {

enum CommandParseState {
	CommandParseState_None,
	CommandParseState_Consumed,
	CommandParseState_Argument,
	CommandParseState_Unknown,
};

}

CommandParseState ParseCommandLineEncoding(LPCWSTR opt) noexcept {
	int flag = IDM_ENCODING_UNICODE;
	if (*opt == '-') {
		++opt;
	}
	if (StrStartsWithCase(opt, L"LE")){
		flag = IDM_ENCODING_UNICODE;
		opt += CSTRLEN(L"LE");
		if (*opt == '-') {
			++opt;
		}
	} else if (StrStartsWithCase(opt, L"BE")) {
		flag = IDM_ENCODING_UNICODEREV;
		opt += CSTRLEN(L"BE");
		if (*opt == '-') {
			++opt;
		}
	}
	if (*opt == L'\0' || StrCaseEqual(opt, L"BOM") || StrCaseEqual(opt, L"SIG") || StrCaseEqual(opt, L"SIGNATURE")) {
		flagSetEncoding = flag - IDM_ENCODING_ANSI + 1;
		return CommandParseState_Consumed;
	}
	return CommandParseState_None;
}

CommandParseState ParseCommandLineOption(LPWSTR lp1, LPWSTR lp2) noexcept {
	LPWSTR opt = lp1 + 1;
	// only accept /opt, -opt, --opt
	if (*opt == L'-') {
		++opt;
	}
	if (*opt == L'\0') {
		return CommandParseState_None;
	}

	CommandParseState state = CommandParseState_None;
	const int ch = ToUpperA(*opt);

	if (opt[1] == L'\0') {
		switch (ch) {
		case L'A':
			flagSetEncoding = IDM_ENCODING_ANSI - IDM_ENCODING_ANSI + 1;
			state = CommandParseState_Consumed;
			break;

		case L'B':
			flagPasteBoard = true;
			state = CommandParseState_Consumed;
			break;

		case L'C':
			flagNewFromClipboard = true;
			state = CommandParseState_Consumed;
			break;

		case L'D':
		case L'H':
		case L'X':
			NP2HeapFree(lpSchemeArg);
			lpSchemeArg = nullptr;
			iInitialLexer = (ch == 'D') ? NP2LEX_TEXTFILE : ((ch == 'H') ? NP2LEX_HTML : NP2LEX_XML);
			flagLexerSpecified = true;
			state = CommandParseState_Consumed;
			break;

		case L'E':
			state = CommandParseState_Argument;
			if (ExtractFirstArgument(lp2, lp1, lp2)) {
				HeapStrDupExW(lpEncodingArg, lp1);
				state = CommandParseState_Consumed;
			}
			break;

		case L'G': {
			const wchar_t option = opt[0];
			state = CommandParseState_Argument;
			if (ExtractFirstArgument(lp2, lp1, lp2)) {
#if defined(_WIN64)
				int64_t cord[3]{};
				const UINT itok = ParseCommaList64(lp1, cord, COUNTOF(cord));
#else
				int cord[3]{};
				const UINT itok = ParseCommaList(lp1, cord, COUNTOF(cord));
#endif
				if (itok != 0) {
					state = CommandParseState_Consumed;
					iInitialLine = cord[0];
					iInitialColumn = cord[1];
					if (option & 0x20) { // lower case: character, byte
						flagJumpTo = (TRUE + SC_COLUMN_CHARACTER) + (cord[2] & TRUE);
					} else { // upper case: column
						const unsigned iTabWidth = min(static_cast<unsigned>(cord[2]), static_cast<unsigned>(TAB_WIDTH_MAX));
						flagJumpTo = (TRUE + SC_COLUMN_DEFAULT) | (iTabWidth << 4);
					}
				}
			}
		} break;

		case L'I':
			flagStartAsTrayIcon = true;
			state = CommandParseState_Consumed;
			break;

		case L'L':
			flagChangeNotify = TripleBoolean_True;
			state = CommandParseState_Consumed;
			break;

		case L'N':
			flagReuseWindow = false;
			flagNoReuseWindow = true;
			flagSingleFileInstance = false;
			state = CommandParseState_Consumed;
			break;

		case L'O':
			flagAlwaysOnTop = TripleBoolean_True;
			state = CommandParseState_Consumed;
			break;

		case L'Q':
			flagQuietCreate = true;
			state = CommandParseState_Consumed;
			break;

		case L'R':
			flagReuseWindow = true;
			flagNoReuseWindow = false;
			flagSingleFileInstance = false;
			state = CommandParseState_Consumed;
			break;

		case L'S':
			state = CommandParseState_Argument;
			if (ExtractFirstArgument(lp2, lp1, lp2)) {
				HeapStrDupExW(lpSchemeArg, lp1);
				flagLexerSpecified = true;
				state = CommandParseState_Consumed;
			}
			break;

		case L'T':
			state = CommandParseState_Argument;
			if (ExtractFirstArgument(lp2, lp1, lp2)) {
				lstrcpyn(szTitleExcerpt, lp1, COUNTOF(szTitleExcerpt));
				fKeepTitleExcerpt = true;
				state = CommandParseState_Consumed;
			}
			break;

		case L'U':
			flagRelaunchElevated = RelaunchElevatedFlag_Startup;
			state = CommandParseState_Consumed;
			break;

		case L'W':
			flagSetEncoding = IDM_ENCODING_UNICODE - IDM_ENCODING_ANSI + 1;
			state = CommandParseState_Consumed;
			break;

		case L'Z':
			// skip path for Notepad.exe
			ExtractFirstArgument(lp2, lp1, lp2);
			flagMultiFileArg = TripleBoolean_False;
			notepadAction = NotepadReplacementAction_Default;
			state = CommandParseState_Consumed;
			break;

		case L'?':
			flagDisplayHelp = true;
			state = CommandParseState_Consumed;
			break;

		default:
			state = CommandParseState_Unknown;
			break;
		}
	} else if (opt[2] == L'\0') {
		const int chNext = ToUpperA(opt[1]);
		switch (ch) {
		case L'C':
			if (chNext == L'R') {
				flagSetEOLMode = IDM_LINEENDINGS_CR - IDM_LINEENDINGS_CRLF + 1;
				state = CommandParseState_Consumed;
			}
			break;

		case L'L':
			if (chNext == L'F') {
				flagSetEOLMode = IDM_LINEENDINGS_LF - IDM_LINEENDINGS_CRLF + 1;
				state = CommandParseState_Consumed;
			} else if (chNext == L'0' || chNext == L'-' || chNext == L'O') {
				flagChangeNotify = TripleBoolean_False;
				state = CommandParseState_Consumed;
			}
			break;

		case L'N':
			if (chNext == L'S') {
				flagReuseWindow = false;
				flagNoReuseWindow = true;
				flagSingleFileInstance = true;
				state = CommandParseState_Consumed;
			}
			break;

		case L'O':
			if (chNext == L'0' || chNext == L'-' || chNext == L'O') {
				flagAlwaysOnTop = TripleBoolean_False;
				state = CommandParseState_Consumed;
			}
			break;

		case L'R':
			if (chNext == L'S') {
				flagReuseWindow = true;
				flagNoReuseWindow = false;
				flagSingleFileInstance = true;
				state = CommandParseState_Consumed;
			} else if (chNext == L'O') {
				flagReadOnlyMode = ReadOnlyMode_Current;
				state = CommandParseState_Consumed;
			}
			break;

		default:
			state = CommandParseState_Unknown;
			break;
		}
	} else {
		state = CommandParseState_Unknown;
	}

	if (state != CommandParseState_Unknown) {
		return state;
	}

	state = CommandParseState_None;
	switch (ch) {
	case L'A':
		if (StrCaseEqual(opt, L"ANSI")) {
			flagSetEncoding = IDM_ENCODING_ANSI - IDM_ENCODING_ANSI + 1;
			state = CommandParseState_Consumed;
		} else if (StrStartsWithCase(opt, L"appid=")) {
			// Shell integration
			opt += CSTRLEN(L"appid=");
			lstrcpyn(g_wchAppUserModelID, opt, COUNTOF(g_wchAppUserModelID));
			StrTrim(g_wchAppUserModelID, L"\" ");
			if (StrIsEmpty(g_wchAppUserModelID)) {
				lstrcpy(g_wchAppUserModelID, MY_APPUSERMODELID);
			}
			state = CommandParseState_Consumed;
		}
		break;

	case L'C':
		if (UnsafeUpper(opt[1]) == L'R') {
			opt += 2;
			if (*opt == L'-') {
				++opt;
			}
			if (opt[2] == L'\0' && UnsafeUpper(*opt) == L'L' && UnsafeUpper(opt[1]) == L'F') {
				flagSetEOLMode = IDM_LINEENDINGS_CRLF - IDM_LINEENDINGS_CRLF + 1;
				state = CommandParseState_Consumed;
			}
		}
		break;

	case L'M':
		if (StrCaseEqual(opt, L"MBCS")) {
			flagSetEncoding = IDM_ENCODING_ANSI - IDM_ENCODING_ANSI + 1;
			state = CommandParseState_Consumed;
		} else {
			int flag = MatchTextFlag_None;

			++opt;
			switch (UnsafeUpper(*opt)) {
			case L'R':
				flag |= MatchTextFlag_Regex;
				++opt;
				break;

			case L'B':
				flag |= MatchTextFlag_TransformBS;
				++opt;
				break;
			}

			if (*opt == L'-') {
				flag |= MatchTextFlag_FindUp;
				++opt;
			}
			if (*opt != L'\0') {
				break;
			}

			state = CommandParseState_Argument;
			if (ExtractFirstArgument(lp2, lp1, lp2)) {
				HeapStrDupExW(lpMatchArg, lp1);
				flagMatchText = static_cast<MatchTextFlag>(flag | MatchTextFlag_Default);
				state = CommandParseState_Consumed;
			}
		}
		break;

	case L'P': {
		if (opt[1] == L'\0' || notepadAction == NotepadReplacementAction_Default) {
			notepadAction = NotepadReplacementAction_PrintDefault;
			if (UnsafeUpper(opt[1]) == L'T') {
				// ignore printer name
				notepadAction = NotepadReplacementAction_PrintDialog;
				ExtractFirstArgument(lp2, lp1, lp2);
			}
			state = CommandParseState_Consumed;
			break;
		}

		if (StrStartsWithCase(opt, L"POS")) {
			opt += CSTRLEN(L"POS");
		} else {
			++opt;
		}
		if (*opt == L':') {
			++opt;
		}

		switch (ToUpperA(*opt)) {
		case L'0':
		case L'O':
			if (opt[1] == L'\0') {
				flagPosParam = true;
				flagDefaultPos = DefaultPositionFlag_SystemDefault;
				state = CommandParseState_Consumed;
			}
			break;

		case L'D':
		case L'S':
			if (opt[1] == L'\0' || (opt[2] == L'\0' && UnsafeUpper(opt[1]) == L'L')) {
				flagPosParam = true;
				flagDefaultPos = (opt[1] == L'\0')? DefaultPositionFlag_DefaultRight : DefaultPositionFlag_DefaultLeft;
				state = CommandParseState_Consumed;
			}
			break;

		case L'F':
		case L'L':
		case L'R':
		case L'T':
		case L'B':
		case L'M': {
			LPCWSTR p = opt;
			flagPosParam = true;
			flagDefaultPos = DefaultPositionFlag_None;
			state = CommandParseState_Consumed;
			while (*p && state == CommandParseState_Consumed) {
				switch (UnsafeUpper(*p++)) {
				case L'F':
					flagDefaultPos &= ~(DefaultPositionFlag_AlignLeft | DefaultPositionFlag_AlignRight | DefaultPositionFlag_AlignTop | DefaultPositionFlag_AlignBottom);
					flagDefaultPos |= DefaultPositionFlag_FullArea;
					break;

				case L'L':
					flagDefaultPos &= ~(DefaultPositionFlag_AlignRight | DefaultPositionFlag_FullArea);
					flagDefaultPos |= DefaultPositionFlag_AlignLeft;
					break;

				case L'R':
					flagDefaultPos &= ~(DefaultPositionFlag_AlignLeft | DefaultPositionFlag_FullArea);
					flagDefaultPos |= DefaultPositionFlag_AlignRight;
					break;

				case L'T':
					flagDefaultPos &= ~(DefaultPositionFlag_AlignBottom | DefaultPositionFlag_FullArea);
					flagDefaultPos |= DefaultPositionFlag_AlignTop;
					break;

				case L'B':
					flagDefaultPos &= ~(DefaultPositionFlag_AlignTop | DefaultPositionFlag_FullArea);
					flagDefaultPos |= DefaultPositionFlag_AlignBottom;
					break;

				case L'M':
					if (flagDefaultPos == DefaultPositionFlag_None) {
						flagDefaultPos |= DefaultPositionFlag_FullArea;
					}
					flagDefaultPos |= DefaultPositionFlag_Margin;
					break;

				default:
					state = CommandParseState_None;
					break;
				}
			}
		}
		break;

		default:
			state = CommandParseState_Argument;
			if (ExtractFirstArgument(lp2, lp1, lp2)) {
				int cord[5]{};
				const UINT itok = ParseCommaList(lp1, cord, COUNTOF(cord));
				if (itok >= 4) {
					flagPosParam = true;
					flagDefaultPos = DefaultPositionFlag_None;
					state = CommandParseState_Consumed;
					wi.x = cord[0];
					wi.y = cord[1];
					wi.cx = cord[2];
					wi.cy = cord[3];
					wi.max = cord[4] != 0;
					if (wi.cx < 1) {
						wi.cx = CW_USEDEFAULT;
					}
					if (wi.cy < 1) {
						wi.cy = CW_USEDEFAULT;
					}
					if (itok == 4) {
						wi.max = 0;
					}
				}
			}
			break;
		}
	}
	break;

	case L'S':
		// Shell integration
		if (StrStartsWithCase(opt, L"sysmru=")) {
			opt += CSTRLEN(L"sysmru=");
			if (opt[1] == L'\0') {
				const UINT value = opt[0] - L'0';
				if (value <= TRUE) {
					flagUseSystemMRU = static_cast<TripleBoolean>(value);
					state = CommandParseState_Consumed;
				}
			}
		}
		break;

	case L'U':
		if (StrStartsWithCase(opt, L"UTF")) {
			opt += CSTRLEN(L"UTF");
			if (*opt == '-') {
				++opt;
			}
			if (*opt == L'8') {
				++opt;
				if (*opt == '-') {
					++opt;
				}
				if (*opt == L'\0') {
					flagSetEncoding = IDM_ENCODING_UTF8 - IDM_ENCODING_ANSI + 1;
					state = CommandParseState_Consumed;
				} else if (StrCaseEqual(opt, L"BOM") || StrCaseEqual(opt, L"SIG") || StrCaseEqual(opt, L"SIGNATURE")) {
					flagSetEncoding = IDM_ENCODING_UTF8SIGN - IDM_ENCODING_ANSI + 1;
					state = CommandParseState_Consumed;
				}
			} else if (*opt == L'1' && opt[1] == L'6') {
				opt += 2;
				state = ParseCommandLineEncoding(opt);
			}
		} else if (StrStartsWithCase(opt, L"UNICODE")) {
			opt += CSTRLEN(L"UNICODE");
			state = ParseCommandLineEncoding(opt);
		}
		break;
	}

	return state;
}

void ParseCommandLine() noexcept {
	LPWSTR lpCmdLine = GetCommandLine();
	size_t cmdSize = lstrlen(lpCmdLine);
	if (cmdSize == 0) {
		return;
	}

#if 0
	FILE *fp = fopen("args-dump.txt", "wb");
	fwrite("\xFF\xFE", 1, 2, fp);
	fwrite(lpCmdLine, 1, cmdSize * sizeof(WCHAR), fp);
	fclose(fp);
#endif

	// Good old console can also send args separated by Tabs
	StrTab2Space(lpCmdLine);

	cmdSize = NP2_align_up(cmdSize + 1, MEMORY_ALLOCATION_ALIGNMENT);
	WCHAR * const lp1 = static_cast<LPWSTR>(NP2HeapAlloc(cmdSize * sizeof(WCHAR) * 4));
	WCHAR * const lp2 = lp1 + cmdSize;
	WCHAR * const lp3 = lp2 + cmdSize;

	// Start with 2nd argument
	if (!(ExtractFirstArgument(lpCmdLine, lp1, lp3) && *lp3)) {
		NP2HeapFree(lp1);
		return;
	}

	bool bIsFileArg = false;
	while (ExtractFirstArgument(lp3, lp1, lp2)) {
		// options
		if (!bIsFileArg) {
			CommandParseState state = CommandParseState_None;
			if (lp1[1] == L'\0') {
				switch (*lp1) {
				case L'+':
					flagMultiFileArg = TripleBoolean_True;
					bIsFileArg = true;
					state = CommandParseState_Consumed;
					break;

				case L'-':
					flagMultiFileArg = TripleBoolean_False;
					bIsFileArg = true;
					state = CommandParseState_Consumed;
					break;
				}
			} else if (*lp1 == L'/' || *lp1 == L'-') {
				state = ParseCommandLineOption(lp1, lp2);
			}

			if (state == CommandParseState_Consumed) {
				lstrcpy(lp3, lp2);
				continue;
			}
			if (state == CommandParseState_Argument && flagMultiFileArg == TripleBoolean_True) {
				ExtractFirstArgument(lp3, lp1, lp2);
			}
		}

		// pathname
		{
			if (lpFileArg) {
				NP2HeapFree(lpFileArg);
			}

			lpFileArg = static_cast<LPWSTR>(NP2HeapAlloc(sizeof(WCHAR) * (MAX_PATH + 2))); // changed for ActivatePrevInst() needs
			if (flagMultiFileArg == TripleBoolean_True) {
				// multiple file arguments with quoted spaces
				lstrcpyn(lpFileArg, lp1, MAX_PATH);
			} else {
				lstrcpyn(lpFileArg, lp3, MAX_PATH);
			}

			PathFixBackslashes(lpFileArg);
			StrTrim(lpFileArg, L" \"");

			if (!PathIsRelative(lpFileArg) && !PathIsUNC(lpFileArg) && PathGetDriveNumber(lpFileArg) < 0) {
				WCHAR wchPath[MAX_PATH];
				lstrcpy(wchPath, g_wchWorkingDirectory);
				PathStripToRoot(wchPath);
				PathAppend(wchPath, lpFileArg);
				lstrcpy(lpFileArg, wchPath);
			}

			if (flagMultiFileArg == TripleBoolean_True) {
				cchiFileList = lstrlen(lpCmdLine) - lstrlen(lp3);
				LPWSTR lpFileBuf = lp3 + cmdSize;

				while (cFileList < 32 && ExtractFirstArgument(lp3, lpFileBuf, lp3)) {
					PathQuoteSpaces(lpFileBuf);
					lpFileList[cFileList++] = HeapStrDupW(lpFileBuf);
				}
			}

			break;
		}
	}

	NP2HeapFree(lp1);
}

//=============================================================================
//
// LoadFlags()
//
//
void LoadFlags() noexcept {
	IniSectionParser section;
	constexpr DWORD cchIniSection = MAX_INI_SECTION_SIZE_FLAGS;
	WCHAR * const pIniSectionBuf = section.Init(64, cchIniSection);

	LoadIniSection(INI_SECTION_NAME_FLAGS, pIniSectionBuf, cchIniSection);
	section.Parse(pIniSectionBuf);

#if NP2_ENABLE_APP_LOCALIZATION_DLL
	uiLanguage = static_cast<LANGID>(section.GetInt(L"UILanguage", NP2_DEFAULT_UILANGUAGE));
	ValidateUILangauge();
#endif

	bSingleFileInstance = section.GetBool(L"SingleFileInstance", true);
	bReuseWindow = section.GetBool(L"ReuseWindow", false);
	bOpenInNewTab = section.GetBool(L"OpenInNewTab", true);
	bStickyWindowPosition = section.GetBool(L"StickyWindowPosition", false);

	if (!flagReuseWindow && !flagNoReuseWindow) {
		if (bOpenInNewTab) {
			// a file opened from Explorer or the command line goes into a new
			// tab of the running window; /n still forces a separate window
			flagNoReuseWindow = false;
			flagSingleFileInstance = false;
		} else {
			flagNoReuseWindow = !bReuseWindow;
			flagSingleFileInstance = bSingleFileInstance;
		}
	}
	if (section.GetBool(L"ReadOnlyMode", false)) {
		flagReadOnlyMode |= ReadOnlyMode_AllFile;
	}
	if (flagMultiFileArg == TripleBoolean_NotSet) {
		if (section.GetBool(L"MultiFileArg", false)) {
			flagMultiFileArg = TripleBoolean_True;
		}
	}

	flagRelativeFileMRU = section.GetBool(L"RelativeFileMRU", true);
	flagPortableMyDocs = section.GetBool(L"PortableMyDocs", flagRelativeFileMRU);

	section.GetString(L"DefaultDirectory", L"", tchDefaultDir);

	dwFileCheckInterval = section.GetInt(L"FileCheckInterval", 1000);
	dwAutoReloadTimeout = section.GetInt(L"AutoReloadTimeout", 1000);
	dwUrlThreshold = section.GetInt(L"UrlThreshold", 256);

	flagNoFadeHidden = section.GetBool(L"NoFadeHidden", false);

	int iValue = section.GetInt(L"OpacityLevel", 75);
	iOpacityLevel = validate(iValue, 0, 100, 75);

	iValue = section.GetInt(L"FindReplaceOpacityLevel", 75);
	iFindReplaceOpacityLevel = validate(iValue, 0, 100, 75);

	flagSimpleIndentGuides = section.GetBool(L"SimpleIndentGuides", false);
	fNoHTMLGuess = section.GetBool(L"NoHTMLGuess", false);
	fNoCGIGuess = section.GetBool(L"NoCGIGuess", false);
	fNoAutoDetection = section.GetBool(L"NoAutoDetection", false);
	fNoFileVariables = section.GetBool(L"NoFileVariables", false);

	LPCWSTR strValue = section.GetValue(L"ToolbarImage");
	if (StrNotEmpty(strValue)) {
		HeapStrDupExW(tchToolbarBitmap, strValue);
	}

	if (StrIsEmpty(g_wchAppUserModelID)) {
		strValue = section.GetValue(L"ShellAppUserModelID");
		if (StrNotEmpty(strValue)) {
			lstrcpyn(g_wchAppUserModelID, strValue, COUNTOF(g_wchAppUserModelID));
		} else {
			lstrcpy(g_wchAppUserModelID, MY_APPUSERMODELID);
		}
	}

	if (flagUseSystemMRU == TripleBoolean_NotSet) {
		if (section.GetBool(L"ShellUseSystemMRU", true)) {
			flagUseSystemMRU = TripleBoolean_True;
		}
	}

	section.Free();
}

//=============================================================================
//
// FindIniFile()
//
//
void FindIniFile() noexcept {
	LPCWSTR tchModule = szExeRealPath;
	const size_t nameIndex = PathFindFileName(tchModule) - tchModule;
	WCHAR appData[MAX_PATH];
	LPWSTR lpszIniFile = szIniFile;
	// A Notepad5.ini next to the exe means portable mode; otherwise the settings
	// live in %LOCALAPPDATA%\Notepad5 together with the unpacked resources, so the
	// program folder itself can stay read-only.
	WCHAR exeIni[MAX_PATH];
	memcpy(exeIni, tchModule, nameIndex*sizeof(WCHAR));
	lstrcpy(&exeIni[nameIndex], L"Notepad5.ini");
	const bool portable = IsPortableMode();
	if (portable) {
		lstrcpy(lpszIniFile, exeIni);
		memcpy(appData, tchModule, nameIndex*sizeof(WCHAR));
		appData[nameIndex] = L'\0';
	} else if (GetAppDataFolder(appData, COUNTOF(appData))) {
		lstrcpy(lpszIniFile, appData);
		PathAppend(lpszIniFile, L"Notepad5.ini");
	} else {
		lstrcpy(lpszIniFile, exeIni);
		memcpy(appData, tchModule, nameIndex*sizeof(WCHAR));
		appData[nameIndex] = L'\0';
	}
	WIN32_FILE_ATTRIBUTE_DATA data;
	BOOL success = GetFileAttributesEx(lpszIniFile, GetFileExInfoStandard, &data);
	if (!success) {
		if (!portable) {
			SHCreateDirectoryEx(nullptr, appData, nullptr);
		}
		WCHAR source[MAX_PATH];
		memcpy(source, tchModule, nameIndex*sizeof(WCHAR));
		lstrcpy(&source[nameIndex], L"Notepad5.ini-default");
		CopyFile(source, lpszIniFile, TRUE);

		lstrcpy(&source[nameIndex], L"Notepad5 DarkTheme.ini-default");
		PathAppend(appData, L"Notepad5 DarkTheme.ini");
		CopyFile(source, appData, TRUE);
		success = GetFileAttributesEx(lpszIniFile, GetFileExInfoStandard, &data);
	}
	if (success && (data.nFileSizeLow >= 2 || data.nFileSizeHigh != 0 || (data.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_READONLY)) != 0)) {
		return;
	}

	// inline CreateIniFile() to avoid slow directory creation
	HANDLE hFile = CreateFile(lpszIniFile,
					   GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
					   nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (hFile != INVALID_HANDLE_VALUE) {
		LARGE_INTEGER fileSize;
		fileSize.QuadPart = 0;
		if (GetFileSizeEx(hFile, &fileSize) && fileSize.QuadPart < 2) {
			DWORD dw;
			WriteFile(hFile, L"\xFEFF[Notepad5]\r\n", 26, &dw, nullptr);
		}
		CloseHandle(hFile);
	}
}

bool CreateIniFile(LPCWSTR lpszIniFile) noexcept {
	if (StrIsEmpty(lpszIniFile)) {
		return false;
	}
	WIN32_FILE_ATTRIBUTE_DATA data;
	const BOOL success = GetFileAttributesEx(lpszIniFile, GetFileExInfoStandard, &data);
	if (success) {
		if ((data.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_READONLY)) != 0) {
			return false;
		}
		if (data.nFileSizeLow >= 2 || data.nFileSizeHigh != 0) {
			return true;
		}
	}
	{
		WCHAR *pwchTail = StrRChr(lpszIniFile, nullptr, L'\\');

		if (pwchTail != nullptr) {
			*pwchTail = L'\0';
			SHCreateDirectoryEx(nullptr, lpszIniFile, nullptr);
			*pwchTail = L'\\';
		}

		HANDLE hFile = CreateFile(lpszIniFile,
						   GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
						   nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
		dwLastIOError = GetLastError();
		if (hFile != INVALID_HANDLE_VALUE) {
			LARGE_INTEGER fileSize;
			fileSize.QuadPart = 0;
			if (GetFileSizeEx(hFile, &fileSize) && fileSize.QuadPart < 2) {
				DWORD dw;
				WriteFile(hFile, L"\xFEFF[Notepad5]\r\n", 26, &dw, nullptr);
			}
			CloseHandle(hFile);
			return true;
		}
	}
	return false;
}

//=============================================================================
//
// UpdateToolbar()
//
//
void UpdateToolbar() noexcept {
	if (!bShowToolbar || !bInitDone) {
		return;
	}

#define EnableTool(id, b)		SendMessage(hwnd, TB_ENABLEBUTTON, id, MAKELPARAM(((b) ? 1 : 0), 0))
#define CheckTool(id, b)		SendMessage(hwnd, TB_CHECKBUTTON, id, MAKELPARAM(b, 0))
	HWND hwnd = hwndToolbar;
	const bool hasPath = StrNotEmpty(szCurFile);
	EnableTool(IDT_FILE_ADDTOFAV, hasPath);
	EnableTool(IDT_FILE_LAUNCH, hasPath);

	EnableTool(IDT_FILE_SAVE, IsDocumentModified());
	EnableTool(IDT_EDIT_UNDO, SciCall_CanUndo());
	EnableTool(IDT_EDIT_REDO, SciCall_CanRedo());
	EnableTool(IDT_EDIT_PASTE, SciCall_CanPaste());

	const bool nonEmpty = SciCall_GetLength() != 0;
	EnableTool(IDT_EDIT_CUT, nonEmpty);
	EnableTool(IDT_EDIT_COPY, nonEmpty);
	EnableTool(IDT_EDIT_FIND, nonEmpty);
	EnableTool(IDT_EDIT_REPLACE, nonEmpty);
	EnableTool(IDT_EDIT_DELETE, nonEmpty);

	CheckTool(IDT_VIEW_WORDWRAP, fvCurFile.fWordWrap);
	CheckTool(IDT_VIEW_ALWAYSONTOP, IsTopMost());
	CheckTool(IDT_VIEW_PREVIEW, bPreviewVisible);
	CheckTool(IDT_VIEW_SIDEBAR, bSidebarVisible);
	CheckTool(IDT_VIEW_VIM_MODE, VimIsEnabled());
}

//=============================================================================
//
// UpdateStatusbar()
//
//
void UpdateStatusbar() noexcept {
	if (!bShowStatusbar || !bInitDone) {
		return;
	}

	const Sci_Position iPos = SciCall_GetCurrentPos();
	const Sci_Line iLine = SciCall_LineFromPosition(iPos);
	const Sci_Line iLines = SciCall_GetLineCount();

#if 0
	StopWatch watch;
	watch.Start();
#endif
	Sci_TextToFindFull ft = { { SciCall_PositionFromLine(iLine), iPos }, nullptr, 0, { 0, 0 } };
	SciCall_CountCharactersAndColumns(&ft);
	const Sci_Position iChar = ft.chrgText.cpMin + 1;
	const Sci_Position iCol = ft.chrgText.cpMax + 1;
	Sci_Position iLineChar;
	Sci_Position iLineColumn;

	UINT updateMask = cachedStatusItem.updateMask;
	cachedStatusItem.updateMask = 0;
	if ((updateMask & (1 << StatusItem_Line)) || (iLine != cachedStatusItem.iLine)) {
		updateMask |= (1 << StatusItem_Line);
		ft.chrg.cpMin = ft.chrg.cpMax;
		ft.chrg.cpMax = SciCall_GetLineEndPosition(iLine);
		SciCall_CountCharactersAndColumns(&ft);
		iLineChar = ft.chrgText.cpMin;
		iLineColumn = ft.chrgText.cpMax;
		cachedStatusItem.iLine = iLine;
		cachedStatusItem.iLineChar = iLineChar;
		cachedStatusItem.iLineColumn = iLineColumn;
	} else {
		iLineChar = cachedStatusItem.iLineChar;
		iLineColumn = cachedStatusItem.iLineColumn;
	}
#if 0
	watch.Stop();
	watch.ShowLog("CountCharacters time");
#endif

	WCHAR tchCurLine[32];
	WCHAR tchDocLine[32];
	FormatNumber(tchCurLine, iLine + 1);
	FormatNumber(tchDocLine, iLines);

	WCHAR tchCurColumn[32];
	WCHAR tchLineColumn[32];
	FormatNumber(tchCurColumn, iCol);
	FormatNumber(tchLineColumn, iLineColumn);

	WCHAR tchCurChar[32];
	WCHAR tchLineChar[32];
	FormatNumber(tchCurChar, iChar);
	FormatNumber(tchLineChar, iLineChar);

	WCHAR tchSelByte[32];
	WCHAR tchSelChar[32];
	WCHAR tchLinesSelected[32];
	const Sci_Position iSelStart = SciCall_GetSelectionStart();
	const Sci_Position iSelEnd = SciCall_GetSelectionEnd();
	if (iSelStart == iSelEnd) {
		tchSelByte[0] = L'0';
		tchSelByte[1] = L'\0';
		tchSelChar[0] = L'0';
		tchSelChar[1] = L'\0';
		tchLinesSelected[0] = L'0';
		tchLinesSelected[1] = L'\0';
	} else {
		if (!SciCall_IsRectangularSelection()) {
			const Sci_Position iSelByte = SciCall_GetSelTextLength();
			const Sci_Position iSelChar = SciCall_CountCharacters(iSelStart, iSelEnd);
			FormatNumber(tchSelByte, iSelByte);
			FormatNumber(tchSelChar, iSelChar);
		} else {
			tchSelByte[0] = L'-';
			tchSelByte[1] = L'-';
			tchSelByte[2] = L'\0';
			tchSelChar[0] = L'-';
			tchSelChar[1] = L'-';
			tchSelChar[2] = L'\0';
		}

		// Print number of selected lines in statusbar
		const Sci_Line iStartLine = SciCall_LineFromPosition(iSelStart);
		const Sci_Line iEndLine = SciCall_LineFromPosition(iSelEnd);
		const Sci_Position iStartOfLinePos = SciCall_PositionFromLine(iEndLine);
		Sci_Line iLinesSelected = iEndLine - iStartLine;
		if (iStartOfLinePos != iSelEnd) {
			iLinesSelected += 1;
		}
		FormatNumber(tchLinesSelected, iLinesSelected);
	}

	// find all and mark occurrences
	WCHAR tchMatchesCount[32];
	FormatNumber(tchMatchesCount, editMarkAll.matchCount);
	if (editMarkAll.pending) {
		lstrcat(tchMatchesCount, L" ...");
	}

	WCHAR tchDocSize[32];
	if (updateMask & (1 << StatusItem_DocSize)) {
		const Sci_Position iBytes = SciCall_GetLength();
		StrFormatByteSize(iBytes, tchDocSize, COUNTOF(tchDocSize));
	}

	WCHAR itemText[256];
	const int len = wsprintf(itemText, cachedStatusItem.tchItemFormat, tchCurLine, tchDocLine,
		tchCurColumn, tchLineColumn, tchCurChar, tchLineChar,
		tchSelChar, tchSelByte, tchLinesSelected, tchMatchesCount);

	LPCWSTR items[StatusItem_ItemCount];
	memset(AsVoidPointer(items), 0, StatusItem_Lexer * sizeof(LPCWSTR));
	LPWSTR start = itemText;
	UINT index = 0;
	for (int i = 0; i < len; i++) {
		if (itemText[i] == L'\n') {
			itemText[i] = L'\0';
			items[index] = start;
			start = itemText + i + 1;
			index += 1;
			if (index == StatusItem_Find) {
				break;
			}
		}
	}

	items[index] = start;
	memcpy(AsVoidPointer(&items[StatusItem_Lexer]), AsVoidPointer(&cachedStatusItem.pszLexerName), (StatusItem_Zoom - StatusItem_Lexer)*sizeof(LPCWSTR));
	items[StatusItem_Zoom] = cachedStatusItem.tchZoom;
	items[StatusItem_DocSize] = tchDocSize;

	static int cachedWidth[StatusItem_ItemCount];
	int aWidth[StatusItem_ItemCount];
	HWND hwnd = hwndStatus;
	HDC hdc = GetDC(hwnd);
	HFONT font = GetWindowFont(hwnd);
	HFONT fontOld = SelectFont(hdc, font);
	int totalWidth = 0;
	for (int i = 0; i < StatusItem_ItemCount; i++) {
		int width;
		if (updateMask & 1) {
			SIZE size;
			LPCWSTR lpsz = items[i];
			//GetTextExtentPoint32(hdc, lpsz, lstrlen(lpsz), &size);
			GetTextExtentExPoint(hdc, lpsz, lstrlen(lpsz), 0, nullptr, nullptr, &size);
			width = NP2_align_up(size.cx + size.cy/2U, 8);
			cachedWidth[i] = width;
		} else {
			width = cachedWidth[i];
			items[i] = nullptr;
		}
		updateMask >>= 1;
		totalWidth += width;
		aWidth[i] = width;
	}
	SelectFont(hdc, fontOld);
	ReleaseDC(hwnd, hdc);

	const int thumb = SystemMetricsForDpi(SM_CXHTHUMB, g_uCurrentDPI);
	RECT rc;
	GetClientRect(hwndMain, &rc);

	totalWidth += thumb;
	totalWidth -= aWidth[StatusItem_Empty];
	aWidth[StatusItem_Empty] = NP2_align_up(rc.right - rc.left, 8) - totalWidth;
	aWidth[StatusItem_DocSize] += thumb;
	for(int i = 1; i < StatusItem_ItemCount; i++) {
		aWidth[i] += aWidth[i - 1];
	}

	if (updateMask == 0) {
		SendMessage(hwnd, WM_SETREDRAW, FALSE, 0);
	}
	SendMessage(hwnd, SB_SETPARTS, COUNTOF(aWidth), AsInteger<LPARAM>(aWidth));
	for (int i = 0; i < StatusItem_ItemCount; i++) {
		LPCWSTR lpsz = items[i];
		if (lpsz) {
			StatusSetText(hwnd, i, lpsz);
		}
	}
	if (updateMask == 0) {
		SendMessage(hwnd, WM_SETREDRAW, TRUE, 0);
		InvalidateRect(hwnd, nullptr, TRUE);
	}
}

//=============================================================================
//
// UpdateLineNumberWidth()
//
//
void UpdateLineNumberWidth() noexcept {
	int width = 0;
	if (bShowLineNumbers) {
#if NP2_DEBUG_CODE_FOLDING
		width = 100;
#else
		char tchLines[32];

		const Sci_Line iLines = SciCall_GetLineCount();
		PosToStr(iLines, tchLines + 2);
		tchLines[0] = '_';
		tchLines[1] = '_';

		width = SciCall_TextWidth(STYLE_LINENUMBER, tchLines);
#endif
	}
	SciCall_SetMarginWidth(MarginNumber_LineNumber, width);
}

// based on SciTEWin::FullScreenToggle()
void ToggleFullScreenMode() noexcept {
	static bool bSaved;
	static WINDOWPLACEMENT wndpl;
	static DWORD mainStyle;

	HWND hwnd = hwndMain;
	if (bInFullScreenMode) {
		if (!bSaved) {
			bSaved = true;
			wndpl.length = sizeof(WINDOWPLACEMENT);
			GetWindowPlacement(hwnd, &wndpl);
			mainStyle = GetWindowStyle(hwnd);
		}

		MONITORINFO mi;
		mi.cbSize = sizeof(mi);
		GetMonitorInfo(hCurrentMonitor, &mi);

		const UINT dpi = g_uCurrentDPI;
		const int padding = SystemMetricsForDpi(SM_CXPADDEDBORDER, dpi);
		const int cx = SystemMetricsForDpi(SM_CXSIZEFRAME, dpi) + padding;
		const int cy = SystemMetricsForDpi(SM_CYSIZEFRAME, dpi) + padding;
		int top = cy;
		if (iFullScreenMode & FullScreenMode_HideCaption) {
			top += SystemMetricsForDpi(SM_CYCAPTION, dpi);
		}

		const int x = mi.rcMonitor.left - cx;
		const int y = mi.rcMonitor.top - top;
		const int w = mi.rcMonitor.right - x + cx;
		const int h = mi.rcMonitor.bottom - y + cy;

		SetWindowStyle(hwnd, mainStyle & ~WS_THICKFRAME);
		SetWindowPos(hwnd, (IsTopMost() ? HWND_TOPMOST : HWND_TOP), x, y, w, h, 0);
	} else {
		bSaved = false;
		SetWindowStyle(hwnd, mainStyle);
		if (!IsTopMost()) {
			SetWindowPos(hwnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
		}
		if (wndpl.length) {
			if (wndpl.showCmd == SW_SHOWMAXIMIZED) {
				ShowWindow(hwnd, SW_RESTORE);
				ShowWindow(hwnd, SW_SHOWMAXIMIZED);
			} else {
				SetWindowPlacement(hwnd, &wndpl);
			}
		}
	}
	SetForegroundWindow(hwnd);
}

//=============================================================================
//
//	FileIO()
//
//
bool FileIO(bool fLoad, LPWSTR pszFile, FileSaveFlag flag, EditFileIOStatus &status) noexcept {
	if (!(flag & FileSaveFlag_EndSession)) {
		BeginWaitCursor();

		WCHAR tch[MAX_PATH + 128];
		WCHAR fmt[128];
		FormatString(tch, fmt, (fLoad ? IDS_LOADFILE : IDS_SAVEFILE), pszFile);

		StatusSetText(hwndStatus, STATUS_HELP, tch);
		StatusSetSimple(hwndStatus, TRUE);

		InvalidateRect(hwndStatus, nullptr, TRUE);
		UpdateWindow(hwndStatus);
	}

	if (fLoad) {
		fLoad = EditLoadFile(pszFile, status);
		iSrcEncoding = CPI_NONE;
		iWeakSrcEncoding = CPI_NONE;
	} else {
		fLoad = EditSaveFile(pszFile, flag, status);
	}

	const DWORD dwFileAttributes = GetFileAttributes(pszFile);
	bReadOnlyFile = (dwFileAttributes != INVALID_FILE_ATTRIBUTES) && (dwFileAttributes & FILE_ATTRIBUTE_READONLY);

	if (!(flag & FileSaveFlag_EndSession)) {
		StatusSetSimple(hwndStatus, FALSE);
		EndWaitCursor();
	}

	return fLoad;
}

//=============================================================================
//
// FileLoad()
//
//
bool FileLoad(FileLoadFlag loadFlag, LPCWSTR lpszFile) {
	WCHAR tchPath[MAX_PATH];
	SetStrEmpty(tchPath);
	bool fSuccess = false;
	bool bRestoreView = false;
	Sci_Position iCurPos = 0;
	Sci_Position iAnchorPos = 0;
	Sci_Line iLine = 0;
	Sci_Position iCol = 0;
	Sci_Line iVisTopLine = 0;
	Sci_Line iDocTopLine = 0;
	int iXOffset = 0;
	bool keepTitleExcerpt = fKeepTitleExcerpt;
	bool keepCurrentLexer = false;

	if (!(loadFlag & FileLoadFlag_New) && StrNotEmpty(lpszFile)) {
		lstrcpy(tchPath, lpszFile);
		if (lpszFile == szCurFile || PathEqual(lpszFile, szCurFile)) {
			iCurPos = SciCall_GetCurrentPos();
			iAnchorPos = SciCall_GetAnchor();
			iLine = SciCall_LineFromPosition(iCurPos) + 1;
			iCol = SciCall_GetColumn(iCurPos, iLine - 1) + 1;
			iVisTopLine = SciCall_GetFirstVisibleLine();
			iDocTopLine = SciCall_DocLineFromVisible(iVisTopLine);
			iXOffset = SciCall_GetXOffset();
			bRestoreView = true;
			keepTitleExcerpt = true;
			keepCurrentLexer = true;
			flagReadOnlyMode |= static_cast<int>(bReadOnlyMode);
		}
		fSuccess = true;
	}
	if (!(loadFlag & FileLoadFlag_DontSave)) {
		// a load that lands in a new tab leaves the current document open, so
		// there is nothing to save first; only replacing the tab asks
		if (TabWillReuseForLoad(static_cast<int>(loadFlag), lpszFile) && !FileSave(FileSaveFlag_Ask)) {
			return false;
		}
	}

	// give the incoming document its own tab (no-op when the current tab is reused)
	const int iTabCreated = TabPrepareForLoad(static_cast<int>(loadFlag), lpszFile);

	if (loadFlag & FileLoadFlag_New) {
		SetStrEmpty(szCurFile);
		SetDlgItemText(hwndMain, IDC_FILENAME, szCurFile);
		if (!keepTitleExcerpt) {
			SetStrEmpty(szTitleExcerpt);
		}
		fvCurFile.Init(nullptr, 0);
		EditSetEmptyText();
		bDocumentModified = false;
		bReadOnlyFile = false;
		iCurrentEOLMode = GetScintillaEOLMode(iDefaultEOLMode);
		SciCall_SetEOLMode(iCurrentEOLMode);
		iCurrentEncoding = iDefaultEncoding;
		iOriginalEncoding = iCurrentEncoding;
		SciCall_SetCodePage((iCurrentEncoding == CPI_DEFAULT) ? iDefaultCodePage : SC_CP_UTF8);
		Style_SetLexer(nullptr, true);
		UpdateStatusBarCache(StatusItem_Encoding);
		UpdateStatusBarCache(StatusItem_EolMode);
		UpdateStatusBarCacheLineColumn();
		UpdateDocumentModificationStatus();
		UpdateStatusbar();

		AutoSave_Stop(TRUE);
		// Terminate file watching
		if (bResetFileWatching) {
			iFileWatchingMode = FileWatchingMode_None;
		}
		InstallFileWatching(true);
		PanelsFollowDocument();
		return true;
	}

	if (!fSuccess) {
		if (!OpenFileDlg(tchPath, COUNTOF(tchPath), nullptr)) {
			TabRollbackEmpty(iTabCreated);
			return false;
		}
	}
	fSuccess = false;

	WCHAR szFile[MAX_PATH];
	SetStrEmpty(szFile);
	LPWSTR pszFile = tchPath;
	LPWSTR pszPath = szFile;
	if (ExpandEnvironmentStringsEx(tchPath, szFile)) {
		pszFile = szFile;
		pszPath = tchPath;
	}

	if (PathIsRelative(pszFile)) {
		PathCombine(pszPath, g_wchWorkingDirectory, pszFile);
		wchar_t * const temp = pszFile;
		pszFile = pszPath;
		pszPath = temp;
	}

	if (PathCanonicalize(pszPath, pszFile)) {
		pszFile = pszPath;
	}
	GetLongPathName(pszFile, pszFile, COUNTOF(szFile));
	PathGetLnkPath(pszFile, pszFile);

	EditFileIOStatus status{};
	status.iEncoding = iCurrentEncoding;
	status.iEOLMode = iCurrentEOLMode;

	// Ask to create a new file...
	if (!(loadFlag & FileLoadFlag_Reload) && !PathIsFile(pszFile)) {
		const int result = flagQuietCreate ? IDYES : MsgBoxWarn(MB_YESNOCANCEL, IDS_ASK_CREATE, pszFile);
		if (result == IDYES) {
			HANDLE hFile = CreateFile(pszFile,
									  GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
									  nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
			dwLastIOError = GetLastError();
			if (hFile != INVALID_HANDLE_VALUE) {
				fSuccess = true;
				CloseHandle(hFile);
				fvCurFile.Init(nullptr, 0);
				EditSetEmptyText();
				iCurrentEOLMode = GetScintillaEOLMode(iDefaultEOLMode);
				SciCall_SetEOLMode(iCurrentEOLMode);
				if (iSrcEncoding >= CPI_FIRST) {
					iCurrentEncoding = iSrcEncoding;
				} else {
					iCurrentEncoding = iDefaultEncoding;
				}
				iOriginalEncoding = iCurrentEncoding;
				SciCall_SetCodePage((iCurrentEncoding == CPI_DEFAULT) ? iDefaultCodePage : SC_CP_UTF8);
				Style_SetLexer(nullptr, true);
				bReadOnlyFile = false;
			}
		} else if (result == IDCANCEL) {
			PostWMCommand(hwndMain, IDM_FILE_EXIT);
			return false;
		} else {
			TabRollbackEmpty(iTabCreated);
			return false;
		}
	} else {
		fSuccess = FileIO(true, pszFile, FileSaveFlag_Default, status);
		if (fSuccess) {
			iCurrentEncoding = status.iEncoding;
			iCurrentEOLMode = status.iEOLMode;
		}
	}

	if (fSuccess) {
		lstrcpy(szCurFile, pszFile);
		SetDlgItemText(hwndMain, IDC_FILENAME, szCurFile);
		if (!keepTitleExcerpt) {
			SetStrEmpty(szTitleExcerpt);
		}
		iOriginalEncoding = iCurrentEncoding;
		bDocumentModified = false;
		SciCall_SetEOLMode(iCurrentEOLMode);
		UpdateStatusBarCache(StatusItem_Encoding);
		UpdateStatusBarCache(StatusItem_EolMode);
		UpdateStatusBarCacheLineColumn();

		bool bUnknownFile = false;
		if (!keepCurrentLexer) {
			if (flagLexerSpecified) {
				flagLexerSpecified = false;
				if (pLexCurrent->rid == iInitialLexer) {
					Style_SetLexer(pLexCurrent, true);
				} else if (lpSchemeArg) {
					Style_SetLexerFromName(szCurFile, lpSchemeArg);
					NP2HeapFree(lpSchemeArg);
					lpSchemeArg = nullptr;
				} else {
					Style_SetLexerFromID(iInitialLexer);
				}
			} else {
				np2LexLangIndex = 0;
				bUnknownFile = !Style_SetLexerFromFile(szCurFile);
			}
		} else {
			UpdateLineNumberWidth();
		}

		mruFile.Add(pszFile);
		if (flagUseSystemMRU == TripleBoolean_True) {
			SHAddToRecentDocs(SHARD_PATHW, pszFile);
		}

		AutoSave_Stop(!(loadFlag & FileLoadFlag_Reload));
		// Install watching of the current file
		if (!(loadFlag & FileLoadFlag_Reload) && bResetFileWatching) {
			iFileWatchingMode = FileWatchingMode_None;
		}
		InstallFileWatching(false);

		if (status.bBinaryFile || pLexCurrent->iLexer == SCLEX_DIFF) {
			// ignore auto "detected" Tab settings for binary file and diff file.
			if (fvCurFile.mask & FV_MaskHasFileTabSettings) {
				fvCurFile.mask &= ~FV_MaskHasFileTabSettings;
				Style_LoadTabSettings(pLexCurrent);
				fvCurFile.Apply();
			}
		}
		// open file in read only mode
		if (status.bBinaryFile || flagReadOnlyMode != ReadOnlyMode_None || bReadOnlyFile) {
			bReadOnlyMode = true;
			flagReadOnlyMode &= ReadOnlyMode_AllFile;
			SciCall_SetReadOnly(true);
		} else {
#if NP2_ENABLE_DOT_LOG_FEATURE
			if (IsFileStartsWithDotLog()) {
				bRestoreView = true;
				SciCall_DocumentEnd();
				SciCall_BeginUndoAction();
				SciCall_NewLine();
				SendWMCommand(hwndMain, IDM_EDIT_INSERT_SHORTDATE);
				SciCall_DocumentEnd();
				SciCall_NewLine();
				SciCall_EndUndoAction();
				SciCall_DocumentEnd();
			}
#endif
		}
		if (bRestoreView) {
			SciCall_SetSel(iAnchorPos, iCurPos);
			const Sci_Line iCurLine = iLine - SciCall_LineFromPosition(SciCall_GetCurrentPos());
			if (abs(iCurLine) > 5) {
				EditJumpTo(iLine, iCol);
			} else {
				SciCall_EnsureVisible(iDocTopLine);
				const Sci_Line iNewTopLine = SciCall_GetFirstVisibleLine();
				SciCall_LineScroll(0, iVisTopLine - iNewTopLine);
				SciCall_SetXOffset(iXOffset);
			}
		}

		bInitDone = true;
		//! workaround for blank statusbar after loading large file: SCN_UPDATEUI is fired after Scintilla become idle.
		//DisableDelayedStatusBarRedraw(); // already set in MsgSize()
		UpdateStatusbar();
		UpdateWindowTitle();
		PanelsFollowDocument();
		if (hDlgWarnLineEnding) {
			EndDialog(hDlgWarnLineEnding, IDCANCEL);
			hDlgWarnLineEnding = nullptr;
		}
		// Show warning: Unicode file loaded as ANSI
		if (status.bUnicodeError) {
			MsgBoxWarn(MB_OK, IDS_ERR_UNICODE);
		}
		// notify binary file opened in read only mode
		if (status.bBinaryFile) {
			ShowNotificationMessage(SC_NOTIFICATIONPOSITION_BOTTOMRIGHT, IDS_BINARY_FILE_OPENED);
			return fSuccess;
		}
		// Show inconsistent line endings warning
		if (status.bInconsistent && bWarnLineEndings) {
			// file with unknown lexer and unknown encoding
			bUnknownFile = bUnknownFile && (iCurrentEncoding == CPI_DEFAULT);
			// Set default button to "No" for diff/patch and unknown file.
			// diff/patch file may contain content from files with different line endings.
			status.bLineEndingsDefaultNo = bUnknownFile || pLexCurrent->iLexer == SCLEX_DIFF;
			status.bInconsistent = false;
			WarnLineEndingDlg(hwndMain, &status);
			if (status.bInconsistent) {
				ConvertLineEndings(status.iEOLMode);
			}
		}
	} else if (!status.bFileTooBig) {
		MsgBoxLastError(MB_OK, IDS_ERR_LOADFILE, pszFile);
	}

	if (!fSuccess) {
		TabRollbackEmpty(iTabCreated);
	}
	return fSuccess;
}

//=============================================================================
//
// FileSave()
//
//
bool FileSave(FileSaveFlag saveFlag) {
	bool bIsEmptyNewFile = false;

	if (StrIsEmpty(szCurFile)) {
		saveFlag = static_cast<FileSaveFlag>(saveFlag | FileSaveFlag_Untitled);
		const Sci_Position cchText = SciCall_GetLength();
		if (cchText < 2048) {
			const char *ptr = SciCall_GetRangePointer(0, cchText);
			bIsEmptyNewFile = true;
			if (ptr && cchText != 0) {
				const char * const end = ptr + cchText;
				do {
					if (!IsASpace(*ptr)) {
						bIsEmptyNewFile = false;
						break;
					}
					++ptr;
				} while (ptr < end);
			}
		}
	}

	if (!(saveFlag & (FileSaveFlag_SaveAlways | FileSaveFlag_SaveAs)) && (!IsDocumentModified() || bIsEmptyNewFile)) {
		AutoSave_Stop(saveFlag & FileSaveFlag_EndSession);
		return true;
	}

	// TODO: avoid message boxes when FileSaveFlag_EndSession is set
	if (saveFlag & FileSaveFlag_Ask) {
		// File or "Untitled" ...
		WCHAR tch[MAX_PATH];
		if (saveFlag & FileSaveFlag_Untitled) {
			GetString(IDS_UNTITLED, tch, COUNTOF(tch));
		} else {
			lstrcpy(tch, szCurFile);
		}

		switch (MsgBoxAsk(MB_YESNOCANCEL, IDS_ASK_SAVE, tch)) {
		case IDCANCEL:
			return false;
		case IDNO:
			AutoSave_Stop(FALSE);
			return true;
		}
	}

	bool fSuccess = false;
	WCHAR tchFile[MAX_PATH];
	EditFileIOStatus status{};
	status.iEncoding = iCurrentEncoding;
	status.iEOLMode = iCurrentEOLMode;

	// Read only...
	if (!(saveFlag & (FileSaveFlag_SaveAs | FileSaveFlag_SaveCopy | FileSaveFlag_Untitled))) {
		const DWORD dwFileAttributes = GetFileAttributes(szCurFile);
		bReadOnlyFile = (dwFileAttributes != INVALID_FILE_ATTRIBUTES) && (dwFileAttributes & FILE_ATTRIBUTE_READONLY);
		if (bReadOnlyFile) {
			UpdateWindowTitle();
			if (MsgBoxWarn(MB_YESNO, IDS_READONLY_SAVE, szCurFile) == IDYES) {
				saveFlag = static_cast<FileSaveFlag>(saveFlag | FileSaveFlag_SaveAs);
			} else {
				return false;
			}
		}
		if (!(saveFlag & FileSaveFlag_SaveAs)) {
			fSuccess = FileIO(false, szCurFile, saveFlag, status);
			if (!fSuccess) {
				saveFlag = static_cast<FileSaveFlag>(saveFlag | FileSaveFlag_SaveAs);
			}
		}
	}

	// Save As...
	if ((saveFlag & (FileSaveFlag_SaveAs | FileSaveFlag_SaveCopy | FileSaveFlag_Untitled))) {
		WCHAR tchInitialDir[MAX_PATH] = L"";
		if ((saveFlag & FileSaveFlag_SaveCopy) && StrNotEmpty(tchLastSaveCopyDir)) {
			lstrcpy(tchInitialDir, tchLastSaveCopyDir);
			PathCombine(tchFile, tchInitialDir, PathFindFileName(szCurFile));
		} else {
			lstrcpy(tchFile, szCurFile);
		}

		if (SaveFileDlg(saveFlag, tchFile, COUNTOF(tchFile), tchInitialDir)) {
			fSuccess = FileIO(false, tchFile, saveFlag, status);
			if (fSuccess) {
				if (!(saveFlag & FileSaveFlag_SaveCopy)) {
					lstrcpy(szCurFile, tchFile);
					SetDlgItemText(hwndMain, IDC_FILENAME, szCurFile);
					if (!fKeepTitleExcerpt) {
						StrCpyEx(szTitleExcerpt, L"");
					}
					UpdateWindowTitle();
					if (flagLexerSpecified) {
						flagLexerSpecified = false;
						if (pLexCurrent->rid != iInitialLexer) {
							Style_SetLexerFromID(iInitialLexer);
						}
					} else {
						Style_SetLexerFromFile(szCurFile);
					}
				} else {
					lstrcpy(tchLastSaveCopyDir, tchFile);
					PathRemoveFileSpec(tchLastSaveCopyDir);
				}
			}
		} else {
			return false;
		}
	} else if (!fSuccess) {
		fSuccess = FileIO(false, szCurFile, saveFlag, status);
	}

	if (fSuccess) {
		if (!(saveFlag & FileSaveFlag_SaveCopy)) {
			mruFile.Add(szCurFile);
			if (flagUseSystemMRU == TripleBoolean_True) {
				SHAddToRecentDocs(SHARD_PATHW, szCurFile);
			}
			if (flagRelaunchElevated == RelaunchElevatedFlag_Manual && (saveFlag & FileSaveFlag_SaveAs)
				&& iPathNameFormat == TitlePathNameFormat_NameOnly) {
				iPathNameFormat = TitlePathNameFormat_NameFirst;
			}

			// Install watching of the current file
			if ((saveFlag & FileSaveFlag_SaveAs) && bResetFileWatching) {
				iFileWatchingMode = FileWatchingMode_None;
			}
			InstallFileWatching(false);
			if (PathEqual(szCurFile, szIniFile)) {
				const UINT previous = g_DarkModeStatus;
				LoadFlags();
				LoadSettings();
				if (bSaveRecentFiles) {
					mruFile.Reload();
				}
				if (bSaveFindReplace && mruFind.Initialized()) {
					mruFind.Reload();
					mruReplace.Reload();
				}
				if (previous != g_DarkModeStatus) {
					DarkMode_OnDarkModeChange(hwndMain);
				}
				if (styleThemeActive == StyleTheme_Light) {
					Style_LoadAll(static_cast<StyleLoadFlag>(StyleLoadFlag_Reload | StyleLoadFlag_Apply));
				}
			} else if (styleThemeActive != StyleTheme_Light && PathEqual(szCurFile, darkStyleThemeFilePath)) {
				Style_LoadAll(static_cast<StyleLoadFlag>(StyleLoadFlag_Reload | StyleLoadFlag_Apply));
			}
		}

		AutoSave_Stop(saveFlag & FileSaveFlag_EndSession);
	} else if (!status.bCancelDataLoss) {
		if (StrNotEmpty(szCurFile)) {
			lstrcpy(tchFile, szCurFile);
		}

		UpdateWindowTitle();
		MsgBoxLastError(MB_OK, IDS_ERR_SAVEFILE, tchFile);
	}

	return fSuccess;
}

void EditApplyDefaultEncoding(LPCEDITLEXER pLex, BOOL bLexerChanged) noexcept {
	int iEncoding;
	int iEOLMode;
	switch (pLex->rid) {
	case NP2LEX_ANSI:
		iEncoding = bLoadNFOasOEM ? g_DOSEncoding : CPI_DEFAULT;
		iEOLMode = SC_EOL_CRLF;
		break;

	case NP2LEX_BASH:
		iEncoding = CPI_UTF8;
		iEOLMode = SC_EOL_LF;
		break;

	case NP2LEX_BATCH:
		iEncoding = CPI_DEFAULT;
		iEOLMode = SC_EOL_CRLF;
		break;

	case NP2LEX_VHDL:
		iEncoding = Encoding_GetIndex(1252); // ISO-8859-1
		iEOLMode = iCurrentEOLMode;
		break;

	default:
		// default encoding for empty file.
		if (bLexerChanged) {
			iEncoding = bLoadASCIIasUTF8 ? CPI_UTF8 : iDefaultEncoding;
		} else {
			iEncoding = iCurrentEncoding;
		}
		iEOLMode = GetScintillaEOLMode(iDefaultEOLMode);
		break;
	}

	if (iEOLMode != iCurrentEOLMode) {
		iCurrentEOLMode = iEOLMode;
		SciCall_SetEOLMode(iEOLMode);
		UpdateStatusBarCache(StatusItem_EolMode);
	}

	const UINT uFlags = mEncoding[iCurrentEncoding].uFlags;
	if (uFlags & (NCP_UNICODE_BOM | NCP_UTF8_SIGN)) {
		// retain encoding BOM for empty file
		return;
	}
	if (iEncoding == CPI_DEFAULT) {
		iEncoding = Encoding_GetAnsiIndex();
	}
	if (iEncoding != iCurrentEncoding) {
		iCurrentEncoding = iEncoding;
		iOriginalEncoding = iEncoding;
		SciCall_SetCodePage((iEncoding == CPI_DEFAULT) ? iDefaultCodePage : SC_CP_UTF8);
		UpdateStatusBarCache(StatusItem_Encoding);
	}
}

//=============================================================================
//
// OpenFileDlg()
//
//
NP2_noinline
void SetupInitialOpenSaveDir(wchar_t (&tchInitialDir)[MAX_PATH], LPCWSTR lpstrInitialDir) noexcept {
	SetStrEmpty(tchInitialDir);
	if (StrNotEmpty(lpstrInitialDir)) {
		lstrcpy(tchInitialDir, lpstrInitialDir);
	} else if (StrNotEmpty(szCurFile)) {
		lstrcpy(tchInitialDir, szCurFile);
		PathRemoveFileSpec(tchInitialDir);
	} else if (StrNotEmpty(tchDefaultDir)) {
		if (!ExpandEnvironmentStringsEx(tchDefaultDir, tchInitialDir)) {
			lstrcpy(tchInitialDir, tchDefaultDir);
		}
		if (PathIsRelative(tchInitialDir)) {
			WCHAR tchModule[MAX_PATH];
			GetModuleFileName(nullptr, tchModule, COUNTOF(tchModule));
			PathRemoveFileSpec(tchModule);
			PathAppend(tchModule, tchInitialDir);
			PathCanonicalize(tchInitialDir, tchModule);
		}
	} else if (StrNotEmpty(mruFile.pszItems[0])) {
		lstrcpy(tchInitialDir, mruFile.pszItems[0]);
		PathRemoveFileSpec(tchInitialDir);
	} else {
		lstrcpy(tchInitialDir, g_wchWorkingDirectory);
	}
}

bool OpenFileDlg(LPWSTR lpstrFile, int cchFile, LPCWSTR lpstrInitialDir) {
	WCHAR tchInitialDir[MAX_PATH];
	SetupInitialOpenSaveDir(tchInitialDir, lpstrInitialDir);
	int lexers[1 + OPENDLG_MAX_LEXER_COUNT]{}; // 1-based filter index
	FileDialog dialog{nullptr, 0, 0, FileDialogType_FileOpen, FileDialog_OpenFile, L"", };
	// empty pszDefaultExtension: auto add first extension from current filter
	Style_GetFileDialogFilter(dialog, szCurFile, lexers);

	if (LPWSTR szFile = dialog.Show(hwndMain, tchInitialDir, nullptr)) {
		lstrcpyn(lpstrFile, szFile, cchFile);
		CoTaskMemFree(szFile);
		const int iLexer = lexers[dialog.filterIndex];
		iInitialLexer = iLexer;
		flagLexerSpecified = iLexer != 0;
		return true;
	}
	return false;
}

//=============================================================================
//
// SaveFileDlg()
//
//
bool SaveFileDlg(FileSaveFlag saveFlag, LPWSTR lpstrFile, int cchFile, LPCWSTR lpstrInitialDir) {
	WCHAR tchInitialDir[MAX_PATH];
	SetupInitialOpenSaveDir(tchInitialDir, lpstrInitialDir);
	int lexers[1 + OPENDLG_MAX_LEXER_COUNT]{}; // 1-based filter index
	FileDialog dialog{nullptr, 0, 0, FileDialogType_FileSave, FileDialog_SaveFile, L"", };
	// empty pszDefaultExtension: auto add first extension from current filter
	Style_GetFileDialogFilter(dialog, szCurFile, lexers);

	const UINT idsTitle = (saveFlag & FileSaveFlag_SaveCopy) ? IDT_FILE_SAVECOPY : 0;
	if (LPWSTR szNewFile = dialog.Show(hwndMain, tchInitialDir, lpstrFile, idsTitle)) {
		lstrcpyn(lpstrFile, szNewFile, cchFile);
		CoTaskMemFree(szNewFile);
		const int iLexer = lexers[dialog.filterIndex];
		iInitialLexer = iLexer;
		// default scheme, current scheme and selected file type all are Text File => no lexer specified.
		flagLexerSpecified = iLexer != 0 && !((saveFlag & FileSaveFlag_Untitled) && iLexer == NP2LEX_TEXTFILE && iLexer == lexers[0] && iLexer == pLexCurrent->rid);
		return true;
	}
	return false;
}

/******************************************************************************
*
* ActivatePrevInst()
*
* Tries to find and activate an already open Notepad5 Window
*
*
******************************************************************************/
static BOOL CALLBACK EnumWindProcSingleFileInstance(HWND hwnd, LPARAM lParam) noexcept {
	BOOL bContinue = TRUE;
	WCHAR szClassName[64];

	if (GetClassName(hwnd, szClassName, COUNTOF(szClassName))) {
		if (StrCaseEqual(szClassName, wchWndClass)) {
			WCHAR tchFileName[MAX_PATH];
			if (lpFileArg == nullptr || (GetDlgItemText(hwnd, IDC_FILENAME, tchFileName, COUNTOF(tchFileName)) && PathEquivalent(tchFileName, lpFileArg))) {
				*AsPointer<HWND *>(lParam) = hwnd;
				if (IsWindowEnabled(hwnd)) {
					bContinue = FALSE;
				}
			}
		}
	}
	return bContinue;
}

static void ActivatePrevWindow(HWND hwnd, LPCWSTR lpszFile) noexcept {
	DWORD cb = sizeof(NP2PARAMS);
	int cchTitleExcerpt = 0;
	if (lpszFile) {
		cb += (lstrlen(lpszFile) + 1) * sizeof(WCHAR);
		cb += (lstrlen(lpSchemeArg) + 1) * sizeof(WCHAR);
		cchTitleExcerpt = lstrlen(szTitleExcerpt);
		if (cchTitleExcerpt) {
			cb += (cchTitleExcerpt + 1) * sizeof(WCHAR);
		}
	}
	if (lpMatchArg) {
		cb += (lstrlen(lpMatchArg) + 1) * sizeof(WCHAR);
	}

	static_assert(__is_standard_layout(NP2PARAMS));
	NP2PARAMS *params = static_cast<NP2PARAMS *>(GlobalAlloc(GPTR, cb));
	params->flagFileSpecified = false;
	params->flagReadOnlyMode = flagReadOnlyMode & ReadOnlyMode_Current;
	params->flagLexerSpecified = flagLexerSpecified;
	params->flagQuietCreate = flagQuietCreate;
	params->flagTitleExcerpt = false;
	params->flagJumpTo = flagJumpTo;
	params->flagChangeNotify = flagChangeNotify;

	LPWSTR lpsz = &params->wchData;
	if (lpszFile) {
		params->flagFileSpecified = true;
		lstrcpy(lpsz, lpszFile);
		params->iInitialLexer = iInitialLexer;
		if (flagLexerSpecified && lpSchemeArg) {
			params->iInitialLexer = 0;
			lpsz = StrEnd(lpsz) + 1;
			lstrcpy(lpsz, lpSchemeArg);
		}
		if (cchTitleExcerpt) {
			params->flagTitleExcerpt = true;
			lpsz = StrEnd(lpsz) + 1;
			lstrcpy(lpsz, szTitleExcerpt);
		}
		if (lpMatchArg) {
			lpsz = StrEnd(lpsz) + 1;
		}
	}
	if (lpMatchArg) {
		params->flagMatchText = flagMatchText;
		lstrcpy(lpsz, lpMatchArg);
	}

	params->iInitialLine = iInitialLine;
	params->iInitialColumn = iInitialColumn;

	params->iSrcEncoding = lpEncodingArg ? Encoding_Match(lpEncodingArg) : CPI_NONE;
	params->flagSetEncoding = flagSetEncoding;
	params->flagSetEOLMode = flagSetEOLMode;

	COPYDATASTRUCT cds;
	cds.dwData = DATA_Notepad5_PARAMS;
	cds.cbData = static_cast<DWORD>(GlobalSize(params));
	cds.lpData = params;

	SendMessage(hwnd, WM_COPYDATA, 0, AsInteger<LPARAM>(&cds));
	GlobalFree(params);
}

bool ActivatePrevInst() noexcept {
	if (flagStartAsTrayIcon || flagNewFromClipboard || flagPasteBoard) {
		return false;
	}

	HWND hwnd = nullptr;
	LPWSTR lpszFile = lpFileArg;
	if (flagSingleFileInstance && lpszFile) {
		WCHAR tchTmp[MAX_PATH];
		if (ExpandEnvironmentStringsEx(lpszFile, tchTmp)) {
			lstrcpy(lpszFile, tchTmp);
		}

		if (PathIsRelative(lpszFile)) {
			PathCombine(tchTmp, g_wchWorkingDirectory, lpszFile);
			lstrcpy(lpszFile, tchTmp);
		}

		GetLongPathName(lpszFile, lpszFile, MAX_PATH);
		EnumWindows(EnumWindProcSingleFileInstance, AsInteger<LPARAM>(&hwnd));
		lpszFile = nullptr;
	} else if (!flagNoReuseWindow) {
		if (bOpenInNewTab && lpszFile == nullptr && !bReuseWindow) {
			// launching the program without a file keeps opening a new window
			return false;
		}
		lpFileArg = nullptr;
		EnumWindows(EnumWindProcSingleFileInstance, AsInteger<LPARAM>(&hwnd));
		lpFileArg = lpszFile;
	}

	// Found a window
	if (hwnd != nullptr) {
		// Enabled
		if (IsWindowEnabled(hwnd)) {
			// Make sure the previous window won't pop up a change notification message
			//SendMessage(hwnd, APPM_CHANGENOTIFYCLEAR, 0, 0);

			if (IsIconic(hwnd)) {
				ShowWindowAsync(hwnd, SW_RESTORE);
			}

			if (!IsWindowVisible(hwnd)) {
				SendMessage(hwnd, APPM_TRAYMESSAGE, 0, WM_LBUTTONDBLCLK);
				SendMessage(hwnd, APPM_TRAYMESSAGE, 0, WM_LBUTTONUP);
			}

			SetForegroundWindow(hwnd);

			if (lpszFile) {
				WCHAR tchTmp[MAX_PATH];
				if (ExpandEnvironmentStringsEx(lpszFile, tchTmp)) {
					lstrcpy(lpszFile, tchTmp);
				}

				if (PathIsRelative(lpszFile)) {
					PathCombine(tchTmp, g_wchWorkingDirectory, lpszFile);
					lstrcpy(lpszFile, tchTmp);
				}
			}
			ActivatePrevWindow(hwnd, lpszFile);
		}

		// Ask...
		else if (IDYES == MsgBoxAsk(MB_YESNO, IDS_ERR_PREVWINDISABLED)) {
			return false;
		}

		NP2HeapFree(lpFileArg);
		NP2HeapFree(lpSchemeArg);
		NP2HeapFree(lpMatchArg);
		NP2HeapFree(lpEncodingArg);
		return true;
	}
	return false;
}

//=============================================================================
//
// RelaunchMultiInst()
//
//
bool RelaunchMultiInst() noexcept {
	if (flagMultiFileArg == TripleBoolean_True && cFileList > 1) {
		const LPCWSTR lpCmdLine = GetCommandLine();
		LPWSTR lpCmdLineNew = HeapStrDupW(lpCmdLine);

		StrTab2Space(lpCmdLineNew);
		StrCpyEx(lpCmdLineNew + cchiFileList, L"");

		LPWSTR pwch = StrEnd(lpCmdLineNew) - 1;
		int i = 0;
		while (*pwch == L' ' || *pwch == L'-' || *pwch == L'+') {
			*pwch = L' ';
			pwch--;
			if (i++ > 1) {
				cchiFileList--;
			}
		}

		for (i = 0; i < cFileList; i++) {
			lstrcpy(lpCmdLineNew + cchiFileList, L" /n - ");
			lstrcat(lpCmdLineNew, lpFileList[i]);
			NP2HeapFree(lpFileList[i]);

			STARTUPINFO si;
			memset(&si, 0, sizeof(STARTUPINFO));
			si.cb = sizeof(STARTUPINFO);
			PROCESS_INFORMATION pi;
			memset(&pi, 0, sizeof(PROCESS_INFORMATION));

			if (CreateProcess(nullptr, lpCmdLineNew, nullptr, nullptr, FALSE, 0, nullptr, g_wchWorkingDirectory, &si, &pi)) {
				CloseHandle(pi.hProcess);
				CloseHandle(pi.hThread);
			}
		}

		NP2HeapFree(lpCmdLineNew);
		NP2HeapFree(lpFileArg);

		return true;
	}

	for (int i = 0; i < cFileList; i++) {
		NP2HeapFree(lpFileList[i]);
	}
	return false;
}

void GetRelaunchParameters(LPWSTR szParameters, LPCWSTR lpszFile, RelaunchOption option) noexcept {
	WCHAR tch[64];
	wsprintf(tch, L"-appid=\"%s\"", g_wchAppUserModelID);
	lstrcpy(szParameters, tch);

	wsprintf(tch, L" -sysmru=%i", (flagUseSystemMRU == TripleBoolean_True));
	lstrcat(szParameters, tch);

	if (option & RelaunchOption_NewWindow) {
		lstrcat(szParameters, L" -n");
	}

	WINDOWPLACEMENT wndpl;
	wndpl.length = sizeof(WINDOWPLACEMENT);
	GetWindowPlacement(hwndMain, &wndpl);

	HMONITOR hMonitor = MonitorFromRect(&wndpl.rcNormalPosition, MONITOR_DEFAULTTONEAREST);
	MONITORINFO mi;
	mi.cbSize = sizeof(mi);
	GetMonitorInfo(hMonitor, &mi);

	// offset new window position +10/+10
	int x = wndpl.rcNormalPosition.left + ((option & RelaunchOption_NewWindow)? 10 : 0);
	int y = wndpl.rcNormalPosition.top	+ ((option & RelaunchOption_NewWindow)? 10 : 0);
	const int cx = wndpl.rcNormalPosition.right - wndpl.rcNormalPosition.left;
	const int cy = wndpl.rcNormalPosition.bottom - wndpl.rcNormalPosition.top;

	// check if window fits monitor
	if ((x + cx) > mi.rcWork.right || (y + cy) > mi.rcWork.bottom) {
		x = mi.rcMonitor.left;
		y = mi.rcMonitor.top;
	}

	const BOOL imax = IsZoomed(hwndMain);
	wsprintf(tch, L" -pos %i,%i,%i,%i,%i", x, y, cx, cy, imax);
	lstrcat(szParameters, tch);

	if (!(option & RelaunchOption_EmptyWindow) && StrNotEmpty(lpszFile)) {
		// read only mode
		if (bReadOnlyMode) {
			lstrcat(szParameters, L" -ro");
		}

		// file encoding
		switch (iCurrentEncoding) {
		case CPI_DEFAULT:
			lstrcat(szParameters, L" -ansi");
			break;

		case CPI_UNICODE:
		case CPI_UNICODEBOM:
			lstrcat(szParameters, L" -utf16le");
			break;

		case CPI_UNICODEBE:
		case CPI_UNICODEBEBOM:
			lstrcat(szParameters, L" -utf16be");
			break;

		case CPI_UTF8:
			lstrcat(szParameters, L" -utf8");
			break;

		case CPI_UTF8SIGN:
			lstrcat(szParameters, L" -utf8sig");
			break;

		default: {
			const char *enc = mEncoding[iCurrentEncoding].pszParseNames;
			const char *sep = strchr(enc, ',');
			if (sep == nullptr) {
				break;
			}
			memset(tch, 0, sizeof(tch));
			MultiByteToWideChar(CP_UTF8, 0, enc, static_cast<int>(sep - enc), tch, COUNTOF(tch));
			lstrcat(szParameters, L" -e \"");
			lstrcat(szParameters, tch);
			lstrcat(szParameters, L"\"");
		}
		}

		// scheme
		switch (pLexCurrent->rid) {
		case NP2LEX_TEXTFILE:
			lstrcat(szParameters, L" -d");
			break;

		case NP2LEX_HTML:
			lstrcat(szParameters, L" -h");
			break;

		case NP2LEX_XML:
			lstrcat(szParameters, L" -x");
			break;

		default:
			lstrcat(szParameters, L" -s \"");
			lstrcat(szParameters, pLexCurrent->pszName);
			lstrcat(szParameters, L"\"");
			break;
		}

		// position
		const Sci_Position pos = SciCall_GetCurrentPos();
		if (pos > 0) {
			const Sci_Line line = SciCall_LineFromPosition(pos) + 1;
			const Sci_Position col = SciCall_GetColumn(pos, line - 1) + 1;
#if defined(_WIN64)
			WCHAR tchLn[32];
			WCHAR tchCol[32];
			PosToStr(line, tchLn);
			PosToStr(col, tchCol);
			wsprintf(tch, L" -G %s,%s", tchLn, tchCol);
#else
			wsprintf(tch, L" -G %d,%d", static_cast<int>(line), static_cast<int>(col));
#endif
			lstrcat(szParameters, tch);
		}

		WCHAR szFileName[MAX_PATH + 4];
		lstrcpy(szFileName, lpszFile);
		PathQuoteSpaces(szFileName);
		lstrcat(szParameters, L" ");
		lstrcat(szParameters, szFileName);
	}
}

//=============================================================================
//
// RelaunchElevated()
//
//
bool RelaunchElevated() {
	if (!IsVistaAndAbove() || fIsElevated || flagRelaunchElevated == RelaunchElevatedFlag_None || flagDisplayHelp) {
		return false;
	}
	{
		LPWSTR lpArg1;
		LPWSTR lpArg2;
		bool exit = true;

		if (flagRelaunchElevated == RelaunchElevatedFlag_Manual) {
			WCHAR tchFile[MAX_PATH];
			lstrcpy(tchFile, szCurFile);
			if (!FileSave(FileSaveFlag_Ask)) {
				return false;
			}

			exit = PathEqual(tchFile, szCurFile);
			constexpr size_t cmdSize = NP2_align_up(MAX_PATH, MEMORY_ALLOCATION_ALIGNMENT);
			lpArg1 = static_cast<LPWSTR>(NP2HeapAlloc(sizeof(WCHAR) * (cmdSize + 1024)));
			lpArg2 = lpArg1 + cmdSize;
			GetModuleFileName(nullptr, lpArg1, MAX_PATH);
			GetRelaunchParameters(lpArg2, tchFile, (exit ? RelaunchOption_None : RelaunchOption_NewWindow));
			exit = !IsDocumentModified();
		} else {
			const LPCWSTR lpCmdLine = GetCommandLine();
			size_t cmdSize = lstrlen(lpCmdLine);
			cmdSize = NP2_align_up(cmdSize + 1, MEMORY_ALLOCATION_ALIGNMENT);
			lpArg1 = static_cast<LPWSTR>(NP2HeapAlloc(cmdSize * sizeof(WCHAR) * 2));
			lpArg2 = lpArg1 + cmdSize;
			ExtractFirstArgument(lpCmdLine, lpArg1, lpArg2);
		}

		if (StrNotEmpty(lpArg1)) {
			SHELLEXECUTEINFO sei;
			memset(&sei, 0, sizeof(SHELLEXECUTEINFO));
			sei.cbSize = sizeof(SHELLEXECUTEINFO);
			sei.fMask = SEE_MASK_FLAG_NO_UI | SEE_MASK_NOASYNC | SEE_MASK_NOZONECHECKS;
			sei.hwnd = GetForegroundWindow();
			sei.lpVerb = L"runas";
			sei.lpFile = lpArg1;
			sei.lpParameters = lpArg2;
			sei.lpDirectory = g_wchWorkingDirectory;
			sei.nShow = SW_SHOWNORMAL;

			if (!ShellExecuteEx(&sei)) {
				exit = false;
			}
		} else {
			exit = false;
		}

		NP2HeapFree(lpArg1);
		return exit;
	}
}

//=============================================================================
//
// SnapToDefaultPos()
//
// Aligns Notepad5 to the default window position on the current screen
//
//
void SnapToDefaultPos(HWND hwnd) noexcept {
	RECT rcOld;
	GetWindowRect(hwnd, &rcOld);

	MONITORINFO mi;
	mi.cbSize = sizeof(mi);
	GetMonitorInfo(hCurrentMonitor, &mi);

	const int y = mi.rcWork.top + 16;
	const int cy = mi.rcWork.bottom - mi.rcWork.top - 32;
	const int cx = min<int>(mi.rcWork.right - mi.rcWork.left - 32, cy);
	int x = mi.rcWork.right - cx - 16;

	WINDOWPLACEMENT wndpl;
	wndpl.length = sizeof(WINDOWPLACEMENT);
	wndpl.flags = WPF_ASYNCWINDOWPLACEMENT;
	wndpl.showCmd = SW_RESTORE;

	wndpl.rcNormalPosition.left = x;
	wndpl.rcNormalPosition.top = y;
	wndpl.rcNormalPosition.right = x + cx;
	wndpl.rcNormalPosition.bottom = y + cy;

	if (EqualRect(&rcOld, &wndpl.rcNormalPosition)) {
		x = mi.rcWork.left + 16;
		wndpl.rcNormalPosition.left = x;
		wndpl.rcNormalPosition.right = x + cx;
	}

	if (GetDoAnimateMinimize()) {
		DrawAnimatedRects(hwnd, IDANI_CAPTION, &rcOld, &wndpl.rcNormalPosition);
		OffsetRect(&wndpl.rcNormalPosition, mi.rcMonitor.left - mi.rcWork.left, mi.rcMonitor.top - mi.rcWork.top);
	}

	SetWindowPlacement(hwnd, &wndpl);
}

//=============================================================================
//
// ShowNotifyIcon()
//
//
void ShowNotifyIcon(HWND hwnd, bool bAdd) noexcept {
	if (bAdd && (hTrayIcon == nullptr || uTrayIconDPI != g_uCurrentDPI)) {
		if (hTrayIcon) {
			DestroyIcon(hTrayIcon);
			hTrayIcon = nullptr;
		}
		uTrayIconDPI = g_uCurrentDPI;
#if _WIN32_WINNT >= _WIN32_WINNT_VISTA
		LoadIconMetric(g_exeInstance, MAKEINTRESOURCE(IDR_MAINWND), LIM_SMALL, &hTrayIcon);
#else
		const int size = SystemMetricsForDpi(SM_CXSMICON, uTrayIconDPI);
		hTrayIcon = static_cast<HICON>(LoadImage(g_exeInstance, MAKEINTRESOURCE(IDR_MAINWND), IMAGE_ICON, size, size, LR_DEFAULTCOLOR));
#endif
	}

	NOTIFYICONDATA nid;
	memset(&nid, 0, sizeof(NOTIFYICONDATA));
	nid.cbSize = sizeof(NOTIFYICONDATA);
	nid.hWnd = hwnd;
	nid.uID = 0;
	nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
	nid.uCallbackMessage = APPM_TRAYMESSAGE;
	nid.hIcon = hTrayIcon;
	lstrcpy(nid.szTip, WC_Notepad5);
	Shell_NotifyIcon(bAdd ? NIM_ADD : NIM_DELETE, &nid);
}

//=============================================================================
//
// SetNotifyIconTitle()
//
//
void SetNotifyIconTitle(HWND hwnd) noexcept {
	NOTIFYICONDATA nid;
	memset(&nid, 0, sizeof(NOTIFYICONDATA));
	nid.cbSize = sizeof(NOTIFYICONDATA);
	nid.hWnd = hwnd;
	nid.uID = 0;
	nid.uFlags = NIF_TIP;

	WCHAR tchTitle[128];
	if (StrNotEmpty(szTitleExcerpt)) {
		WCHAR tchFormat[32];
		FormatString(tchTitle, tchFormat, IDS_TITLEEXCERPT, szTitleExcerpt);
	} else if (StrNotEmpty(szCurFile)) {
		SHFILEINFO shfi;
		SHGetFileInfo2(szCurFile, 0, &shfi, sizeof(SHFILEINFO), SHGFI_DISPLAYNAME);
		PathCompactPathEx(tchTitle, shfi.szDisplayName, COUNTOF(tchTitle) - 4, 0);
	} else {
		GetString(IDS_UNTITLED, tchTitle, COUNTOF(tchTitle) - 4);
	}

	if (IsDocumentModified()) {
		StrCpyEx(nid.szTip, L"* ");
	}
	StrCatBuff(nid.szTip, tchTitle, COUNTOF(nid.szTip));
	Shell_NotifyIcon(NIM_MODIFY, &nid);
}

NP2_noinline
void ShowNotificationA(WPARAM notifyPos, LPCSTR lpszText) noexcept {
	callTipInfo.type = CallTipType_Notification;
	SciCall_CallTipSetBack(callTipInfo.backColor);
	SciCall_CallTipSetFore(callTipInfo.foreColor);
	SciCall_CallTipUseStyle(CallTipTabWidthNotification);
	SciCall_ShowNotification(notifyPos, lpszText);
}

NP2_noinline
void ShowNotificationW(WPARAM notifyPos, LPCWSTR lpszText) noexcept {
	const int cpEdit = SciCall_GetCodePage();
	const int wchLen = lstrlen(lpszText);
	const int cchLen = wchLen*kMaxMultiByteCount + 1;
	char *cchText = static_cast<char *>(NP2HeapAlloc(cchLen));
	WideCharToMultiByte(cpEdit, 0, lpszText, -1, cchText, cchLen, nullptr, nullptr);
	ShowNotificationA(notifyPos, cchText);
	NP2HeapFree(cchText);
}

NP2_noinline
void ShowNotificationMessage(WPARAM notifyPos, UINT uidMessage, ...) noexcept {
	WCHAR wchFormat[1024];
	WCHAR wchMessage[1024];
	wchFormat[0] = L'\0';
	wchMessage[0] = L'\0';
	GetString(uidMessage, wchFormat, COUNTOF(wchFormat));

	va_list va;
	va_start(va, uidMessage);
	wvsprintf(wchMessage, wchFormat, va);
	va_end(va);

	const int cpEdit = SciCall_GetCodePage();
	wchFormat[0] = L'\0';
	char * const lpszText = reinterpret_cast<char *>(wchFormat);
	WideCharToMultiByte(cpEdit, 0, wchMessage, -1, lpszText, COUNTOF(wchFormat)*sizeof(WCHAR), nullptr, nullptr);
	ShowNotificationA(notifyPos, lpszText);
}

//=============================================================================
//
// InstallFileWatching()
//
//
NP2_noinline
void InstallFileWatching(bool terminate) noexcept {
	terminate = terminate || iFileWatchingMode == FileWatchingMode_None || StrIsEmpty(szCurFile);
	// Terminate
	if (bRunningWatch) {
		if (hChangeHandle) {
			FindCloseChangeNotification(hChangeHandle);
			hChangeHandle = nullptr;
		}
		if (terminate) {
			KillTimer(nullptr, ID_WATCHTIMER);
		}
	}

	dwChangeNotifyTime = 0;
	bRunningWatch = !terminate;
	if (bRunningWatch) {
		// Install
		SetTimer(nullptr, ID_WATCHTIMER, dwFileCheckInterval, WatchTimerProc);

		WCHAR tchDirectory[MAX_PATH];
		lstrcpy(tchDirectory, szCurFile);
		PathRemoveFileSpec(tchDirectory);

		// Save data of current file
		WIN32_FILE_ATTRIBUTE_DATA data;
		if (GetFileAttributesEx(szCurFile, GetFileExInfoStandard, &data)) {
			memcpy(&fdCurFile, &data.ftLastWriteTime, sizeof(fdCurFile));
		} else {
			memset(&fdCurFile, 0, sizeof(fdCurFile));
		}

		if ((iFileWatchingOption & FileWatchingOption_LogFile) == FileWatchingOption_None) {
			hChangeHandle = FindFirstChangeNotification(tchDirectory, FALSE,
						FILE_NOTIFY_CHANGE_FILE_NAME	| \
						FILE_NOTIFY_CHANGE_DIR_NAME		| \
						FILE_NOTIFY_CHANGE_ATTRIBUTES	| \
						FILE_NOTIFY_CHANGE_SIZE			| \
						FILE_NOTIFY_CHANGE_LAST_WRITE);
			if (hChangeHandle == INVALID_HANDLE_VALUE) {
				hChangeHandle = nullptr;
			}
		}
	}
}

static inline bool IsCurrentFileChangedOutsideApp() noexcept {
	// Check if the file has been changed
	WIN32_FILE_ATTRIBUTE_DATA fdUpdated;
	if (!GetFileAttributesEx(szCurFile, GetFileExInfoStandard, &fdUpdated)) {
		// The current file has been removed
		return true;
	}

	const bool changed = memcmp(&fdCurFile, &fdUpdated.ftLastWriteTime, sizeof(fdCurFile)) != 0;
	return changed;
}

static void CheckCurrentFileChangedOutsideApp() noexcept {
	// Check if the changes affect the current file
	if (IsCurrentFileChangedOutsideApp()) {
		// Shutdown current watching and give control to main window
		if (hChangeHandle) {
			FindCloseChangeNotification(hChangeHandle);
			hChangeHandle = nullptr;
		}
		if (iFileWatchingMode == FileWatchingMode_AutoReload) {
			bRunningWatch = true;
			dwChangeNotifyTime = GetTickCount();
		} else {
			KillTimer(nullptr, ID_WATCHTIMER);
			bRunningWatch = false;
			dwChangeNotifyTime = 0;
			SendMessage(hwndMain, APPM_CHANGENOTIFY, 0, 0);
		}
	} else if (hChangeHandle) {
		FindNextChangeNotification(hChangeHandle);
	}
}

//=============================================================================
//
// WatchTimerProc()
//
//
void CALLBACK WatchTimerProc(HWND hwnd, UINT uMsg, UINT_PTR idEvent, DWORD dwTime) noexcept {
	UNREFERENCED_PARAMETER(hwnd);
	UNREFERENCED_PARAMETER(uMsg);
	UNREFERENCED_PARAMETER(idEvent);
	UNREFERENCED_PARAMETER(dwTime);

	if (bRunningWatch) {
		if (dwChangeNotifyTime > 0 && GetTickCount() - dwChangeNotifyTime > dwAutoReloadTimeout) {
			if (hChangeHandle) {
				FindCloseChangeNotification(hChangeHandle);
				hChangeHandle = nullptr;
			}
			KillTimer(nullptr, ID_WATCHTIMER);
			bRunningWatch = false;
			dwChangeNotifyTime = 0;
			SendMessage(hwndMain, APPM_CHANGENOTIFY, 0, 0);
		}
		// Check Change Notification Handle
		// TODO: notification not fired for continuously updated file
		else if (hChangeHandle) {
			if (WAIT_OBJECT_0 == WaitForSingleObject(hChangeHandle, 0)) {
				CheckCurrentFileChangedOutsideApp();
			}
		}
		// polling, not very efficient but useful for watching continuously updated file
		else if (iFileWatchingOption & FileWatchingOption_LogFile) {
			if (dwChangeNotifyTime == 0) {
				CheckCurrentFileChangedOutsideApp();
			}
		}
	}
}

//=============================================================================
//
// PasteBoardTimer()
//
//
void CALLBACK PasteBoardTimer(HWND hwnd, UINT uMsg, UINT_PTR idEvent, DWORD dwTime) noexcept {
	UNREFERENCED_PARAMETER(hwnd);
	UNREFERENCED_PARAMETER(uMsg);
	UNREFERENCED_PARAMETER(idEvent);
	UNREFERENCED_PARAMETER(dwTime);

	if (dwLastCopyTime > 0 && GetTickCount() - dwLastCopyTime > 200) {
		const DWORD sequence = GetClipboardSequenceNumber();
		if (sequence == dwClipboardSequenceNumber) {
			dwLastCopyTime = 0;
			return;
		}
		dwClipboardSequenceNumber = sequence;
		if (SciCall_CanPaste()) {
			const bool back = autoCompletionConfig.bIndentText;
			autoCompletionConfig.bIndentText = false;
			SciCall_DocumentEnd();
			SciCall_BeginUndoAction();
			if (SciCall_GetLength() != 0) {
				SciCall_NewLine();
			}
			SciCall_Paste(false);
			const Sci_Position length = SciCall_GetLength();
			const int ch = SciCall_GetCharAt(length - 1);
			if (!IsEOLChar(ch)) {
				SciCall_NewLine();
			}
			SciCall_EndUndoAction();
			EditEnsureSelectionVisible();
			autoCompletionConfig.bIndentText = back;
		}

		dwLastCopyTime = 0;
	}
}

void AutoSave_Start(bool reset) noexcept {
	if ((iAutoSaveOption & AutoSaveOption_Periodic) && dwAutoSavePeriod != 0) {
		if (reset || !bAutoSaveTimerSet) {
			bAutoSaveTimerSet = true;
			SetTimer(hwndMain, ID_AUTOSAVETIMER, dwAutoSavePeriod, nullptr);
		}
		return;
	}
	if (bAutoSaveTimerSet) {
		bAutoSaveTimerSet = false;
		KillTimer(hwndMain, ID_AUTOSAVETIMER);
	}
}

void AutoSave_Stop(BOOL keepBackup) noexcept {
	dwCurrentDocReversion = 0;
	dwLastSavedDocReversion = 0;
	if (bAutoSaveTimerSet) {
		bAutoSaveTimerSet = false;
		KillTimer(hwndMain, ID_AUTOSAVETIMER);
	}
	if (autoSaveCount) {
		keepBackup |= iAutoSaveOption & AutoSaveOption_ManuallyDelete;
		for (int i = 0; i < autoSaveCount; i++) {
			LPWSTR path = autoSavePathList[i];
			if (path) {
				if (!keepBackup) {
					DeleteFile(path);
				}
				NP2HeapFree(path);
			}
		}

		autoSaveCount = 0;
		memset(AsVoidPointer(autoSavePathList), 0, sizeof(LPWSTR) * AllAutoSaveCount);
	}
}

LPCWSTR AutoSave_GetDefaultFolder() noexcept {
	LPWSTR szFolder = szAutoSaveFolder;
	if (StrIsEmpty(szFolder)) {
		WCHAR szBase[MAX_PATH];
		// %LOCALAPPDATA%\Notepad5, or the program folder in portable mode
		if (GetAppDataFolder(szBase, COUNTOF(szBase))) {
			lstrcpy(szFolder, szBase);
		} else {
			GetModuleFileName(nullptr, szFolder, MAX_PATH);
			PathRemoveFileSpec(szFolder);
		}
		PathAppend(szFolder, L"AutoSave");
	}

	const DWORD dwFileAttributes = GetFileAttributes(szFolder);
	if (dwFileAttributes == INVALID_FILE_ATTRIBUTES) {
		SHCreateDirectoryEx(nullptr, szFolder, nullptr);
	}
	return szFolder;
}

void AutoSave_DoWork(FileSaveFlag saveFlag) noexcept {
	if (!(saveFlag & FileSaveFlag_SaveAlways) && (!IsDocumentModified() || dwCurrentDocReversion == dwLastSavedDocReversion)) {
		return;
	}

	const DWORD cbData = static_cast<DWORD>(SciCall_GetLength());
	if (cbData == 0) {
		return;
	}

	const bool Untitled = StrIsEmpty(szCurFile);
	if (!Untitled && saveFlag == FileSaveFlag_Default && (iAutoSaveOption & AutoSaveOption_OverwriteCurrent)) {
		// overwrite current file
		EditFileIOStatus status{};
		status.iEncoding = iCurrentEncoding;
		status.iEOLMode = iCurrentEOLMode;
		if (EditSaveFile(szCurFile, FileSaveFlag_EndSession, status)) {
			dwLastSavedDocReversion = dwCurrentDocReversion;
			InstallFileWatching(false);
			return;
		}
	}

	WCHAR tchPath[MAX_PATH + 40];
	LPCWSTR extension = L".bak";
	if (Untitled) {
		lstrcpy(tchPath, L"Untitled");
	} else {
		lstrcpy(tchPath, szCurFile);
		LPWSTR lpszExt = StrChr(tchPath, L'.'); // address for first file extension
		if (lpszExt) {
			extension = lpszExt;
		}
	}

	// add timestamp + pid unique suffix
	WCHAR suffix[MAX_PATH + 60];
	int metaLen = 0;
	const UINT pid = GetCurrentProcessId();
	SYSTEMTIME lt;
	GetLocalTime(&lt);
	//printf("%u AutoSave at %02d:%02d:%02d.%03d\n", pid, lt.wHour, lt.wMinute, lt.wSecond, lt.wMilliseconds);
	wsprintf(suffix, L" %04d%02d%02d %02d%02d%02d %03d%u%s",
		lt.wYear, lt.wMonth, lt.wDay,
		lt.wHour, lt.wMinute, lt.wSecond,
		lt.wMilliseconds, pid, extension);
	if (saveFlag == FileSaveFlag_SaveAlways) { // omit millisecond & pid for save backup
		LPWSTR lpsz = StrRChr(suffix, nullptr, L' ');
		lstrcpy(lpsz, extension);
	}
	lstrcat(tchPath, suffix);

	// TODO: check free space with GetDiskFreeSpaceExW()
	HANDLE hFile = INVALID_HANDLE_VALUE;
	if (!Untitled) {
		// try to save backup in the same folder as current file
		hFile = CreateFile(tchPath,
						   GENERIC_READ | GENERIC_WRITE,
						   FILE_SHARE_READ | FILE_SHARE_WRITE,
						   nullptr, CREATE_NEW,
						   FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH,
						   nullptr);
		dwLastIOError = GetLastError();
	}
	if (hFile == INVALID_HANDLE_VALUE) {
		// save backup in AutoSave folder
		if (Untitled) {
			lstrcpy(suffix, tchPath);
		} else {
			metaLen = 1;
			lstrcpy(suffix, PathFindFileName(tchPath));
		}

		LPCWSTR szFolder = AutoSave_GetDefaultFolder();
		PathCombine(tchPath, szFolder, suffix);
		hFile = CreateFile(tchPath,
						   GENERIC_READ | GENERIC_WRITE,
						   FILE_SHARE_READ | FILE_SHARE_WRITE,
						   nullptr, CREATE_NEW,
						   FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH,
						   nullptr);
		dwLastIOError = GetLastError();
	}
	if (hFile == INVALID_HANDLE_VALUE) {
		return;
	}

	DWORD length = cbData + COUNTOF(suffix)*kMaxMultiByteCount + 1;
	char *lpData = static_cast<char *>(NP2HeapAlloc(length));
	if (metaLen) {
		lstrcpy(suffix, L"AutoSave for ");
		lstrcat(suffix, szCurFile);
		metaLen = lstrlen(suffix);
		const UINT cpEdit = (iCurrentEncoding == CPI_DEFAULT) ? CP_ACP : CP_UTF8;
		metaLen = WideCharToMultiByte(cpEdit, 0, suffix, metaLen, lpData, length, nullptr, nullptr);
		switch (iCurrentEOLMode) {
		default: // SC_EOL_CRLF
			lpData[metaLen++] = '\r';
			lpData[metaLen++] = '\n';
			break;
		case SC_EOL_LF:
			lpData[metaLen++] = '\n';
			break;
		case SC_EOL_CR:
			lpData[metaLen++] = '\r';
			break;
		}
	}

	SciCall_GetText(cbData, lpData + metaLen);
	SetEndOfFile(hFile);
	// no encoding conversion, always saved in UTF-8 or ANSI encoding
	const BOOL bWriteSuccess = WriteFile(hFile, lpData, cbData + metaLen, &length, nullptr);
	dwLastIOError = GetLastError();
	CloseHandle(hFile);
	NP2HeapFree(lpData);

	if (bWriteSuccess) {
		if (saveFlag & (FileSaveFlag_SaveAlways | FileSaveFlag_SaveAs)) {
			dwLastSavedDocReversion = dwCurrentDocReversion;
			return; // treat "Save Backup" as "Save As" with generated file name
		}
		if (!(saveFlag & FileSaveFlag_SaveCopy) && autoSaveCount == MaxAutoSaveCount) {
			// delete oldest backup
			LPWSTR old = autoSavePathList[0];
			if (old) {
				if (!(iAutoSaveOption & AutoSaveOption_ManuallyDelete)) {
					DeleteFile(old);
				}
				NP2HeapFree(old);
			}
			memmove(AsVoidPointer(autoSavePathList), AsVoidPointer(autoSavePathList + 1), (AllAutoSaveCount - 1) * sizeof(LPWSTR));
			autoSavePathList[AllAutoSaveCount - 1] = nullptr;
			--autoSaveCount;
		}

		autoSavePathList[autoSaveCount++] = HeapStrDupW(tchPath);
		dwLastSavedDocReversion = dwCurrentDocReversion;
	} else {
		DeleteFile(tchPath);
	}
}


//=============================================================================
//
// Crash recovery (P0-4)
//
// While the program runs, every dirty tab is snapshotted into
// %LOCALAPPDATA%\Notepad5\Recover.  A marker file named after the process id
// says the session is alive, so a marker still there on the next start means
// the program died without reaching WM_DESTROY, and the snapshots are offered
// back.  A clean exit removes both the marker and this process snapshots.
//
//=============================================================================
#define NP2_RECOVER_PERIOD	30000	// snapshot interval in ms
#define NP2_RECOVER_MAX		16		// documents offered in one recovery

static bool bRecoverSession = false;
static int iRecoverSnapTab = -1;
static DWORD dwRecoverSnapReversion = 0;

static LPCWSTR Recover_GetFolder() noexcept {
	static WCHAR szFolder[MAX_PATH];
	if (StrIsEmpty(szFolder)) {
		WCHAR szParent[MAX_PATH];
		lstrcpyn(szParent, AutoSave_GetDefaultFolder(), COUNTOF(szParent));
		PathRemoveFileSpec(szParent);
		PathCombine(szFolder, szParent, L"Recover");
	}
	const DWORD dwFileAttributes = GetFileAttributes(szFolder);
	if (dwFileAttributes == INVALID_FILE_ATTRIBUTES) {
		SHCreateDirectoryEx(nullptr, szFolder, nullptr);
	}
	return szFolder;
}

static void Recover_PathFor(UINT pid, int iTab, LPCWSTR pszExt, LPWSTR pszPath, int cchPath) noexcept {
	UNREFERENCED_PARAMETER(cchPath);
	WCHAR tchName[64];
	wsprintf(tchName, L"%u_%d%s", pid, iTab, pszExt);
	PathCombine(pszPath, Recover_GetFolder(), tchName);
}

static void Recover_DeleteTabFiles(UINT pid, int iTab) noexcept {
	WCHAR tchPath[MAX_PATH];
	for (int i = 0; i < 2; i++) {
		Recover_PathFor(pid, iTab, (i == 0) ? L".bin" : L".meta", tchPath, COUNTOF(tchPath));
		SetFileAttributes(tchPath, FILE_ATTRIBUTE_NORMAL);
		DeleteFile(tchPath);
	}
}

static bool Recover_WriteFile(LPCWSTR pszPath, const void *pData, size_t cbData) noexcept {
	HANDLE hFile = CreateFile(pszPath, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
		FILE_ATTRIBUTE_HIDDEN, nullptr);
	if (hFile == INVALID_HANDLE_VALUE) {
		return false;
	}
	DWORD cbWritten = 0;
	const BOOL bSuccess = (cbData > 0)
		? WriteFile(hFile, pData, static_cast<DWORD>(cbData), &cbWritten, nullptr)
		: TRUE;
	CloseHandle(hFile);
	return bSuccess == TRUE;
}

static char *Recover_ReadFile(LPCWSTR pszPath, DWORD *pcbData) noexcept {
	*pcbData = 0;
	HANDLE hFile = CreateFile(pszPath, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
		nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (hFile == INVALID_HANDLE_VALUE) {
		return nullptr;
	}
	const DWORD cbFile = GetFileSize(hFile, nullptr);
	if (cbFile == INVALID_FILE_SIZE || cbFile == 0) {
		CloseHandle(hFile);
		return nullptr;
	}
	char *pszData = static_cast<char *>(NP2HeapAlloc(static_cast<size_t>(cbFile) + 1));
	DWORD cbRead = 0;
	if (pszData == nullptr || !ReadFile(hFile, pszData, cbFile, &cbRead, nullptr)) {
		NP2HeapFree(pszData);
		CloseHandle(hFile);
		return nullptr;
	}
	pszData[cbRead] = '\0';
	*pcbData = cbRead;
	CloseHandle(hFile);
	return pszData;
}

// document text as UTF-8, whatever code page the document currently uses
static char *Recover_GetTextUtf8(DWORD *pcbData) noexcept {
	*pcbData = 0;
	const DWORD cbData = static_cast<DWORD>(SciCall_GetLength());
	if (cbData == 0) {
		return nullptr;
	}
	char *pszRaw = static_cast<char *>(NP2HeapAlloc(static_cast<size_t>(cbData) + 1));
	if (pszRaw == nullptr) {
		return nullptr;
	}
	SciCall_GetText(cbData + 1, pszRaw);
	pszRaw[cbData] = '\0';
	const int iCp = SciCall_GetCodePage();
	if (iCp == SC_CP_UTF8 || iCp == 0) {
		*pcbData = cbData;
		return pszRaw;
	}
	const int cchWide = MultiByteToWideChar(iCp, 0, pszRaw, cbData, nullptr, 0);
	if (cchWide <= 0) {
		*pcbData = cbData;	// unknown code page, keep the bytes as they are
		return pszRaw;
	}
	LPWSTR pszWide = static_cast<LPWSTR>(NP2HeapAlloc((static_cast<size_t>(cchWide) + 1) * sizeof(WCHAR)));
	if (pszWide == nullptr) {
		*pcbData = cbData;
		return pszRaw;
	}
	MultiByteToWideChar(iCp, 0, pszRaw, cbData, pszWide, cchWide);
	const int cbUtf8 = WideCharToMultiByte(CP_UTF8, 0, pszWide, cchWide, nullptr, 0, nullptr, nullptr);
	char *pszUtf8 = static_cast<char *>(NP2HeapAlloc(static_cast<size_t>(cbUtf8) + 1));
	if (pszUtf8 != nullptr) {
		WideCharToMultiByte(CP_UTF8, 0, pszWide, cchWide, pszUtf8, cbUtf8, nullptr, nullptr);
		pszUtf8[cbUtf8] = '\0';
		*pcbData = cbUtf8;
	} else {
		*pcbData = cbData;
		pszUtf8 = pszRaw;
		NP2HeapFree(pszWide);
		return pszUtf8;
	}
	NP2HeapFree(pszWide);
	NP2HeapFree(pszRaw);
	return pszUtf8;
}

static bool Recover_IsProcessAlive(UINT pid) noexcept {
	if (pid == 0) {
		return false;
	}
	HANDLE hProcess = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
	if (hProcess == nullptr) {
		// access denied still means the process exists
		return GetLastError() == ERROR_ACCESS_DENIED;
	}
	DWORD dwExitCode = 0;
	const bool bAlive = GetExitCodeProcess(hProcess, &dwExitCode) && dwExitCode == STILL_ACTIVE;
	CloseHandle(hProcess);
	return bAlive;
}

// process id is the leading number of the snapshot file name
static UINT Recover_ParsePid(LPCWSTR pszName) noexcept {
	UINT pid = 0;
	for (int i = 0; pszName[i] >= L'0' && pszName[i] <= L'9'; i++) {
		pid = pid * 10 + static_cast<UINT>(pszName[i] - L'0');
	}
	return pid;
}

void Recover_StartSession() noexcept {
	const UINT pid = GetCurrentProcessId();
	WCHAR tchPath[MAX_PATH];
	WCHAR tchName[32];
	wsprintf(tchName, L"%u.mark", pid);
	PathCombine(tchPath, Recover_GetFolder(), tchName);
	Recover_WriteFile(tchPath, "1", 1);
	bRecoverSession = true;
	SetTimer(hwndMain, ID_RECOVERTIMER, NP2_RECOVER_PERIOD, nullptr);
}

void Recover_EndSession() noexcept {
	if (!bRecoverSession) {
		return;
	}
	bRecoverSession = false;
	KillTimer(hwndMain, ID_RECOVERTIMER);
	const UINT pid = GetCurrentProcessId();
	WCHAR tchPath[MAX_PATH];
	WCHAR tchName[32];
	wsprintf(tchName, L"%u.mark", pid);
	PathCombine(tchPath, Recover_GetFolder(), tchName);
	SetFileAttributes(tchPath, FILE_ATTRIBUTE_NORMAL);
	DeleteFile(tchPath);
	for (int i = 0; i < 2; i++) {
		WCHAR tchPattern[MAX_PATH];
		wsprintf(tchName, L"%u_*.%s", pid, (i == 0) ? L"bin" : L"meta");
		PathCombine(tchPattern, Recover_GetFolder(), tchName);
		WIN32_FIND_DATA fd{};
		HANDLE hFind = FindFirstFile(tchPattern, &fd);
		if (hFind == INVALID_HANDLE_VALUE) {
			continue;
		}
		do {
			WCHAR tchFull[MAX_PATH];
			PathCombine(tchFull, Recover_GetFolder(), fd.cFileName);
			SetFileAttributes(tchFull, FILE_ATTRIBUTE_NORMAL);
			DeleteFile(tchFull);
		} while (FindNextFile(hFind, &fd));
		FindClose(hFind);
	}
}

void Recover_SnapshotActive() noexcept {
	if (!bRecoverSession || s_iTabCount == 0) {
		return;
	}
	const int iTab = s_iTabActive;
	const UINT pid = GetCurrentProcessId();
	const DWORD cbData = static_cast<DWORD>(SciCall_GetLength());
	// a saved or empty document has nothing worth restoring
	if (!IsDocumentModified() || cbData == 0) {
		Recover_DeleteTabFiles(pid, iTab);
		return;
	}
	// skip the write when nothing changed since the last snapshot of this tab
	if (iTab == iRecoverSnapTab && dwCurrentDocReversion == dwRecoverSnapReversion) {
		return;
	}
	DWORD cbUtf8 = 0;
	char *pszData = Recover_GetTextUtf8(&cbUtf8);
	if (pszData == nullptr) {
		return;
	}
	WCHAR tchBin[MAX_PATH];
	WCHAR tchMeta[MAX_PATH];
	Recover_PathFor(pid, iTab, L".bin", tchBin, COUNTOF(tchBin));
	Recover_PathFor(pid, iTab, L".meta", tchMeta, COUNTOF(tchMeta));
	if (Recover_WriteFile(tchBin, pszData, cbUtf8)) {
		// the original path travels beside the text, as UTF-16
		Recover_WriteFile(tchMeta, szCurFile, (lstrlen(szCurFile) + 1) * sizeof(WCHAR));
		iRecoverSnapTab = iTab;
		dwRecoverSnapReversion = dwCurrentDocReversion;
	}
	NP2HeapFree(pszData);
}

static void Recover_DeletePidFiles(UINT pid) noexcept {
	WCHAR tchName[32];
	WCHAR tchPath[MAX_PATH];
	for (int i = 0; i < 3; i++) {
		WCHAR tchPattern[MAX_PATH];
		LPCWSTR pszExt = (i == 0) ? L"mark" : ((i == 1) ? L"bin" : L"meta");
		wsprintf(tchName, L"%u%s%s", pid, (i == 0) ? L"." : L"_*.", pszExt);
		PathCombine(tchPattern, Recover_GetFolder(), tchName);
		WIN32_FIND_DATA fd{};
		HANDLE hFind = FindFirstFile(tchPattern, &fd);
		if (hFind == INVALID_HANDLE_VALUE) {
			continue;
		}
		do {
			PathCombine(tchPath, Recover_GetFolder(), fd.cFileName);
			SetFileAttributes(tchPath, FILE_ATTRIBUTE_NORMAL);
			DeleteFile(tchPath);
		} while (FindNextFile(hFind, &fd));
		FindClose(hFind);
	}
}

// load one snapshot into a tab, keeping the original path and the dirty flag
static bool Recover_RestoreItem(LPCWSTR pszBin, LPCWSTR pszOrig) noexcept {
	DWORD cbData = 0;
	char *pszData = Recover_ReadFile(pszBin, &cbData);
	if (pszData == nullptr) {
		return false;
	}
	WCHAR tchTemp[MAX_PATH];
	PathCombine(tchTemp, Recover_GetFolder(), L"restore.tmp.txt");
	// a byte order mark makes the loader pick UTF-8 without guessing
	static const char bom[3] = { '\xEF', '\xBB', '\xBF' };
	HANDLE hFile = CreateFile(tchTemp, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
		FILE_ATTRIBUTE_NORMAL, nullptr);
	bool bWritten = false;
	if (hFile != INVALID_HANDLE_VALUE) {
		DWORD cbWritten = 0;
		bWritten = WriteFile(hFile, bom, 3, &cbWritten, nullptr)
			&& WriteFile(hFile, pszData, cbData, &cbWritten, nullptr)
			&& cbWritten == cbData;
		CloseHandle(hFile);
	}
	NP2HeapFree(pszData);
	if (!bWritten) {
		return false;
	}
	const bool bLoaded = FileLoad(FileLoadFlag_Default, tchTemp);
	if (bLoaded) {
		lstrcpyn(szCurFile, pszOrig, COUNTOF(szCurFile));
		SetDlgItemText(hwndMain, IDC_FILENAME, szCurFile);
		Style_SetLexerFromFile(szCurFile);
		// recovered text is not in the file yet, so the tab must ask to be saved
		bDocumentModified = true;
		UpdateDocumentModificationStatus();
		TabSaveState();
		UpdateWindowTitle();
		TabUpdateLabels();
	}
	SetFileAttributes(tchTemp, FILE_ATTRIBUTE_NORMAL);
	DeleteFile(tchTemp);
	return bLoaded;
}

void Recover_RestoreSession() noexcept {
	WCHAR tchPattern[MAX_PATH];
	PathCombine(tchPattern, Recover_GetFolder(), L"*.meta");
	WIN32_FIND_DATA fd{};
	HANDLE hFind = FindFirstFile(tchPattern, &fd);
	if (hFind == INVALID_HANDLE_VALUE) {
		return;
	}
	static WCHAR s_tchBin[NP2_RECOVER_MAX][MAX_PATH];
	static WCHAR s_tchOrig[NP2_RECOVER_MAX][MAX_PATH];
	static UINT s_rgPid[NP2_RECOVER_MAX];
	int cItems = 0;
	int cPids = 0;
	do {
		if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0 || cItems >= NP2_RECOVER_MAX) {
			continue;
		}
		const UINT pid = Recover_ParsePid(fd.cFileName);
		if (pid == 0 || Recover_IsProcessAlive(pid)) {
			continue;	// another instance is still running
		}
		WCHAR tchMeta[MAX_PATH];
		WCHAR tchBin[MAX_PATH];
		PathCombine(tchMeta, Recover_GetFolder(), fd.cFileName);
		lstrcpyn(tchBin, tchMeta, COUNTOF(tchBin));
		// swap the extension: <pid>_<tab>.meta -> <pid>_<tab>.bin
		LPWSTR pszDot = PathFindExtension(tchBin);
		if (!StrIsEmpty(pszDot)) {
			lstrcpy(pszDot, L".bin");
		}
		if (GetFileAttributes(tchBin) == INVALID_FILE_ATTRIBUTES) {
			continue;
		}
		DWORD cbMeta = 0;
		WCHAR *pszOrig = reinterpret_cast<WCHAR *>(Recover_ReadFile(tchMeta, &cbMeta));
		if (pszOrig == nullptr) {
			continue;
		}
		lstrcpyn(s_tchOrig[cItems], pszOrig, COUNTOF(s_tchOrig[cItems]));
		NP2HeapFree(pszOrig);
		lstrcpyn(s_tchBin[cItems], tchBin, COUNTOF(s_tchBin[cItems]));
		int k = 0;
		while (k < cPids && s_rgPid[k] != pid) {
			k++;
		}
		if (k == cPids && cPids < NP2_RECOVER_MAX) {
			s_rgPid[cPids++] = pid;
		}
		cItems++;
	} while (FindNextFile(hFind, &fd));
	FindClose(hFind);

	if (cItems > 0) {
		WCHAR tchFormat[512] = L"Notepad5 did not shut down normally.\n%d unsaved document snapshot(s) were kept.\n\nRestore them now?";
		GetString(IDS_RECOVER_PROMPT, tchFormat, COUNTOF(tchFormat));
		WCHAR tchMessage[640];
		wsprintf(tchMessage, tchFormat, cItems);
		const int iAnswer = MessageBox(hwndMain, tchMessage, WC_Notepad5,
			MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON1);
		if (iAnswer == IDYES) {
			for (int i = 0; i < cItems; i++) {
				Recover_RestoreItem(s_tchBin[i], s_tchOrig[i]);
			}
		}
	}
	// the snapshots are consumed either way, a stale one would only ask again
	for (int i = 0; i < cPids; i++) {
		Recover_DeletePidFiles(s_rgPid[i]);
	}
}


//=============================================================================
//
// Session restore (P0-3)
//
// The window geometry is already kept in the settings by SaveWindowPosition(),
// this adds the open documents, the active tab and the docked panes, so the
// next start looks like the one that was just closed.  Unsaved content has to
// survive a restart like Sublime Text, so dirty and untitled tabs store their
// text in Session\tab_<n>.bin and come back modified; clean tabs are listed
// by path only and are loaded from disk again.
//
//=============================================================================
static void Session_GetFolderPath(LPWSTR pszFolder, int cchFolder) noexcept {
	lstrcpyn(pszFolder, AutoSave_GetDefaultFolder(), cchFolder);
	PathRemoveFileSpec(pszFolder);
	PathCombine(pszFolder, pszFolder, L"Session");
	const DWORD dwFileAttributes = GetFileAttributes(pszFolder);
	if (dwFileAttributes == INVALID_FILE_ATTRIBUTES) {
		SHCreateDirectoryEx(nullptr, pszFolder, nullptr);
	}
}

static void Session_GetBinPath(LPWSTR pszPath, int cchPath, LPCWSTR pszFolder, int iIndex) noexcept {
	UNREFERENCED_PARAMETER(cchPath);
	WCHAR tchName[32];
	wsprintf(tchName, L"tab_%d.bin", iIndex);
	PathCombine(pszPath, pszFolder, tchName);
}

static void Session_DeleteFile(LPCWSTR pszPath) noexcept {
	SetFileAttributes(pszPath, FILE_ATTRIBUTE_NORMAL);
	DeleteFile(pszPath);
}

// drop the content buffers written by the previous session
static void Session_DeleteContentFiles(LPCWSTR pszFolder) noexcept {
	WCHAR tchPattern[MAX_PATH];
	WCHAR tchPath[MAX_PATH];
	PathCombine(tchPattern, pszFolder, L"tab_*.bin");
	WIN32_FIND_DATA fd{};
	HANDLE hFind = FindFirstFile(tchPattern, &fd);
	if (hFind != INVALID_HANDLE_VALUE) {
		do {
			if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
				PathCombine(tchPath, pszFolder, fd.cFileName);
				Session_DeleteFile(tchPath);
			}
		} while (FindNextFile(hFind, &fd));
		FindClose(hFind);
	}
	PathCombine(tchPath, pszFolder, L"restore.tmp");
	Session_DeleteFile(tchPath);
}

static bool Session_WriteBin(LPCWSTR pszPath, const char *pszData, DWORD cbData) noexcept {
	HANDLE hFile = CreateFile(pszPath, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
		FILE_ATTRIBUTE_NORMAL, nullptr);
	if (hFile == INVALID_HANDLE_VALUE) {
		return false;
	}
	DWORD cbWritten = 0;
	BOOL bSuccess = TRUE;
	if (cbData > 0) {
		bSuccess = WriteFile(hFile, pszData, cbData, &cbWritten, nullptr);
	}
	CloseHandle(hFile);
	return bSuccess == TRUE && cbWritten == cbData;
}

static void Session_PatchActive(char *pszBuffer, size_t cbOffset, int iActive) noexcept {
	// the header is written as "active=0000\n", the four digits are filled in here
	for (int k = 0; k < 4; k++) {
		pszBuffer[cbOffset + 7 + (3 - k)] = static_cast<char>('0' + iActive % 10);
		iActive /= 10;
	}
}

void Session_Save() noexcept {
	if (s_iTabCount == 0) {
		return;
	}
	TabSaveState();
	WCHAR tchFolder[MAX_PATH];
	WCHAR tchPath[MAX_PATH];
	Session_GetFolderPath(tchFolder, COUNTOF(tchFolder));
	PathCombine(tchPath, tchFolder, L"session.txt");
	// stale buffers from the last run are dropped before the new ones are written
	Session_DeleteContentFiles(tchFolder);

	// one line per document, UTF-8 so that non ASCII paths survive
	const size_t cbLine = (MAX_PATH + 128) * 4;
	const size_t cbBuffer = (static_cast<size_t>(NP2_TAB_MAX) + 4) * cbLine;
	char *pszBuffer = static_cast<char *>(NP2HeapAlloc(cbBuffer));
	if (pszBuffer == nullptr) {
		return;
	}
	size_t cbUsed = 0;
	cbUsed += static_cast<size_t>(wsprintfA(pszBuffer + cbUsed, "v=2\n"));
	const size_t cbActiveOffset = cbUsed;
	// placeholder, patched once the active tab has a record index
	cbUsed += static_cast<size_t>(wsprintfA(pszBuffer + cbUsed, "active=0000\n"));
	int iActiveOut = -1;
	int cFiles = 0;
	const int iActive = s_iTabActive;
	for (int i = 0; i < s_iTabCount && i < NP2_TAB_MAX; i++) {
		if (i != s_iTabActive && !TabSwitchTo(i)) {
			continue;
		}
		const bool bDirty = IsDocumentModified() || iCurrentEncoding != iOriginalEncoding;
		const bool bHasPath = StrNotEmpty(szCurFile);
		if (!bRestoreSession) {
			// setting off: only clean documents with a path are remembered
			if (!bHasPath || bDirty) {
				continue;
			}
			const int cbPath = WideCharToMultiByte(CP_UTF8, 0, szCurFile, -1, nullptr, 0, nullptr, nullptr);
			if (cbPath <= 1 || cbUsed + static_cast<size_t>(cbPath) + 16 > cbBuffer) {
				continue;
			}
			if (i == iActive) {
				iActiveOut = cFiles;
			}
			cbUsed += static_cast<size_t>(wsprintfA(pszBuffer + cbUsed, "file="));
			WideCharToMultiByte(CP_UTF8, 0, szCurFile, -1, pszBuffer + cbUsed,
				static_cast<int>(cbBuffer - cbUsed), nullptr, nullptr);
			cbUsed += static_cast<size_t>(cbPath) - 1;
			pszBuffer[cbUsed++] = '\n';
			cFiles++;
			continue;
		}
		const Sci_Position cchDoc = SciCall_GetLength();
		if (!bHasPath && !bDirty && cchDoc == 0) {
			// an untouched untitled tab adds nothing to the session
			continue;
		}
		if (bDirty && cchDoc > 0) {
			DWORD cbUtf8 = 0;
			char *pszText = Recover_GetTextUtf8(&cbUtf8);
			if (pszText != nullptr && cbUtf8 > 0) {
				WCHAR tchBin[MAX_PATH];
				Session_GetBinPath(tchBin, COUNTOF(tchBin), tchFolder, cFiles);
				Session_WriteBin(tchBin, pszText, cbUtf8);
			}
			NP2HeapFree(pszText);
		}
		const int cbPath = bHasPath
			? WideCharToMultiByte(CP_UTF8, 0, szCurFile, -1, nullptr, 0, nullptr, nullptr)
			: 0;
		if (cbUsed + static_cast<size_t>(max(cbPath, 0)) + 160 > cbBuffer) {
			continue;
		}
		if (i == iActive) {
			iActiveOut = cFiles;
		}
		// dirty|encoding|original encoding|EOL mode|caret|anchor|top line|x offset|path
		cbUsed += static_cast<size_t>(wsprintfA(pszBuffer + cbUsed, "tab=%d|%d|%d|%d|%d|%d|%d|%d|",
			bDirty ? 1 : 0, iCurrentEncoding, iOriginalEncoding, iCurrentEOLMode,
			static_cast<int>(SciCall_GetCurrentPos()), static_cast<int>(SciCall_GetAnchor()),
			static_cast<int>(SciCall_GetFirstVisibleLine()), static_cast<int>(SciCall_GetXOffset())));
		if (bHasPath && cbPath > 1) {
			WideCharToMultiByte(CP_UTF8, 0, szCurFile, -1, pszBuffer + cbUsed,
				static_cast<int>(cbBuffer - cbUsed), nullptr, nullptr);
			cbUsed += static_cast<size_t>(cbPath) - 1;
		}
		pszBuffer[cbUsed++] = '\n';
		cFiles++;
	}
	if (s_iTabActive != iActive) {
		TabSwitchTo(iActive);
	}
	Session_PatchActive(pszBuffer, cbActiveOffset, iActiveOut >= 0 ? iActiveOut : 0);
	// count last so that a truncated write can be recognized
	cbUsed += static_cast<size_t>(wsprintfA(pszBuffer + cbUsed, "count=%d\n", cFiles));

	HANDLE hFile = CreateFile(tchPath, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
		FILE_ATTRIBUTE_NORMAL, nullptr);
	if (hFile != INVALID_HANDLE_VALUE) {
		DWORD cbWritten = 0;
		WriteFile(hFile, pszBuffer, static_cast<DWORD>(cbUsed), &cbWritten, nullptr);
		CloseHandle(hFile);
	}
	NP2HeapFree(pszBuffer);
}

static bool Session_StartsWith(LPCWSTR pszText, LPCWSTR pszPrefix) noexcept {
	while (*pszPrefix != L'\0') {
		if (towlower(*pszText) != towlower(*pszPrefix)) {
			return false;
		}
		pszText++;
		pszPrefix++;
	}
	return true;
}

// parse one integer field and step over the '|' separator that follows it
static bool Session_NextInt(LPCWSTR *ppszText, int *piValue) noexcept {
	LPCWSTR p = *ppszText;
	bool bNegative = false;
	if (*p == L'-') {
		bNegative = true;
		p++;
	}
	if (*p < L'0' || *p > L'9') {
		return false;
	}
	int iValue = 0;
	while (*p >= L'0' && *p <= L'9') {
		iValue = iValue * 10 + (*p - L'0');
		p++;
	}
	*piValue = bNegative ? -iValue : iValue;
	if (*p == L'|') {
		p++;
	}
	*ppszText = p;
	return true;
}

static bool Session_IsPristineTab() noexcept {
	return StrIsEmpty(szCurFile) && !IsDocumentModified() && iCurrentEncoding == iOriginalEncoding
		&& SciCall_GetLength() == 0;
}

static BOOL CALLBACK Session_EnumOtherWindow(HWND hwnd, LPARAM lParam) noexcept {
	if (hwnd == hwndMain) {
		return TRUE;
	}
	WCHAR szClassName[64];
	if (GetClassName(hwnd, szClassName, COUNTOF(szClassName)) && StrCaseEqual(szClassName, wchWndClass)) {
		*AsPointer<BOOL *>(lParam) = TRUE;
		return FALSE;
	}
	return TRUE;
}

struct SessionTabRecord {
	bool bDirty;
	int iEncoding;
	int iOrigEncoding;
	int iEolMode;
	Sci_Position iPos;
	Sci_Position iAnchor;
	Sci_Line iFirstLine;
	int iXOffset;
	WCHAR szPath[MAX_PATH];
};

static void Session_ApplyCaret(const SessionTabRecord &rec) noexcept {
	const Sci_Position iLength = SciCall_GetLength();
	SciCall_SetSel(clamp<Sci_Position>(rec.iAnchor, 0, iLength), clamp<Sci_Position>(rec.iPos, 0, iLength));
	SciCall_SetFirstVisibleLine(max<Sci_Line>(rec.iFirstLine, 0));
	SciCall_SetXOffset(max(rec.iXOffset, 0));
}

// make the current (loaded from the temporary UTF-8 file) tab look like the
// dirty tab that was saved: original path, scheme, encoding, EOL and modified flag
static void Session_ApplyRestoredTab(const SessionTabRecord &rec) noexcept {
	if (StrNotEmpty(rec.szPath)) {
		lstrcpyn(szCurFile, rec.szPath, COUNTOF(szCurFile));
		SetDlgItemText(hwndMain, IDC_FILENAME, szCurFile);
		Style_SetLexerFromFile(szCurFile);
	}
	if (Encoding_IsValid(static_cast<UINT>(rec.iEncoding)) && rec.iEncoding != iCurrentEncoding) {
		if (EditSetNewEncoding(iCurrentEncoding, rec.iEncoding, TRUE)) {
			iCurrentEncoding = rec.iEncoding;
			SciCall_SetCodePage((iCurrentEncoding == CPI_DEFAULT) ? iDefaultCodePage : SC_CP_UTF8);
		}
	}
	if (Encoding_IsValid(static_cast<UINT>(rec.iOrigEncoding))) {
		iOriginalEncoding = rec.iOrigEncoding;
	}
	if (rec.iEolMode >= SC_EOL_CRLF && rec.iEolMode <= SC_EOL_LF) {
		iCurrentEOLMode = rec.iEolMode;
		SciCall_SetEOLMode(iCurrentEOLMode);
	}
	bDocumentModified = rec.bDirty;
	UpdateStatusBarCache(StatusItem_Encoding);
	UpdateStatusBarCache(StatusItem_EolMode);
	UpdateStatusBarCacheLineColumn();
	UpdateDocumentModificationStatus();
	UpdateToolbar();
	UpdateStatusbar();
	Session_ApplyCaret(rec);
	InstallFileWatching(false);
	TabSaveState();
	UpdateWindowTitle();
	TabUpdateLabels();
	PanelsFollowDocument();
}

void Session_Restore() noexcept {
	// Settings > Other Settings: off restores a blank document like before
	if (!bRestoreSession) {
		return;
	}
	// a document was named on the command line, the user asked for that one
	if (!StrIsEmpty(szCurFile) || SciCall_GetLength() != 0 || flagNewFromClipboard) {
		return;
	}
	// another window already owns the session; a second window starts empty
	BOOL bOtherWindow = FALSE;
	EnumWindows(Session_EnumOtherWindow, AsInteger<LPARAM>(&bOtherWindow));
	if (bOtherWindow) {
		return;
	}
	WCHAR tchFolder[MAX_PATH];
	WCHAR tchPath[MAX_PATH];
	Session_GetFolderPath(tchFolder, COUNTOF(tchFolder));
	PathCombine(tchPath, tchFolder, L"session.txt");
	DWORD cbData = 0;
	char *pszData = Recover_ReadFile(tchPath, &cbData);
	if (pszData == nullptr) {
		return;
	}
	const int cchData = MultiByteToWideChar(CP_UTF8, 0, pszData, static_cast<int>(cbData), nullptr, 0);
	LPWSTR pszText = static_cast<LPWSTR>(NP2HeapAlloc((static_cast<size_t>(cchData) + 1) * sizeof(WCHAR)));
	if (cchData <= 0 || pszText == nullptr) {
		NP2HeapFree(pszData);
		NP2HeapFree(pszText);
		return;
	}
	MultiByteToWideChar(CP_UTF8, 0, pszData, static_cast<int>(cbData), pszText, cchData + 1);
	pszText[cchData] = L'\0';
	NP2HeapFree(pszData);

	static int s_rgTabOfRecord[NP2_TAB_MAX];
	for (int k = 0; k < NP2_TAB_MAX; k++) {
		s_rgTabOfRecord[k] = -1;
	}
	// line ending warnings are for files the user opens, not for restored buffers
	const bool bWarnLineEndingsOld = bWarnLineEndings;
	bWarnLineEndings = false;
	int iActiveRecord = 0;
	int cRecords = 0;
	LPWSTR pszLine = pszText;
	while (!StrIsEmpty(pszLine) && cRecords < NP2_TAB_MAX) {
		LPWSTR pszEnd = StrChr(pszLine, L'\n');
		if (pszEnd != nullptr) {
			*pszEnd = L'\0';
		}
		const size_t cchLine = lstrlen(pszLine);
		if (cchLine > 0 && pszLine[cchLine - 1] == L'\r') {
			pszLine[cchLine - 1] = L'\0';
		}
		if (Session_StartsWith(pszLine, L"active=")) {
			int iValue = 0;
			if (CRTStrToInt(pszLine + 7, &iValue)) {
				iActiveRecord = iValue;
			}
		} else if (Session_StartsWith(pszLine, L"tab=")) {
			SessionTabRecord rec{};
			LPCWSTR p = pszLine + 4;
			int iValue = 0;
			bool bOk = true;
			for (int k = 0; k < 8 && bOk; k++) {
				bOk = Session_NextInt(&p, &iValue);
				switch (k) {
				case 0: rec.bDirty = (iValue != 0); break;
				case 1: rec.iEncoding = iValue; break;
				case 2: rec.iOrigEncoding = iValue; break;
				case 3: rec.iEolMode = iValue; break;
				case 4: rec.iPos = iValue; break;
				case 5: rec.iAnchor = iValue; break;
				case 6: rec.iFirstLine = iValue; break;
				case 7: rec.iXOffset = iValue; break;
				}
			}
			if (bOk) {
				lstrcpyn(rec.szPath, p, COUNTOF(rec.szPath));
				if (!Session_IsPristineTab() && TabNewEmpty() < 0) {
					bOk = false;
				}
			}
			if (bOk) {
				const int iTabBefore = s_iTabActive;
				bool bLoaded = false;
				if (rec.bDirty) {
					WCHAR tchBin[MAX_PATH];
					WCHAR tchTemp[MAX_PATH];
					Session_GetBinPath(tchBin, COUNTOF(tchBin), tchFolder, cRecords);
					DWORD cbBin = 0;
					char *pszBin = Recover_ReadFile(tchBin, &cbBin);
					if (pszBin != nullptr) {
						PathCombine(tchTemp, tchFolder, L"restore.tmp");
						HANDLE hFile = CreateFile(tchTemp, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
							FILE_ATTRIBUTE_NORMAL, nullptr);
						if (hFile != INVALID_HANDLE_VALUE) {
							// byte order mark makes the loader pick UTF-8 without guessing
							static const char bom[3] = { '\xEF', '\xBB', '\xBF' };
							DWORD cbWritten = 0;
							const BOOL bBom = WriteFile(hFile, bom, 3, &cbWritten, nullptr);
							const BOOL bText = (bBom != FALSE) && WriteFile(hFile, pszBin, cbBin, &cbWritten, nullptr);
							CloseHandle(hFile);
							if (bText) {
								bLoaded = FileLoad(FileLoadFlag_Default, tchTemp);
							}
							// the temporary path must not stay in the recent files list
							if (mruFile.iSize > 0 && mruFile.pszItems[0] != nullptr && PathEqual(mruFile.pszItems[0], tchTemp)) {
								mruFile.Delete(0);
							}
							Session_DeleteFile(tchTemp);
						}
						NP2HeapFree(pszBin);
					} else {
						// empty buffer: the pristine tab itself becomes the dirty document
						bLoaded = true;
					}
				} else if (StrNotEmpty(rec.szPath) && GetFileAttributes(rec.szPath) != INVALID_FILE_ATTRIBUTES) {
					bLoaded = FileLoad(FileLoadFlag_Default, rec.szPath);
				}
				if (bLoaded) {
					if (rec.bDirty) {
						Session_ApplyRestoredTab(rec);
					} else {
						Session_ApplyCaret(rec);
						TabSaveState();
					}
					s_rgTabOfRecord[cRecords] = s_iTabActive;
					cRecords++;
				} else if (s_iTabActive != iTabBefore) {
					// rollback the empty tab created for a record that failed to load
					TabRollbackEmpty(iTabBefore);
				}
			}
		} else if (Session_StartsWith(pszLine, L"file=")) {
			LPCWSTR pszPath = pszLine + 5;
			if (GetFileAttributes(pszPath) != INVALID_FILE_ATTRIBUTES) {
				bool bReady = true;
				if (!Session_IsPristineTab() && TabNewEmpty() < 0) {
					bReady = false;
				}
				if (bReady) {
					const int iTabBefore = s_iTabActive;
					if (FileLoad(FileLoadFlag_Default, pszPath)) {
						s_rgTabOfRecord[cRecords] = s_iTabActive;
						cRecords++;
					} else if (s_iTabActive != iTabBefore) {
						TabRollbackEmpty(iTabBefore);
					}
				}
			}
		}
		if (pszEnd == nullptr) {
			break;
		}
		pszLine = pszEnd + 1;
	}
	bWarnLineEndings = bWarnLineEndingsOld;
	NP2HeapFree(pszText);

	if (iActiveRecord >= 0 && iActiveRecord < cRecords) {
		const int iTab = s_rgTabOfRecord[iActiveRecord];
		if (iTab >= 0 && iTab != s_iTabActive) {
			TabSwitchTo(iTab);
		}
	}
}