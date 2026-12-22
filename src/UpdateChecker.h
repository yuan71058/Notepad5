/******************************************************************************
*
*
* Notepad5
*
* UpdateChecker.h
*   Check for Updates / self-update support
*
*
******************************************************************************/
#pragma once

#include <windows.h>

// Shows the "Check for Updates" dialog. Returns true when an update has been
// staged and the caller must close the main window so the updater can replace
// the running executable.
bool CheckForUpdatesDlg(HWND hwndOwner);