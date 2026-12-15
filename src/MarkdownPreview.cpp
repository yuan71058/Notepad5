// Markdown -> styled plain text for the preview pane.
//
// The parsing is delegated to md4c (MIT, vendored under md4c/, CommonMark 100%
// plus the GFM tables / strikethrough / task lists extensions). This file only
// walks md4c's callbacks and lays the result out as text plus style runs, which
// Notepad4.cpp pushes into the read only Scintilla view. It used to be a home
// grown line scanner that understood a subset of the syntax; anything it did
// not know was printed verbatim, and long documents were silently truncated by
// a fixed size run table. Both problems are gone here: the buffers grow.

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "md4c.h"

#include "MarkdownPreview.h"

namespace {

struct Out {
	char *psz;
	size_t cb;
	size_t cap;
	MdPreviewRun *runs;
	int cRuns;
	int capRuns;
};

Out g_out;

// Width of the pane in monospace cells (see MdPreviewSetTableColumns). Tables
// are fitted to it so the box always spans the pane and never wraps.
int g_iTableColumns = 0;

// One UTF-8 sequence: how many bytes it takes and how many cells it occupies in
// the monospace grid the table is drawn with (a wide CJK glyph counts as two).
int Utf8CellWidth(const unsigned char *psz, int cb, int *pcb) noexcept {
	const unsigned char ch = psz[0];
	if (ch < 0x80) {
		*pcb = 1;
		return 1;
	}
	if ((ch & 0xE0) == 0xC0) {
		*pcb = cb >= 2 ? 2 : 1;
		return 1;
	}
	if ((ch & 0xF0) == 0xE0) {
		*pcb = cb >= 3 ? 3 : 1;
		return 2;
	}
	if ((ch & 0xF8) == 0xF0) {
		*pcb = cb >= 4 ? 4 : 1;
		return 2;
	}
	*pcb = 1;
	return 1;
}

// bytes that do not count as "visible" when the table width is measured
int DisplayWidth(const char *psz, int cb) noexcept {
	int w = 0;
	for (int i = 0; i < cb;) {
		int cch = 0;
		const int cw = Utf8CellWidth(reinterpret_cast<const unsigned char *>(psz) + i, cb - i, &cch);
		w += cw;
		i += cch;
	}
	return w;
}

struct LinkFrame {
	char szHref[512];
	bool bAuto;
};

struct ListFrame {
	bool bOrdered;
	bool bTight;
	unsigned uNext;
};

constexpr int MaxDepth = 32;
constexpr int MaxLinks = 16;
constexpr int MaxCols = 32;
constexpr int MaxCell = 1024;

struct Cell {
	char sz[MaxCell];
	int cb;
};

struct Row {
	Cell cells[MaxCols];
	int cCols;
	bool bHead;
};

struct State {
	int nQuote;
	ListFrame list[MaxDepth];
	int cList;
	LinkFrame link[MaxLinks];
	int cLinks;
	int cStyle;
	int iStyle[MaxDepth];
	bool bAtLineStart;
	bool bIgnoringImageAlt;
	// table collection
	bool bInTable;
	Row *rows;
	int cRows;
	int cRowCap;
	int iCol;
	bool bHeadRow;
	bool bInCell;

	int cNewlines;   // trailing '\n' currently at the end of the output
};

State g_st;

void GrowBytes(size_t cbNeeded) noexcept {
	if (cbNeeded <= g_out.cap) {
		return;
	}
	size_t cap = g_out.cap ? g_out.cap : 4096;
	while (cap < cbNeeded) {
		cap *= 2;
	}
	char *psz = static_cast<char *>(realloc(g_out.psz, cap));
	if (psz == nullptr) {
		return;
	}
	g_out.psz = psz;
	g_out.cap = cap;
}

void GrowRuns(int cNeeded) noexcept {
	if (cNeeded <= g_out.capRuns) {
		return;
	}
	int cap = g_out.capRuns ? g_out.capRuns : 512;
	while (cap < cNeeded) {
		cap *= 2;
	}
	MdPreviewRun *runs = static_cast<MdPreviewRun *>(realloc(g_out.runs, sizeof(MdPreviewRun) * static_cast<size_t>(cap)));
	if (runs == nullptr) {
		return;
	}
	g_out.runs = runs;
	g_out.capRuns = cap;
}

void Add(const char *psz, int cb, int iStyle) noexcept {
	if (cb <= 0 || psz == nullptr) {
		return;
	}
	GrowBytes(g_out.cb + static_cast<size_t>(cb) + 1);
	GrowRuns(g_out.cRuns + 1);
	if (g_out.cb + static_cast<size_t>(cb) >= g_out.cap || g_out.cRuns >= g_out.capRuns) {
		return;
	}
	if (g_out.cRuns > 0 && g_out.runs[g_out.cRuns - 1].iStyle == iStyle) {
		g_out.runs[g_out.cRuns - 1].iLen += cb;
	} else {
		g_out.runs[g_out.cRuns].iLen = cb;
		g_out.runs[g_out.cRuns].iStyle = iStyle;
		g_out.cRuns++;
	}
	memcpy(g_out.psz + g_out.cb, psz, static_cast<size_t>(cb));
	g_out.cb += static_cast<size_t>(cb);
	g_out.psz[g_out.cb] = '\0';

	int cTrailing = 0;
	for (size_t i = g_out.cb; i > 0 && g_out.psz[i - 1] == '\n'; i--) {
		cTrailing++;
	}
	g_st.cNewlines = cTrailing;
	g_st.bAtLineStart = (cTrailing > 0);
}

void AddStr(const char *psz, int iStyle) noexcept {
	Add(psz, static_cast<int>(strlen(psz)), iStyle);
}

int CurStyle() noexcept {
	return g_st.cStyle > 0 ? g_st.iStyle[g_st.cStyle - 1] : PreviewStyle_Body;
}

void PushStyle(int iStyle) noexcept {
	if (g_st.cStyle < MaxDepth) {
		g_st.iStyle[g_st.cStyle] = iStyle;
	}
	g_st.cStyle++;
}

void PopStyle() noexcept {
	if (g_st.cStyle > 0) {
		g_st.cStyle--;
	}
}

void Newline(int iStyle) noexcept {
	// Add() already keeps cNewlines in sync with what is at the end of the buffer
	AddStr("\n", iStyle);
	g_st.bAtLineStart = true;
}

// emit at most n consecutive newlines, so consecutive blank lines collapse
void PutNewlines(int n, int iStyle) noexcept {
	if (g_out.cb == 0) {
		// never start the pane with empty lines
		return;
	}
	while (g_st.cNewlines < n) {
		Newline(iStyle);
	}
}

void LineStart(int iStyle) noexcept {
	if (!g_st.bAtLineStart) {
		return;
	}
	for (int q = 0; q < g_st.nQuote; q++) {
		AddStr("  ", PreviewStyle_Quote);
	}
	if (g_st.cList > 0) {
		// every open list adds one marker width of indent, so wrapped text and nested
		// blocks line up under the item's text instead of under its bullet
		for (int k = 1; k <= g_st.cList; k++) {
			AddStr("  ", iStyle);
		}
	}
	g_st.bAtLineStart = false;
}

// Decodes the handful of entities that matter for reading a document into
// pszOut and returns the number of bytes written. Anything unknown is copied
// verbatim, so nothing silently disappears.
int DecodeEntityToBuffer(const char *psz, int cb, char *pszOut, int cap) noexcept {
	char sz[16];
	if (cb <= 0 || cb >= static_cast<int>(sizeof(sz)) || cap <= 0) {
		return 0;
	}
	memcpy(sz, psz, static_cast<size_t>(cb));
	sz[cb] = '\0';
	const char *pszText = nullptr;
	if (strcmp(sz, "&amp;") == 0) pszText = "&";
	else if (strcmp(sz, "&lt;") == 0) pszText = "<";
	else if (strcmp(sz, "&gt;") == 0) pszText = ">";
	else if (strcmp(sz, "&quot;") == 0) pszText = "\"";
	else if (strcmp(sz, "&apos;") == 0) pszText = "'";
	else if (strcmp(sz, "&nbsp;") == 0) pszText = " ";
	else if (sz[1] == '#') {
		char *pEnd = nullptr;
		const long code = sz[2] == 'x' || sz[2] == 'X'
			? strtol(sz + 3, &pEnd, 16) : strtol(sz + 2, &pEnd, 10);
		if (pEnd != nullptr && *pEnd == ';' && code > 0x20 && code < 0x80) {
			pszOut[0] = static_cast<char>(code);
			return 1;
		}
	}
	if (pszText != nullptr) {
		const int iLen = static_cast<int>(strlen(pszText));
		if (iLen >= cap) {
			return 0;
		}
		memcpy(pszOut, pszText, static_cast<size_t>(iLen));
		return iLen;
	}
	if (cb >= cap) {
		return 0;
	}
	memcpy(pszOut, psz, static_cast<size_t>(cb));
	return cb;
}

void DecodeEntity(const char *psz, int cb) noexcept {
	char sz[16];
	const int iLen = DecodeEntityToBuffer(psz, cb, sz, static_cast<int>(sizeof(sz)));
	if (iLen > 0) {
		Add(sz, iLen, CurStyle());
	}
}

void TableReset() noexcept {
	if (g_st.rows != nullptr) {
		free(g_st.rows);
		g_st.rows = nullptr;
	}
	g_st.cRows = 0;
	g_st.cRowCap = 0;
	g_st.iCol = -1;
	g_st.bInCell = false;
	g_st.bHeadRow = false;
}

// A table is collected here and laid out once the whole block is in, because the
// column widths can only be known after the last row has been seen. Rows are
// grown on demand, so a long table costs memory instead of being cut short.
bool TableAddRow() noexcept {
	if (g_st.cRows >= g_st.cRowCap) {
		const int cCap = g_st.cRowCap > 0 ? g_st.cRowCap * 2 : 32;
		Row *rows = static_cast<Row *>(realloc(g_st.rows, sizeof(Row) * static_cast<size_t>(cCap)));
		if (rows == nullptr) {
			return false;
		}
		g_st.rows = rows;
		g_st.cRowCap = cCap;
	}
	Row &row = g_st.rows[g_st.cRows];
	row.cCols = 0;
	row.bHead = g_st.bHeadRow;
	g_st.cRows++;
	return true;
}

void TableCellStart(bool bHead) noexcept {
	if (!g_st.bInTable || g_st.cRows <= 0) {
		return;
	}
	Row &row = g_st.rows[g_st.cRows - 1];
	row.bHead = row.bHead || bHead;
	if (row.cCols < MaxCols) {
		g_st.iCol = row.cCols;
		row.cells[g_st.iCol].cb = 0;
		row.cells[g_st.iCol].sz[0] = '\0';
		g_st.bInCell = true;
	} else {
		g_st.iCol = -1;
	}
}

void TableCellAppend(const char *psz, int cb) noexcept {
	if (!g_st.bInCell || !g_st.bInTable || g_st.cRows <= 0 || g_st.iCol < 0) {
		return;
	}
	Row &row = g_st.rows[g_st.cRows - 1];
	Cell &cell = row.cells[g_st.iCol];
	if (cell.cb + cb >= MaxCell) {
		cb = MaxCell - cell.cb - 1;
	}
	if (cb <= 0) {
		return;
	}
	memcpy(cell.sz + cell.cb, psz, static_cast<size_t>(cb));
	cell.cb += cb;
	cell.sz[cell.cb] = '\0';
}

void TableCellEnd() noexcept {
	if (!g_st.bInCell || !g_st.bInTable || g_st.cRows <= 0 || g_st.iCol < 0) {
		return;
	}
	Row &row = g_st.rows[g_st.cRows - 1];
	// trim the surrounding blanks
	Cell &cell = row.cells[g_st.iCol];
	while (cell.cb > 0 && (cell.sz[cell.cb - 1] == ' ' || cell.sz[cell.cb - 1] == '\t')) {
		cell.sz[--cell.cb] = '\0';
	}
	row.cCols = g_st.iCol + 1;
	g_st.bInCell = false;
}

// Heavy box drawing characters: at the same advance as any other glyph in Consolas
// they tile edge to edge, so the table comes out as a solid line grid. The light
// weight (U+2500) glyph is a short dash that leaves gaps and was unusable.
constexpr const char *kBoxH = "\xE2\x94\x81"; // ━
constexpr const char *kBoxV = "\xE2\x94\x83"; // ┃
constexpr const char *kBoxVSep = " \xE2\x94\x83 "; // ┃ with the cell padding
constexpr const char *kBoxVEnd = " \xE2\x94\x83";

// Junctions: ┏ ┳ ┓ on top, ┣ ╋ ┫ between rows, ┗ ┻ ┛ at the bottom.
constexpr const char *kBoxTopL = "\xE2\x94\x8F", *kBoxTopM = "\xE2\x94\xB3", *kBoxTopR = "\xE2\x94\x93";
constexpr const char *kBoxMidL = "\xE2\x94\xA3", *kBoxMidM = "\xE2\x95\x8B", *kBoxMidR = "\xE2\x94\xAB";
constexpr const char *kBoxBotL = "\xE2\x94\x97", *kBoxBotM = "\xE2\x94\xBB", *kBoxBotR = "\xE2\x94\x9B";

// One horizontal piece of the table box: corners and the junctions that meet the
// vertical borders. The segment length is the column width plus the cell padding.
void TableRule(const int *acol, int cCols, const char *pszLeft, const char *pszMid, const char *pszRight) noexcept {
	LineStart(PreviewStyle_TableGrid);
	AddStr(pszLeft, PreviewStyle_TableGrid);
	for (int c = 0; c < cCols; c++) {
		for (int k = 0; k < acol[c] + 2; k++) {
			AddStr(kBoxH, PreviewStyle_TableGrid);
		}
		AddStr(c + 1 < cCols ? pszMid : pszRight, PreviewStyle_TableGrid);
	}
	Newline(PreviewStyle_TableGrid);
}

// One cell padded out to its column. A cell wider than the column it got is cut
// at a character boundary and ended with an ellipsis: the row has to stay on one
// line at exactly the grid width, a wrapped row would break the painted box.
void TableCellOut(const char *psz, int cb, int iStyle, int cWidth) noexcept {
	if (cWidth <= 0) {
		return;
	}
	const int w = DisplayWidth(psz, cb);
	if (w <= cWidth) {
		Add(psz, cb, iStyle);
		for (int k = w; k < cWidth; k++) {
			AddStr(" ", iStyle);
		}
		return;
	}
	int i = 0;
	int wAcc = 0;
	while (i < cb) {
		int cch = 0;
		const int cw = Utf8CellWidth(reinterpret_cast<const unsigned char *>(psz) + i, cb - i, &cch);
		if (wAcc + cw > cWidth - 1) {
			break;
		}
		wAcc += cw;
		i += cch;
	}
	Add(psz, i, iStyle);
	AddStr("\xE2\x80\xA6", iStyle);	// …
	for (int k = wAcc + 1; k < cWidth; k++) {
		AddStr(" ", iStyle);
	}
}

// Give (or take) cells across the columns, weighted by the natural widths, so a
// wide pane gets a table that spans it and a narrow one keeps every column.
void TableFitColumns(int *acol, const int *aNatural, int cCols) noexcept {
	if (g_iTableColumns <= 0 || cCols <= 0) {
		return;
	}
	// | + " " + cells + " ┃ " between columns + " ┃"
	const int cOverhead = 3 * cCols + 1;
	int cWant = g_iTableColumns - cOverhead;
	// never narrower than an ellipsis plus a cell: below that the box degenerates
	if (cWant < cCols * 3) {
		cWant = cCols * 3;
	}
	int cSum = 0;
	int cNatural = 0;
	for (int c = 0; c < cCols; c++) {
		cSum += acol[c];
		cNatural += aNatural[c];
	}
	if (cWant > cSum) {
		int cExtra = cWant - cSum;
		if (cNatural > 0) {
			int cGiven = 0;
			for (int c = 0; c < cCols; c++) {
				const int add = cExtra * aNatural[c] / cNatural;
				acol[c] += add;
				cGiven += add;
			}
			cExtra -= cGiven;
		}
		int iWide = 0;
		for (int c = 1; c < cCols; c++) {
			if (acol[c] > acol[iWide]) {
				iWide = c;
			}
		}
		acol[iWide] += cExtra;
		return;
	}
	// too wide for the pane: take from the widest column until it fits
	while (cSum > cWant) {
		int iWide = -1;
		for (int c = 0; c < cCols; c++) {
			if (acol[c] > 3 && (iWide < 0 || acol[c] > acol[iWide])) {
				iWide = c;
			}
		}
		if (iWide < 0) {
			break;
		}
		acol[iWide]--;
		cSum--;
	}
}

// One row with vertical borders on both sides; a short row is padded out so the
// right hand border of ragged tables still closes.
void TableRow(const Row &row, const int *acol, int cCols) noexcept {
	const int iStyle = row.bHead ? PreviewStyle_TableHead : PreviewStyle_Table;
	LineStart(PreviewStyle_TableGrid);
	AddStr(kBoxV, PreviewStyle_TableGrid);
	AddStr(" ", PreviewStyle_TableGrid);
	for (int c = 0; c < cCols; c++) {
		const char *psz = c < row.cCols ? row.cells[c].sz : "";
		const int cb = c < row.cCols ? row.cells[c].cb : 0;
		TableCellOut(psz, cb, iStyle, acol[c]);
		AddStr(c + 1 < cCols ? kBoxVSep : kBoxVEnd, PreviewStyle_TableGrid);
	}
	Newline(PreviewStyle_Table);
}

void TableRender() noexcept {
	if (g_st.rows == nullptr || g_st.cRows <= 0) {
		return;
	}
	int acol[MaxCols] = {};
	int cCols = 0;
	for (int r = 0; r < g_st.cRows; r++) {
		const Row &row = g_st.rows[r];
		for (int c = 0; c < row.cCols; c++) {
			const int w = DisplayWidth(row.cells[c].sz, row.cells[c].cb);
			if (w > acol[c]) {
				acol[c] = w;
			}
		}
		if (row.cCols > cCols) {
			cCols = row.cCols;
		}
	}
	if (cCols <= 0) {
		TableReset();
		return;
	}
	// an empty column still needs one cell, otherwise its two borders collide
	for (int c = 0; c < cCols; c++) {
		if (acol[c] < 1) {
			acol[c] = 1;
		}
	}
	int aNatural[MaxCols] = {};
	memcpy(aNatural, acol, sizeof(int) * static_cast<size_t>(cCols));
	TableFitColumns(acol, aNatural, cCols);

	TableRule(acol, cCols, kBoxTopL, kBoxTopM, kBoxTopR);
	int r = 0;
	int cHeader = 0;
	while (r < g_st.cRows && g_st.rows[r].bHead && r < 1) {
		TableRow(g_st.rows[r], acol, cCols);
		r++;
		cHeader++;
	}
	if (cHeader > 0 && r < g_st.cRows) {
		TableRule(acol, cCols, kBoxMidL, kBoxMidM, kBoxMidR);
	}
	for (; r < g_st.cRows; r++) {
		TableRow(g_st.rows[r], acol, cCols);
		// every row gets a rule under it, the way a spreadsheet grid looks
		if (r + 1 < g_st.cRows) {
			TableRule(acol, cCols, kBoxMidL, kBoxMidM, kBoxMidR);
		}
	}
	TableRule(acol, cCols, kBoxBotL, kBoxBotM, kBoxBotR);
	PutNewlines(1, PreviewStyle_Table);
	TableReset();
}

// md4c callbacks -----------------------------------------------------------

int OnEnterBlock(MD_BLOCKTYPE type, void *pDetail, void *) noexcept {
	switch (type) {
	case MD_BLOCK_DOC:
		break;

	case MD_BLOCK_H: {
		const int iLevel = static_cast<int>(static_cast<MD_BLOCK_H_DETAIL *>(pDetail)->level);
		const int iStyle = iLevel == 1 ? PreviewStyle_H1 : iLevel == 2 ? PreviewStyle_H2 :
			iLevel == 3 ? PreviewStyle_H3 : iLevel == 4 ? PreviewStyle_H4 :
			iLevel == 5 ? PreviewStyle_H5 : PreviewStyle_H6;
		PutNewlines(2, PreviewStyle_Body);
		PushStyle(iStyle);
		break;
	}

	case MD_BLOCK_P: {
		// inside a loose list item the author's empty line between paragraphs
		// should survive; a tight item keeps them on consecutive lines
		if (g_st.bAtLineStart && g_st.cList > 0 && g_st.cList <= MaxDepth
			&& !g_st.list[g_st.cList - 1].bTight) {
			PutNewlines(2, PreviewStyle_Body);
		}
		PushStyle(PreviewStyle_Body);
		break;
	}

	case MD_BLOCK_QUOTE: {
		PutNewlines(g_st.nQuote == 0 ? 2 : 1, PreviewStyle_Body);
		g_st.nQuote++;
		break;
	}

	case MD_BLOCK_UL:
	case MD_BLOCK_OL: {
		// a top level list gets its own paragraph break; nested lists stay tight
		PutNewlines(g_st.cList == 0 ? 2 : 1, PreviewStyle_Body);
		if (g_st.cList < MaxDepth) {
			ListFrame &f = g_st.list[g_st.cList];
			f.bOrdered = (type == MD_BLOCK_OL);
			f.bTight = (type == MD_BLOCK_OL) ? static_cast<MD_BLOCK_OL_DETAIL *>(pDetail)->is_tight != 0
				: static_cast<MD_BLOCK_UL_DETAIL *>(pDetail)->is_tight != 0;
			f.uNext = (type == MD_BLOCK_OL)
				? static_cast<MD_BLOCK_OL_DETAIL *>(pDetail)->start : 1;
		}
		g_st.cList++;
		break;
	}

	case MD_BLOCK_LI: {
		const MD_BLOCK_LI_DETAIL *pLi = static_cast<MD_BLOCK_LI_DETAIL *>(pDetail);
		PutNewlines(1, PreviewStyle_Body);
		for (int q = 0; q < g_st.nQuote; q++) {
			AddStr("  ", PreviewStyle_Quote);
		}
		for (int k = 1; k < g_st.cList; k++) {
			AddStr("  ", PreviewStyle_Body);
		}
		char szMark[16];
		if (pLi != nullptr && pLi->is_task) {
			// ballot boxes read as check boxes; the bracketed ASCII pair looked like
			// leftover Markdown syntax
			AddStr((pLi->task_mark == 'x' || pLi->task_mark == 'X')
				? "\xE2\x98\x91 " : "\xE2\x98\x90 ", PreviewStyle_Task);
		} else if (g_st.cList > 0 && g_st.list[g_st.cList - 1].bOrdered) {
			ListFrame &f = g_st.list[g_st.cList - 1];
			snprintf(szMark, sizeof(szMark), "%u. ", f.uNext);
			f.uNext++;
			AddStr(szMark, PreviewStyle_Body);
		} else {
			AddStr("\xE2\x80\xA2 ", PreviewStyle_Body); // bullet
		}
		g_st.bAtLineStart = false;
		PushStyle(PreviewStyle_Body);
		break;
	}

	case MD_BLOCK_HR: {
		PutNewlines(2, PreviewStyle_Dim);
		for (int k = 0; k < 24; k++) {
			AddStr("\xE2\x94\x80", PreviewStyle_Dim);
		}
		Newline(PreviewStyle_Dim);
		break;
	}

	case MD_BLOCK_CODE: {
		PutNewlines(1, PreviewStyle_Body);
		PushStyle(PreviewStyle_Code);
		break;
	}

	case MD_BLOCK_TABLE: {
		PutNewlines(2, PreviewStyle_Body);
		g_st.bInTable = true;
		TableReset();
		break;
	}

	case MD_BLOCK_TR: {
		if (g_st.bInTable) {
			TableAddRow();
		}
		break;
	}

	case MD_BLOCK_TH:
		g_st.bHeadRow = true;
		TableCellStart(true);
		break;

	case MD_BLOCK_TD:
		TableCellStart(false);
		break;

	default:
		break;
	}
	return 0;
}

int OnLeaveBlock(MD_BLOCKTYPE type, void *, void *) noexcept {
	switch (type) {
	case MD_BLOCK_H:
		PopStyle();
		Newline(CurStyle());
		PutNewlines(2, PreviewStyle_Body);
		break;

	case MD_BLOCK_P:
		PopStyle();
		Newline(PreviewStyle_Body);
		break;

	case MD_BLOCK_QUOTE:
		if (g_st.nQuote > 0) {
			g_st.nQuote--;
		}
		PutNewlines(1, PreviewStyle_Body);
		break;

	case MD_BLOCK_UL:
	case MD_BLOCK_OL:
		if (g_st.cList > 0) {
			g_st.cList--;
		}
		PutNewlines(2, PreviewStyle_Body);
		break;

	case MD_BLOCK_LI:
		PopStyle();
		PutNewlines(1, PreviewStyle_Body);
		break;

	case MD_BLOCK_CODE:
		PopStyle();
		PutNewlines(2, PreviewStyle_Body);
		break;

	case MD_BLOCK_TR:
		g_st.bHeadRow = false;
		break;

	case MD_BLOCK_TH:
	case MD_BLOCK_TD:
		TableCellEnd();
		break;

	case MD_BLOCK_TABLE:
		PutNewlines(1, PreviewStyle_Body);
		TableRender();
		g_st.bInTable = false;
		PutNewlines(2, PreviewStyle_Body);
		break;

	default:
		break;
	}
	return 0;
}

int OnEnterSpan(MD_SPANTYPE type, void *pDetail, void *) noexcept {
	switch (type) {
	case MD_SPAN_EM:
		PushStyle(PreviewStyle_Italic);
		break;
	case MD_SPAN_STRONG:
		PushStyle(PreviewStyle_Bold);
		break;
	case MD_SPAN_CODE:
		PushStyle(PreviewStyle_InlineCode);
		break;
	case MD_SPAN_DEL:
		PushStyle(PreviewStyle_Del);
		break;
	case MD_SPAN_A: {
		PushStyle(PreviewStyle_Link);
		if (g_st.cLinks < MaxLinks) {
			const MD_SPAN_A_DETAIL *pA = static_cast<MD_SPAN_A_DETAIL *>(pDetail);
			LinkFrame &f = g_st.link[g_st.cLinks];
			f.bAuto = pA->is_autolink != 0;
			f.szHref[0] = '\0';
			if (pA->href.text != nullptr) {
				const size_t cb = pA->href.size < sizeof(f.szHref) - 1 ? pA->href.size : sizeof(f.szHref) - 1;
				memcpy(f.szHref, pA->href.text, cb);
				f.szHref[cb] = '\0';
			}
			g_st.cLinks++;
		}
		break;
	}
	case MD_SPAN_IMG: {
		LineStart(CurStyle());
		AddStr("[", PreviewStyle_Dim);
		g_st.bIgnoringImageAlt = false;
		PushStyle(PreviewStyle_Dim);
		break;
	}
	default:
		PushStyle(CurStyle());
		break;
	}
	return 0;
}

int OnLeaveSpan(MD_SPANTYPE type, void *pDetail, void *) noexcept {
	switch (type) {
	case MD_SPAN_A: {
		PopStyle();
		if (g_st.cLinks > 0) {
			g_st.cLinks--;
			LinkFrame &f = g_st.link[g_st.cLinks];
			if (!f.bAuto && f.szHref[0] != '\0') {
				AddStr("  ", PreviewStyle_Dim);
				AddStr(f.szHref, PreviewStyle_Dim);
			}
		}
		break;
	}
	case MD_SPAN_IMG: {
		PopStyle();
		AddStr("]", PreviewStyle_Dim);
		if (pDetail != nullptr) {
			const MD_SPAN_IMG_DETAIL *pImg = static_cast<MD_SPAN_IMG_DETAIL *>(pDetail);
			if (pImg->src.text != nullptr && pImg->src.size > 0 && pImg->src.size < 500) {
				char sz[512];
				memcpy(sz, pImg->src.text, pImg->src.size);
				sz[pImg->src.size] = '\0';
				AddStr("  ", PreviewStyle_Dim);
				AddStr(sz, PreviewStyle_Dim);
			}
		}
		break;
	}
	default:
		PopStyle();
		break;
	}
	return 0;
}

int OnText(MD_TEXTTYPE type, const MD_CHAR *psz, MD_SIZE size, void *) noexcept {
	if (psz == nullptr || size == 0) {
		return 0;
	}

	if (g_st.bInCell) {
		// table cells are laid out as plain text, styles inside a cell are dropped
		switch (type) {
		case MD_TEXT_BR:
			TableCellAppend(" ", 1);
			break;
		case MD_TEXT_SOFTBR:
			TableCellAppend(" ", 1);
			break;
		case MD_TEXT_ENTITY: {
			char sz[16];
			const int iLen = DecodeEntityToBuffer(psz, static_cast<int>(size), sz, static_cast<int>(sizeof(sz)));
			TableCellAppend(sz, iLen);
			break;
		}
		default:
			TableCellAppend(psz, static_cast<int>(size));
			break;
		}
		return 0;
	}

	switch (type) {
	case MD_TEXT_NULLCHAR:
		AddStr("\xEF\xBF\xBD", CurStyle());
		break;
	case MD_TEXT_BR:
		LineStart(CurStyle());
		Newline(CurStyle());
		break;
	case MD_TEXT_SOFTBR:
		AddStr(" ", CurStyle());
		break;
	case MD_TEXT_ENTITY:
		LineStart(CurStyle());
		DecodeEntity(psz, static_cast<int>(size));
		break;
	case MD_TEXT_CODE: {
		int i = 0;
		int cb = static_cast<int>(size);
		while (i < cb) {
			int j = i;
			while (j < cb && psz[j] != '\n') {
				j++;
			}
			LineStart(PreviewStyle_Code);
			Add(psz + i, j - i, PreviewStyle_Code);
			if (j < cb) {
				Newline(PreviewStyle_Code);
			}
			i = j + 1;
		}
		break;
	}
	case MD_TEXT_HTML:
		LineStart(PreviewStyle_Dim);
		Add(psz, static_cast<int>(size), PreviewStyle_Dim);
		break;
	default:
		LineStart(CurStyle());
		Add(psz, static_cast<int>(size), CurStyle());
		break;
	}
	return 0;
}

} // namespace

bool MdPreviewRender(const char *pszUtf8, size_t cb) {
	if (pszUtf8 == nullptr) {
		return false;
	}

	g_out.cb = 0;
	g_out.cRuns = 0;
	GrowBytes(4096);
	GrowRuns(512);
	if (g_out.psz == nullptr) {
		return false;
	}
	g_out.psz[0] = '\0';

	memset(&g_st, 0, sizeof(g_st));
	g_st.bAtLineStart = true;

	static const MD_PARSER parser = {
		.abi_version = 0,
		.flags = static_cast<unsigned>(MD_FLAG_TABLES | MD_FLAG_STRIKETHROUGH | MD_FLAG_TASKLISTS |
			MD_FLAG_PERMISSIVEURLAUTOLINKS | MD_FLAG_PERMISSIVEEMAILAUTOLINKS),
		.enter_block = OnEnterBlock,
		.leave_block = OnLeaveBlock,
		.enter_span = OnEnterSpan,
		.leave_span = OnLeaveSpan,
		.text = OnText,
		.debug_log = nullptr,
		.syntax = nullptr,
	};
	md_parse(pszUtf8, static_cast<MD_SIZE>(cb), &parser, nullptr);

	TableReset();
	// trim the trailing blank lines
	while (g_out.cb > 0 && (g_out.psz[g_out.cb - 1] == '\n')) {
		g_out.cb--;
		if (g_out.cRuns > 0) {
			g_out.runs[g_out.cRuns - 1].iLen--;
			if (g_out.runs[g_out.cRuns - 1].iLen <= 0) {
				g_out.cRuns--;
			}
		}
	}
	g_out.psz[g_out.cb] = '\0';
	return true;
}

const char *MdPreviewText() noexcept {
	return g_out.psz != nullptr ? g_out.psz : "";
}

size_t MdPreviewLength() noexcept {
	return g_out.cb;
}

int MdPreviewRunCount() noexcept {
	return g_out.cRuns;
}

const MdPreviewRun *MdPreviewRuns() noexcept {
	return g_out.runs;
}

void MdPreviewSetTableColumns(int cCols) noexcept {
	g_iTableColumns = cCols > 0 ? cCols : 0;
}




