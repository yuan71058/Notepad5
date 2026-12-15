#ifndef MARKDOWN_PREVIEW_H
#define MARKDOWN_PREVIEW_H
#pragma once

// Style ids used by the Markdown preview pane. The colours and fonts for these
// ids are set up in Notepad4.cpp (PreviewSetupStyles); the parser here only
// decides which id a piece of text gets.
enum PreviewStyleId {
	PreviewStyle_Body = 1,
	PreviewStyle_H1 = 2,
	PreviewStyle_H2 = 3,
	PreviewStyle_H3 = 4,
	PreviewStyle_H4 = 5,
	PreviewStyle_H5 = 6,
	PreviewStyle_H6 = 7,
	PreviewStyle_Quote = 8,
	PreviewStyle_Code = 9,
	PreviewStyle_Bold = 10,
	PreviewStyle_Italic = 11,
	PreviewStyle_InlineCode = 12,
	PreviewStyle_Link = 13,
	PreviewStyle_Dim = 14,
	PreviewStyle_Del = 15,
	PreviewStyle_Table = 16,
	PreviewStyle_TableHead = 17,
	PreviewStyle_Task = 18,
	PreviewStyle_TableBorder = 19,
	// The grid lines themselves are painted by the pane, not by the glyphs: this
	// style draws the box characters in the background colour so they only keep
	// their cell width and stay invisible under the painted lines.
	PreviewStyle_TableGrid = 20,
};

struct MdPreviewRun {
	int iLen;
	int iStyle;
};

// Parses CommonMark + GFM (tables, strikethrough, task lists, autolinks) and
// lays the result out as styled plain text. The text and the style runs stay
// valid until the next call, so the caller can push them into Scintilla.
bool MdPreviewRender(const char *pszUtf8, size_t cb);

// How many monospace cells the pane can show, called before MdPreviewRender().
// Tables are laid out to fill that width instead of keeping their natural one,
// which is what makes the grid follow the window: a row that does not fit would
// wrap, and a wrapped row splits the box so the painted grid falls apart.
// Zero (the default) keeps the natural width.
void MdPreviewSetTableColumns(int cCols) noexcept;

const char *MdPreviewText() noexcept;
size_t MdPreviewLength() noexcept;
int MdPreviewRunCount() noexcept;
const MdPreviewRun *MdPreviewRuns() noexcept;

#endif

