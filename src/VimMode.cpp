/*
 * Notepad5 - Vim mode (basic feature set)
 *
 * Deliberately limited to what Scintilla can express:
 *   - modal editing (Normal / Insert / Visual / Visual-Line / Replace)
 *   - motions, operators, text objects, counts
 *   - registers, undo/redo, '.' repeat (single change)
 *   - / ? n N search, a handful of ':' commands (w, q, wq, x)
 * Out of scope on purpose: Vimscript, :map, autocmd, plugins, and anything
 * that shells out (:!cmd, :terminal, :make, netrw).
 */

#include <windows.h>
#include <commctrl.h>
#include <imm.h>
#include <cstring>
#include <cstdio>

#include "SciCall.h"
#include "DarkMode.h"
#include "resource.h"
#include "VimMode.h"

extern HWND hwndMain;
extern HWND hwndEdit;

namespace {

// ---------------------------------------------------------------------------
// state
// ---------------------------------------------------------------------------

enum VimMode {
	vmNormal,
	vmInsert,
	vmVisual,
	vmVisualLine,
	vmReplace,
	vmCmd,
};

enum { kRegUnnamed = 0, kRegCount = 27 };

struct VimRegister {
	char text[8192];
	int length;
	bool linewise;
};

static bool s_bEnabled = false;
static bool s_bInstalled = false;
static HWND s_hEdit = nullptr;
static HWND s_hBadge = nullptr;
static HIMC s_hImc = nullptr;
static bool s_bImcSaved = false;

static int s_iMode = vmInsert;
static int s_iPendingOp = 0;
static int s_iCount = 0;
static bool s_bPendingReg = false;
static char s_cPendingReg = 0;
static int s_iPendingFind = 0;
static bool s_bPendingReplace = false;
static bool s_bPendingG = false;
static int s_iPendingTextObj = 0;
static char s_cLastFind = 0;
static int s_iLastFindDir = 0;
static Sci_Position s_iVisualAnchor = 0;
static int s_iCmdType = 0;
static char s_szCmd[128] = {0};
static int s_iCmdLen = 0;
static char s_szLastSearch[128] = {0};
static int s_iLastSearchDir = 1;
static int s_iLastChangeOp = 0;
static int s_iLastChangeMotion = 0;
static int s_iLastChangeCount = 0;

static VimRegister s_regs[kRegCount];

// ---------------------------------------------------------------------------
// small helpers
// ---------------------------------------------------------------------------

static LRESULT Sci(int msg, WPARAM w = 0, LPARAM l = 0) noexcept {
	return s_hEdit ? SendMessageW(s_hEdit, (UINT)msg, w, l) : 0;
}

static Sci_Position Caret() noexcept {
	return (Sci_Position)Sci(SCI_GETCURRENTPOS);
}

static void SetCaret(Sci_Position pos) noexcept {
	Sci(SCI_SETEMPTYSELECTION, (WPARAM)pos);
}

static Sci_Position DocLength() noexcept {
	return (Sci_Position)Sci(SCI_GETLENGTH);
}

static Sci_Position LineOf(Sci_Position pos) noexcept {
	return (Sci_Position)Sci(SCI_LINEFROMPOSITION, (WPARAM)pos);
}

static Sci_Position LineFirstPos(Sci_Position line) noexcept {
	return (Sci_Position)Sci(SCI_POSITIONFROMLINE, (WPARAM)line);
}

static Sci_Position LineLastPos(Sci_Position line) noexcept {
	return (Sci_Position)Sci(SCI_GETLINEENDPOSITION, (WPARAM)line);
}

static Sci_Position LineCount() noexcept {
	return (Sci_Position)Sci(SCI_GETLINECOUNT);
}

static Sci_Position LineStartAfter(Sci_Position line) noexcept {
	const Sci_Position lines = LineCount();
	if (line + 1 >= lines) return DocLength();
	return LineFirstPos(line + 1);
}

static int EolLength() noexcept {
	switch (Sci(SCI_GETEOLMODE)) {
	case SC_EOL_CRLF: return 2;
	case SC_EOL_CR: return 1;
	default: return 1;
	}
}

static const char *EolString() noexcept {
	switch (Sci(SCI_GETEOLMODE)) {
	case SC_EOL_CRLF: return "\r\n";
	case SC_EOL_CR: return "\r";
	default: return "\n";
	}
}

static int GetText(Sci_Position start, Sci_Position end, char *buf, int cap) noexcept {
	if (end <= start || cap <= 1) {
		if (cap > 0) buf[0] = '\0';
		return 0;
	}
	const int len = (int)(end - start);
	const int n = (len < cap - 1) ? len : cap - 1;
	Sci_TextRangeFull tr;
	tr.chrg.cpMin = start;
	tr.chrg.cpMax = start + n;
	tr.lpstrText = buf;
	SciCall_GetTextRangeFull(&tr);
	buf[n] = '\0';
	return n;
}

static int CharAt(Sci_Position pos) noexcept {
	if (pos < 0 || pos >= DocLength()) return 0;
	return (int)Sci(SCI_GETCHARAT, (WPARAM)pos);
}

static void InsertAt(Sci_Position pos, const char *text, int len) noexcept {
	if (len <= 0) return;
	Sci(SCI_INSERTTEXT, (WPARAM)pos, (LPARAM)text);
}

static void DeleteAt(Sci_Position start, Sci_Position end) noexcept {
	if (end > start) SciCall_DeleteRange(start, end - start);
}

static void BeginUndo() noexcept { Sci(SCI_BEGINUNDOACTION); }
static void EndUndo() noexcept { Sci(SCI_ENDUNDOACTION); }

static int RegIndex(char c) noexcept {
	if (c >= 'a' && c <= 'z') return 1 + (c - 'a');
	if (c >= 'A' && c <= 'Z') return 1 + (c - 'A');
	if (c == '"') return kRegUnnamed;
	return -1;
}

static void RegStore(int idx, const char *text, int len, bool linewise) noexcept {
	if (idx < 0 || idx >= kRegCount) idx = kRegUnnamed;
	if (len > (int)sizeof(s_regs[idx].text) - 1) len = (int)sizeof(s_regs[idx].text) - 1;
	memcpy(s_regs[idx].text, text, len);
	s_regs[idx].text[len] = '\0';
	s_regs[idx].length = len;
	s_regs[idx].linewise = linewise;
	if (idx != kRegUnnamed) {
		// yanks/deletes always fill the unnamed register as well
		memcpy(s_regs[kRegUnnamed].text, s_regs[idx].text, len);
		s_regs[kRegUnnamed].text[len] = '\0';
		s_regs[kRegUnnamed].length = len;
		s_regs[kRegUnnamed].linewise = linewise;
	}
}

static int RegIndexForWrite() noexcept {
	const int idx = s_bPendingReg ? (int)RegIndex(s_cPendingReg) : (int)kRegUnnamed;
	// consumed later by RegStore() call sites
	if (idx < 0) return kRegUnnamed;
	return idx;
}

static void ConsumeRegister() noexcept {
	s_bPendingReg = false;
	s_cPendingReg = 0;
}

// ---------------------------------------------------------------------------
// caret / badge feedback
// ---------------------------------------------------------------------------

static void BadgeUpdate() noexcept;
static void BadgeReposition() noexcept;

static void ImeToggle(bool enable) noexcept {
	if (!s_hEdit) return;
	if (enable) {
		if (s_bImcSaved) {
			ImmAssociateContext(s_hEdit, s_hImc);
			s_bImcSaved = false;
			s_hImc = nullptr;
		}
	} else if (!s_bImcSaved) {
		HIMC ctx = ImmGetContext(s_hEdit);
		if (ctx) {
			s_hImc = ImmAssociateContext(s_hEdit, nullptr);
			ImmReleaseContext(s_hEdit, ctx);
			s_bImcSaved = true;
		}
	}
}

static void CaretFeedback() noexcept {
	if (s_hEdit && s_bEnabled) {
		const bool block = (s_iMode == vmNormal || s_iMode == vmVisual || s_iMode == vmVisualLine);
		Sci(SCI_SETOVERTYPE, (block || s_iMode == vmReplace) ? 1 : 0);
		Sci(SCI_SETCARETSTYLE, block ? CARETSTYLE_BLOCK : CARETSTYLE_LINE);
	}
	BadgeUpdate();
}

static void ResetPending() noexcept {
	s_iPendingOp = 0;
	s_iCount = 0;
	s_bPendingReplace = false;
	s_bPendingG = false;
	s_iPendingFind = 0;
	s_iPendingTextObj = 0;
	s_bPendingReg = false;
	s_cPendingReg = 0;
	s_iCmdLen = 0;
	s_szCmd[0] = '\0';
}

static void SetMode(int mode) noexcept {
	if (s_iMode == mode) return;
	s_iMode = mode;
	ResetPending();
	if (s_bEnabled) ImeToggle(mode == vmInsert || mode == vmReplace);
	CaretFeedback();
}

// ---------------------------------------------------------------------------
// motions
// ---------------------------------------------------------------------------

static Sci_Position MotionCharLeft(Sci_Position from, int count) noexcept {
	Sci_Position p = from;
	const Sci_Position lineStart = LineFirstPos(LineOf(from));
	for (int i = 0; i < count && p > lineStart; ++i) {
		p = SciCall_PositionBefore(p);
	}
	return p;
}

static Sci_Position MotionCharRight(Sci_Position from, int count) noexcept {
	Sci_Position p = from;
	const Sci_Position lineEnd = LineLastPos(LineOf(from));
	for (int i = 0; i < count && p < lineEnd; ++i) {
		p = SciCall_PositionAfter(p);
	}
	return p;
}

static Sci_Position MotionSci(int msg, Sci_Position from, int count) noexcept {
	const Sci_Position save = Caret();
	Sci(SCI_SETEMPTYSELECTION, (WPARAM)from);
	for (int i = 0; i < count; ++i) SendMessageW(s_hEdit, (UINT)msg, 0, 0);
	const Sci_Position landed = Caret();
	Sci(SCI_SETEMPTYSELECTION, (WPARAM)save);
	return landed;
}

static Sci_Position MotionFindChar(Sci_Position from, int count, char target, int kind) noexcept {
	// kind: 1 = f, -1 = F, 2 = t, -2 = T
	const Sci_Position lineStart = LineFirstPos(LineOf(from));
	const Sci_Position lineEnd = LineLastPos(LineOf(from));
	Sci_Position p = from;
	for (int i = 0; i < count; ++i) {
		Sci_Position hit = -1;
		if (kind > 0) {
			Sci_Position q = p;
			while (true) {
				q = SciCall_PositionAfter(q);
				if (q > lineEnd) break;
				if (CharAt(q) == (int)target) { hit = q; break; }
				if (q >= lineEnd) break;
			}
			if (hit < 0) break;
			p = (kind == 2) ? SciCall_PositionBefore(hit) : hit;
		} else {
			Sci_Position q = p;
			while (true) {
				if (q <= lineStart) break;
				q = SciCall_PositionBefore(q);
				if (CharAt(q) == (int)target) { hit = q; break; }
			}
			if (hit < 0) break;
			p = (kind == -2) ? SciCall_PositionAfter(hit) : hit;
		}
	}
	return p;
}

static Sci_Position MotionBraceMatch(Sci_Position from) noexcept {
	const Sci_Position match = SciCall_BraceMatch(from);
	if (match >= 0) return match;
	const Sci_Position lineStart = LineFirstPos(LineOf(from));
	const Sci_Position lineEnd = LineLastPos(LineOf(from));
	for (Sci_Position q = lineStart; q < lineEnd; q = SciCall_PositionAfter(q)) {
		const int c = CharAt(q);
		if (c == '(' || c == ')' || c == '[' || c == ']' || c == '{' || c == '}') {
			const Sci_Position m = SciCall_BraceMatch(q);
			if (m >= 0) return m;
		}
	}
	return from;
}

static Sci_Position MotionParagraph(Sci_Position from, int count, bool forward) noexcept {
	Sci_Position line = LineOf(from);
	const Sci_Position lines = LineCount();
	for (int i = 0; i < count; ++i) {
		int guard = 0;
		while (++guard < (int)lines + 2) {
			line += forward ? 1 : -1;
			if (line < 0) { line = 0; break; }
			if (line > lines - 1) { line = lines - 1; break; }
			if (LineLastPos(line) == LineFirstPos(line)) break;
		}
	}
	return LineFirstPos(line);
}

static bool DoMotion(int key, int count, Sci_Position &target, bool &linewise) noexcept {
	const Sci_Position from = Caret();
	linewise = false;
	switch (key) {
	case 'h': target = MotionCharLeft(from, count); return true;
	case 'l': target = MotionCharRight(from, count); return true;
	case 'j': target = MotionSci(SCI_LINEDOWN, from, count); linewise = true; return true;
	case 'k': target = MotionSci(SCI_LINEUP, from, count); linewise = true; return true;
	case 'w': target = MotionSci(SCI_WORDRIGHT, from, count); return true;
	case 'W': target = MotionSci(SCI_WORDRIGHT, from, count); return true;
	case 'b': target = MotionSci(SCI_WORDLEFT, from, count); return true;
	case 'B': target = MotionSci(SCI_WORDLEFT, from, count); return true;
	case 'e': target = MotionSci(SCI_WORDRIGHTEND, from, count); return true;
	case 'E': target = MotionSci(SCI_WORDRIGHTEND, from, count); return true;
	case '0': target = LineFirstPos(LineOf(from)); return true;
	case '^': target = SciCall_GetLineIndentPosition(LineOf(from)); return true;
	case '$': target = LineLastPos(LineOf(from)); return true;
	case 'G': target = LineFirstPos(LineCount() - 1); linewise = true; return true;
	case '%': target = MotionBraceMatch(from); return true;
	case '{': target = MotionParagraph(from, count, false); linewise = true; return true;
	case '}': target = MotionParagraph(from, count, true); linewise = true; return true;
	default: return false;
	}
}

// ---------------------------------------------------------------------------
// text objects
// ---------------------------------------------------------------------------

static bool FindPairOnDoc(Sci_Position caret, char open, char close, Sci_Position &start, Sci_Position &end) noexcept {
	const Sci_Position len = DocLength();
	int depth = 0;
	Sci_Position openPos = -1;
	for (Sci_Position p = caret; p >= 0; --p) {
		const int c = CharAt(p);
		if (c == (int)close) depth++;
		else if (c == (int)open) {
			if (depth == 0) { openPos = p; break; }
			depth--;
		}
		if (p == 0) break;
	}
	if (openPos < 0) return false;
	depth = 0;
	for (Sci_Position p = openPos; p < len; p = SciCall_PositionAfter(p)) {
		const int c = CharAt(p);
		if (c == (int)open) depth++;
		else if (c == (int)close) {
			depth--;
			if (depth == 0) {
				start = openPos;
				end = SciCall_PositionAfter(p);
				return true;
			}
		}
	}
	return false;
}

static bool FindQuotesOnLine(Sci_Position caret, char quote, Sci_Position &start, Sci_Position &end) noexcept {
	const Sci_Position lineStart = LineFirstPos(LineOf(caret));
	const Sci_Position lineEnd = LineLastPos(LineOf(caret));
	Sci_Position first = -1;
	for (Sci_Position p = lineStart; p < lineEnd; p = SciCall_PositionAfter(p)) {
		if (CharAt(p) != (int)quote) continue;
		if (first < 0) { first = p; continue; }
		if (p >= caret) {
			start = first;
			end = SciCall_PositionAfter(p);
			return true;
		}
		first = -1;
	}
	return false;
}

static bool DoTextObject(int lead, int obj, Sci_Position &start, Sci_Position &end) noexcept {
	const Sci_Position caret = Caret();
	switch (obj) {
	case 'w': {
		Sci_Position s = SciCall_WordStartPosition(caret, false);
		Sci_Position e = SciCall_WordEndPosition(caret, false);
		if (s == e) { s = caret; e = caret; }
		if (lead == 'a') {
			const Sci_Position lineEnd = LineLastPos(LineOf(e));
			while (e < lineEnd) {
				const int c = CharAt(e);
				if (c != ' ' && c != '\t') break;
				e = SciCall_PositionAfter(e);
			}
		}
		start = s;
		end = e;
		return true;
	}
	case '(': case ')': case 'b':
		if (!FindPairOnDoc(caret, '(', ')', start, end)) return false;
		break;
	case '[': case ']':
		if (!FindPairOnDoc(caret, '[', ']', start, end)) return false;
		break;
	case '{': case '}': case 'B':
		if (!FindPairOnDoc(caret, '{', '}', start, end)) return false;
		break;
	case '"':
		if (!FindQuotesOnLine(caret, '"', start, end)) return false;
		break;
	case '\'':
		if (!FindQuotesOnLine(caret, '\'', start, end)) return false;
		break;
	default:
		return false;
	}
	if (lead == 'a') {
		start = SciCall_PositionAfter(start);
		end = SciCall_PositionBefore(end);
	}
	return true;
}

// ---------------------------------------------------------------------------
// operators
// ---------------------------------------------------------------------------

static void PutText(bool after) noexcept {
	const VimRegister &reg = s_regs[kRegUnnamed];
	if (reg.length <= 0) return;
	const Sci_Position caret = Caret();
	if (reg.linewise) {
		const Sci_Position line = LineOf(caret);
		const Sci_Position at = after ? LineStartAfter(line) : LineFirstPos(line);
		char buf[8300];
		int n = reg.length;
		memcpy(buf, reg.text, n);
		if (after && n > 0 && buf[n - 1] != '\n' && buf[n - 1] != '\r') {
			const char *eol = EolString();
			const int el = EolLength();
			memcpy(buf + n, eol, el);
			n += el;
		}
		BeginUndo();
		InsertAt(at, buf, n);
		EndUndo();
		SetCaret(at);
	} else {
		Sci_Position at = after ? SciCall_PositionAfter(caret) : caret;
		if (after) {
			const Sci_Position lineEnd = LineLastPos(LineOf(caret));
			if (at > lineEnd) at = lineEnd;
		}
		BeginUndo();
		InsertAt(at, reg.text, reg.length);
		EndUndo();
		SetCaret(at);
	}
}

static void ApplyOperator(int op, Sci_Position start, Sci_Position end, bool linewise) noexcept {
	if (start > end) { const Sci_Position t = start; start = end; end = t; }
	if (linewise) {
		const Sci_Position lineA = LineOf(start);
		const Sci_Position lineB = LineOf(end > start ? SciCall_PositionBefore(end) : end);
		start = LineFirstPos(lineA);
		end = LineStartAfter(lineB);
	}
	char buf[8300];
	const int n = GetText(start, end, buf, (int)sizeof(buf));
	const int reg = RegIndexForWrite();
	ConsumeRegister();
	RegStore(reg, buf, n, linewise);
	if (op == 'y') {
		SetCaret(linewise ? LineFirstPos(LineOf(start)) : start);
		return;
	}
	BeginUndo();
	DeleteAt(start, end);
	EndUndo();
	const Sci_Position len = DocLength();
	Sci_Position at = (start < len) ? start : len;
	if (linewise && at < len) at = LineFirstPos(LineOf(at));
	SetCaret(at);
	Sci(SCI_SCROLLCARET);
	if (op == 'c') SetMode(vmInsert);
}

static void ApplyOperatorMotion(int op, int motionKey, int count, Sci_Position from) noexcept {
	const Sci_Position save = Caret();
	SetCaret(from);
	Sci_Position target = 0;
	bool linewise = false;
	const bool ok = DoMotion(motionKey, count, target, linewise);
	SetCaret(save);
	if (!ok) return;
	const Sci_Position start = (from < target) ? from : target;
	const Sci_Position end = (from < target) ? target : from;
	ApplyOperator(op, start, end, linewise);
}

// ---------------------------------------------------------------------------
// ':' command line + search
// ---------------------------------------------------------------------------

// Highlight of every hit ('hlsearch'). Indicator 11 is free: 0..7 belong to
// the lexers, 8..10 to MarkOccurrence / MatchBrace, 32..35 to the IME.
static const int kVimSearchIndicator = 11;

static void SearchHighlightAll(const char *pattern) noexcept {
	const Sci_Position plen = (Sci_Position)strlen(pattern);
	const Sci_Position len = DocLength();
	SciCall_SetIndicatorCurrent(kVimSearchIndicator);
	SciCall_IndicatorClearRange(0, len);
	if (plen <= 0 || len <= 0) return;
	const bool dark = DarkMode_IsActive();
	SciCall_IndicSetStyle(kVimSearchIndicator, INDIC_ROUNDBOX);
	SciCall_IndicSetFore(kVimSearchIndicator, dark ? RGB(0x7A, 0xA2, 0xF7) : RGB(0x25, 0x63, 0xEB));
	SciCall_IndicSetAlpha(kVimSearchIndicator, 110);
	SciCall_IndicSetOutlineAlpha(kVimSearchIndicator, 180);
	Sci_Position pos = 0;
	const Sci_Position plenFound = (Sci_Position)strlen(pattern);
	while (pos < len) {
		SciCall_SetTargetRange(pos, len);
		const Sci_Position hit = SciCall_SearchInTarget(plenFound, pattern);
		if (hit < 0) break;
		SciCall_IndicatorFillRange(hit, plen);
		pos = hit + plen;
	}
}

static void SearchClearHighlight() noexcept {
	SciCall_SetIndicatorCurrent(kVimSearchIndicator);
	SciCall_IndicatorClearRange(0, DocLength());
}

// First hit inside [from, to).
// Two traps live here, both of which made / and ? silently do nothing:
//   - SCI_SEARCHINTARGET's wParam is the length of the *pattern*, not of the range.
//   - the target range must be set through SCI_SETTARGETRANGE (start in wParam, end
//     in lParam); the bare SCI_SETTARGETEND wants its end in wParam, and passing it
//     as lParam leaves the target at 0..0.
static Sci_Position FindForward(Sci_Position from, Sci_Position to, const char *pattern) noexcept {
	if (to <= from) return -1;
	SciCall_SetTargetRange(from, to);
	return SciCall_SearchInTarget((Sci_Position)strlen(pattern), pattern);
}

static Sci_Position FindLastBefore(Sci_Position from, Sci_Position to, const char *pattern) noexcept {
	Sci_Position last = -1;
	Sci_Position pos = from;
	const Sci_Position plen = (Sci_Position)strlen(pattern);
	while (pos < to) {
		SciCall_SetTargetRange(pos, to);
		const Sci_Position hit = SciCall_SearchInTarget(plen, pattern);
		if (hit < 0) break;
		last = hit;
		pos = hit + 1;
	}
	return last;
}

static bool SearchSelectHit(Sci_Position hit, Sci_Position plen) noexcept {
	if (hit < 0) return false;
	Sci(SCI_SETSEL, (WPARAM)hit, (LPARAM)(hit + plen));
	Sci(SCI_SCROLLCARET);
	return true;
}

static bool SearchOnce(const char *pattern, bool forward, bool includeCaret) noexcept {
	const Sci_Position len = DocLength();
	const Sci_Position caret = Caret();
	const Sci_Position plen = (Sci_Position)strlen(pattern);
	if (plen <= 0 || plen > len) return false;
	Sci(SCI_SETSEARCHFLAGS, 0);
	if (forward) {
		Sci_Position from = includeCaret ? caret : SciCall_PositionAfter(caret);
		if (from > len) from = len;
		Sci_Position hit = FindForward(from, len, pattern);
		// 'wrapscan' is on in vim by default: run off the end, continue at the top.
		if (hit < 0) hit = FindForward(0, from, pattern);
		return SearchSelectHit(hit, plen);
	}
	Sci_Position before = includeCaret ? caret : SciCall_PositionBefore(caret);
	if (before > len) before = len;
	Sci_Position hit = FindLastBefore(0, before, pattern);
	if (hit < 0) hit = FindLastBefore(before, len, pattern);
	return SearchSelectHit(hit, plen);
}

static bool SearchRun(bool first) noexcept {
	if (s_szLastSearch[0] == '\0') return false;
	return SearchOnce(s_szLastSearch, s_iLastSearchDir > 0, first);
}

static bool IsKeywordByte(int c) noexcept {
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
		c == '_' || c >= 0x80;
}

// '*' and '#': take the word under the caret as the pattern and jump to its
// next / previous occurrence, the way vim does.
static bool SearchWordUnderCursor(bool forward) noexcept {
	const Sci_Position caret = Caret();
	const Sci_Position len = DocLength();
	Sci_Position start = caret;
	Sci_Position end = caret;
	if (IsKeywordByte(CharAt(caret))) {
		while (start > 0 && IsKeywordByte(CharAt(start)) &&
			IsKeywordByte(CharAt(SciCall_PositionBefore(start)))) {
			start = SciCall_PositionBefore(start);
		}
		while (end < len && IsKeywordByte(CharAt(end))) end = SciCall_PositionAfter(end);
	} else if (caret > 0) {
		// Insert-mode caret or the end of a word: use the word just before it.
		start = SciCall_PositionBefore(caret);
		while (start > 0 && IsKeywordByte(CharAt(start)) &&
			IsKeywordByte(CharAt(SciCall_PositionBefore(start)))) {
			start = SciCall_PositionBefore(start);
		}
	}
	if (end <= start) return false;
	char pat[128];
	const int n = GetText(start, end, pat, (int)sizeof(pat));
	if (n <= 0) return false;
	memcpy(s_szLastSearch, pat, (size_t)n);
	s_szLastSearch[n >= (int)sizeof(s_szLastSearch) ? (int)sizeof(s_szLastSearch) - 1 : n] = '\0';
	s_iLastSearchDir = forward ? 1 : -1;
	SearchHighlightAll(s_szLastSearch);
	if (forward) {
		SetCaret(end);
		return SearchOnce(s_szLastSearch, true, false);
	}
	SetCaret(start);
	return SearchOnce(s_szLastSearch, false, true);
}

static void RunExCommand(const char *cmd) noexcept {
	if (!cmd || !*cmd) return;
	if (strcmp(cmd, "w") == 0) {
		SendMessage(hwndMain, WM_COMMAND, IDM_FILE_SAVE, 0);
	} else if (strcmp(cmd, "q") == 0 || strcmp(cmd, "q!") == 0) {
		SendMessage(hwndMain, WM_COMMAND, IDM_FILE_CLOSE, 0);
	} else if (strcmp(cmd, "wq") == 0 || strcmp(cmd, "x") == 0) {
		SendMessage(hwndMain, WM_COMMAND, IDM_FILE_SAVE, 0);
		SendMessage(hwndMain, WM_COMMAND, IDM_FILE_CLOSE, 0);
	} else if (strcmp(cmd, "noh") == 0 || strcmp(cmd, "nohlsearch") == 0) {
		SearchClearHighlight();
	}
}

// ---------------------------------------------------------------------------
// badge
// ---------------------------------------------------------------------------

static LRESULT CALLBACK BadgeProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept {
	switch (msg) {
	case WM_PAINT: {
		PAINTSTRUCT ps;
		HDC dc = BeginPaint(hwnd, &ps);
		RECT rc;
		GetClientRect(hwnd, &rc);
		const bool dark = DarkMode_IsActive();
		HBRUSH brush = CreateSolidBrush(dark ? RGB(52, 52, 52) : RGB(232, 232, 232));
		FillRect(dc, &rc, brush);
		DeleteObject(brush);

		WCHAR text[96];
		if (s_iMode == vmCmd) {
			text[0] = (WCHAR)(s_iCmdType ? s_iCmdType : ':');
			int i = 0;
			for (; i < s_iCmdLen && i < 60; ++i) text[1 + i] = (WCHAR)s_szCmd[i];
			text[1 + i] = L'\0';
		} else if (s_iMode == vmInsert) {
			lstrcpyW(text, L"INSERT");
		} else if (s_iMode == vmReplace) {
			lstrcpyW(text, L"REPLACE");
		} else if (s_iMode == vmVisual) {
			lstrcpyW(text, L"VISUAL");
		} else if (s_iMode == vmVisualLine) {
			lstrcpyW(text, L"V-LINE");
		} else {
			WCHAR ops[32];
			if (s_iPendingOp) {
				wsprintfW(ops, L"NORMAL %c", (WCHAR)s_iPendingOp);
				lstrcpyW(text, ops);
			} else {
				lstrcpyW(text, L"NORMAL");
			}
		}

		SetBkMode(dc, TRANSPARENT);
		SetTextColor(dc, dark ? RGB(214, 214, 214) : RGB(48, 48, 48));
		HFONT font = CreateFontW(-12, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET,
			OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Consolas");
		HFONT old = (HFONT)SelectObject(dc, font);
		DrawTextW(dc, text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
		SelectObject(dc, old);
		DeleteObject(font);
		EndPaint(hwnd, &ps);
		return 0;
	}
	case WM_ERASEBKGND:
		return 1;
	default:
		return DefWindowProcW(hwnd, msg, wParam, lParam);
	}
}

static void BadgeReposition() noexcept {
	if (!s_hBadge || !s_hEdit) return;
	RECT rc;
	GetClientRect(s_hEdit, &rc);
	const int w = 100;
	const int h = 20;
	const int x = (rc.right > w + 20) ? rc.right - w - 14 : 0;
	const int y = (rc.bottom > h + 20) ? rc.bottom - h - 20 : 0;
	SetWindowPos(s_hBadge, HWND_TOP, x, y, w, h, SWP_NOACTIVATE);
}

static void BadgeCreate() noexcept {
	if (s_hBadge || !s_hEdit) return;
	static bool registered = false;
	if (!registered) {
		WNDCLASSEXW wc;
		memset(&wc, 0, sizeof(wc));
		wc.cbSize = sizeof(wc);
		wc.lpfnWndProc = BadgeProc;
		wc.hInstance = GetModuleHandleW(nullptr);
		wc.lpszClassName = L"Notepad5VimBadge";
		RegisterClassExW(&wc);
		registered = true;
	}
	s_hBadge = CreateWindowExW(WS_EX_TRANSPARENT | WS_EX_NOACTIVATE, L"Notepad5VimBadge", nullptr,
		WS_CHILD, 0, 0, 100, 20, s_hEdit, nullptr, GetModuleHandleW(nullptr), nullptr);
	BadgeReposition();
}

static void BadgeUpdate() noexcept {
	if (!s_hBadge) return;
	if (!s_bEnabled) {
		ShowWindow(s_hBadge, SW_HIDE);
		return;
	}
	ShowWindow(s_hBadge, SW_SHOWNOACTIVATE);
	InvalidateRect(s_hBadge, nullptr, TRUE);
}

// ---------------------------------------------------------------------------
// editing commands
// ---------------------------------------------------------------------------

static void ToggleCaseOfChar() noexcept {
	const Sci_Position caret = Caret();
	const Sci_Position lineEnd = LineLastPos(LineOf(caret));
	if (caret >= lineEnd) return;
	const int c = CharAt(caret);
	char out = '\0';
	if (c >= 'a' && c <= 'z') out = (char)(c - 'a' + 'A');
	else if (c >= 'A' && c <= 'Z') out = (char)(c - 'A' + 'a');
	if (out == '\0') return;
	BeginUndo();
	DeleteAt(caret, SciCall_PositionAfter(caret));
	InsertAt(caret, &out, 1);
	EndUndo();
	SetCaret(SciCall_PositionAfter(caret));
}

static void JoinLine() noexcept {
	const Sci_Position caret = Caret();
	const Sci_Position line = LineOf(caret);
	if (line + 1 >= LineCount()) return;
	const Sci_Position lineEnd = LineLastPos(line);
	Sci_Position next = SciCall_PositionAfter(lineEnd);
	BeginUndo();
	while (next < DocLength()) {
		const int c = CharAt(next);
		if (c == ' ' || c == '\t') next = SciCall_PositionAfter(next);
		else break;
	}
	DeleteAt(lineEnd, next);
	InsertAt(lineEnd, " ", 1);
	EndUndo();
	SetCaret(lineEnd);
}

static void DeleteCharAtCaret() noexcept {
	const Sci_Position caret = Caret();
	const Sci_Position lineEnd = LineLastPos(LineOf(caret));
	BeginUndo();
	if (caret >= lineEnd) {
		if (caret < DocLength()) DeleteAt(caret, caret + EolLength());
	} else {
		DeleteAt(caret, SciCall_PositionAfter(caret));
	}
	EndUndo();
}

static void EnterInsert(int key) noexcept {
	const Sci_Position caret = Caret();
	switch (key) {
	case 'i':
		break;
	case 'a': {
		const Sci_Position lineEnd = LineLastPos(LineOf(caret));
		if (caret < lineEnd) SetCaret(SciCall_PositionAfter(caret));
		break;
	}
	case 'I':
		SetCaret(SciCall_GetLineIndentPosition(LineOf(caret)));
		break;
	case 'A':
		SetCaret(LineLastPos(LineOf(caret)));
		break;
	case 'o': {
		const Sci_Position lineEnd = LineLastPos(LineOf(caret));
		BeginUndo();
		InsertAt(lineEnd, EolString(), EolLength());
		EndUndo();
		SetCaret(lineEnd + EolLength());
		break;
	}
	case 'O': {
		const Sci_Position lineStart = LineFirstPos(LineOf(caret));
		BeginUndo();
		InsertAt(lineStart, EolString(), EolLength());
		EndUndo();
		SetCaret(lineStart);
		break;
	}
	default:
		break;
	}
	SetMode((key == 'R') ? vmReplace : vmInsert);
}

static void ApplyLines(int op, int count) noexcept {
	const Sci_Position lines = LineCount();
	Sci_Position line = LineOf(Caret());
	if (line >= lines) line = lines - 1;
	Sci_Position last = line + (count > 0 ? count : 1) - 1;
	if (last >= lines) last = lines - 1;
	ApplyOperator(op, LineFirstPos(line), LineStartAfter(last), true);
}

// ---------------------------------------------------------------------------
// key dispatch
// ---------------------------------------------------------------------------

static bool HandleVisualKey(int key) noexcept {
	const Sci_Position selStart = (Sci_Position)Sci(SCI_GETSELECTIONSTART);
	const Sci_Position selEnd = (Sci_Position)Sci(SCI_GETSELECTIONEND);
	const int visualMode = s_iMode;
	switch (key) {
	case 0x1B:
		SetMode(vmNormal);
		return true;
	case 'd': case 'x': case 'c': case 'y':
		s_iMode = vmNormal;
		ApplyOperator((key == 'x') ? 'd' : key, selStart, selEnd, visualMode == vmVisualLine);
		if (key != 'c') SetMode(vmNormal);
		else s_iMode = vmInsert;
		return true;
	case 'p': case 'P':
		BeginUndo();
		DeleteAt(selStart, selEnd);
		EndUndo();
		SetCaret(selStart);
		PutText(true);
		SetMode(vmNormal);
		return true;
	case 'o': {
		const Sci_Position caret = Caret();
		const Sci_Position other = (caret == selStart) ? selEnd : selStart;
		Sci(SCI_SETSEL, (WPARAM)other, (LPARAM)caret);
		return true;
	}
	case 'v':
		SetMode((visualMode == vmVisual) ? vmNormal : vmVisual);
		return true;
	case 'V':
		SetMode((visualMode == vmVisualLine) ? vmNormal : vmVisualLine);
		return true;
	default:
		return false;
	}
}

static bool HandleNormalKey(int key) noexcept {
	if (key == 0x1B) {
		SetMode(vmNormal);
		return true;
	}

	if (key == '"') {
		s_bPendingReg = true;
		return true;
	}

	if (s_iPendingFind) {
		const int kind = s_iPendingFind;
		s_iPendingFind = 0;
		s_cLastFind = (char)key;
		s_iLastFindDir = kind;
		const int count = s_iCount > 0 ? s_iCount : 1;
		s_iCount = 0;
		SetCaret(MotionFindChar(Caret(), count, (char)key, kind));
		return true;
	}

	if (s_bPendingReplace) {
		s_bPendingReplace = false;
		const Sci_Position caret = Caret();
		const Sci_Position lineEnd = LineLastPos(LineOf(caret));
		if (caret < lineEnd && key >= 32 && key < 127) {
			BeginUndo();
			DeleteAt(caret, SciCall_PositionAfter(caret));
			char c = (char)key;
			InsertAt(caret, &c, 1);
			EndUndo();
			SetCaret(SciCall_PositionAfter(caret));
		}
		return true;
	}

	if (s_bPendingG) {
		s_bPendingG = false;
		if (key == 'g') SetCaret(0);
		return true;
	}

	if (s_iPendingTextObj) {
		const int lead = s_iPendingTextObj;
		const int op = s_iPendingOp;
		Sci_Position start = 0;
		Sci_Position end = 0;
		s_iPendingTextObj = 0;
		s_iPendingOp = 0;
		if (DoTextObject(lead, key, start, end)) {
			ApplyOperator(op, start, end, false);
			s_iLastChangeOp = op;
			s_iLastChangeMotion = key;
			s_iLastChangeCount = 1;
		}
		return true;
	}

	if (s_iPendingOp) {
		if (key == 'i' || key == 'a') {
			s_iPendingTextObj = key;
			return true;
		}
		if (key == s_iPendingOp) {
			const int op = s_iPendingOp;
			const int count = s_iCount > 0 ? s_iCount : 1;
			s_iPendingOp = 0;
			s_iCount = 0;
			ApplyLines(op, count);
			s_iLastChangeOp = op;
			s_iLastChangeMotion = op;
			s_iLastChangeCount = count;
			return true;
		}
		Sci_Position target = 0;
		bool linewise = false;
		const Sci_Position from = Caret();
		if (DoMotion(key, s_iCount > 0 ? s_iCount : 1, target, linewise)) {
			const int op = s_iPendingOp;
			const int count = s_iCount > 0 ? s_iCount : 1;
			s_iPendingOp = 0;
			s_iCount = 0;
			SetCaret(from);
			ApplyOperator(op, (from < target) ? from : target, (from < target) ? target : from, linewise);
			s_iLastChangeOp = op;
			s_iLastChangeMotion = key;
			s_iLastChangeCount = count;
		} else {
			s_iPendingOp = 0;
		}
		return true;
	}

	if (key == 'g') {
		s_bPendingG = true;
		return true;
	}

	// plain motions
	{
		Sci_Position target = 0;
		bool linewise = false;
		if (DoMotion(key, s_iCount > 0 ? s_iCount : 1, target, linewise)) {
			s_iCount = 0;
			SetCaret(target);
			return true;
		}
	}

	switch (key) {
	case 'i': case 'a': case 'I': case 'A': case 'o': case 'O': case 'R':
		EnterInsert(key);
		return true;
	case 'v':
		s_iVisualAnchor = Caret();
		SetMode(vmVisual);
		return true;
	case 'V':
		s_iVisualAnchor = Caret();
		SetMode(vmVisualLine);
		return true;
	case 'd': case 'c': case 'y':
		s_iPendingOp = key;
		s_iCount = 0;
		return true;
	case 'D':
		ApplyOperator('d', Caret(), LineLastPos(LineOf(Caret())), false);
		return true;
	case 'C':
		ApplyOperator('c', Caret(), LineLastPos(LineOf(Caret())), false);
		return true;
	case 'Y':
		ApplyLines('y', 1);
		return true;
	case 'x': {
		const int count = s_iCount > 0 ? s_iCount : 1;
		s_iCount = 0;
		for (int i = 0; i < count; ++i) DeleteCharAtCaret();
		s_iLastChangeOp = 'x';
		s_iLastChangeMotion = 0;
		s_iLastChangeCount = count;
		return true;
	}
	case 's':
		ApplyOperator('c', Caret(), SciCall_PositionAfter(Caret()), false);
		return true;
	case 'S':
		ApplyLines('c', 1);
		return true;
	case '~':
		ToggleCaseOfChar();
		s_iLastChangeOp = '~';
		s_iLastChangeMotion = 0;
		return true;
	case 'J':
		JoinLine();
		s_iLastChangeOp = 'J';
		s_iLastChangeMotion = 0;
		return true;
	case 'p':
		PutText(true);
		s_iLastChangeOp = 'p';
		s_iLastChangeMotion = 0;
		return true;
	case 'P':
		PutText(false);
		s_iLastChangeOp = 'P';
		s_iLastChangeMotion = 0;
		return true;
	case 'u':
		Sci(SCI_UNDO);
		return true;
	case 'r':
		s_bPendingReplace = true;
		return true;
	case 'f': case 'F':
		s_iPendingFind = (key == 'f') ? 1 : -1;
		return true;
	case 't': case 'T':
		s_iPendingFind = (key == 't') ? 2 : -2;
		return true;
	case ';': case ',':
		if (s_cLastFind) {
			const int kind = (key == ';') ? s_iLastFindDir : -s_iLastFindDir;
			SetCaret(MotionFindChar(Caret(), 1, s_cLastFind, kind));
		}
		return true;
	case '.':
		if (s_iLastChangeOp) {
			const int op = s_iLastChangeOp;
			const int count = s_iLastChangeCount > 0 ? s_iLastChangeCount : 1;
			if (s_iLastChangeMotion == op) {
				ApplyLines(op, count);
			} else if (s_iLastChangeMotion) {
				ApplyOperatorMotion(op, s_iLastChangeMotion, count, Caret());
			} else if (op == 'x') {
				for (int i = 0; i < count; ++i) DeleteCharAtCaret();
			} else if (op == '~') {
				ToggleCaseOfChar();
			} else if (op == 'J') {
				JoinLine();
			} else if (op == 'p' || op == 'P') {
				PutText(op == 'p');
			}
		}
		return true;
	case '/': case '?':
		s_iCmdType = key;
		SetMode(vmCmd);
		return true;
	case ':':
		s_iCmdType = ':';
		SetMode(vmCmd);
		return true;
	case 'n': {
		const int count = s_iCount > 0 ? s_iCount : 1;
		s_iCount = 0;
		for (int i = 0; i < count; ++i) {
			if (!SearchRun(false)) break;
		}
		return true;
	}
	case 'N': {
		const int count = s_iCount > 0 ? s_iCount : 1;
		s_iCount = 0;
		const int dir = s_iLastSearchDir;
		s_iLastSearchDir = -dir;
		for (int i = 0; i < count; ++i) {
			if (!SearchRun(false)) break;
		}
		s_iLastSearchDir = dir;
		return true;
	}
	case '*': case '#':
		SearchWordUnderCursor(key == '*');
		return true;
	default:
		return false;
	}
}

static bool OnChar(WCHAR ch) noexcept {
	if (!s_bEnabled) return false;
	if (s_iMode == vmInsert || s_iMode == vmReplace) return false;

	if (ch == 0x1B) {
		SetMode(vmNormal);
		return true;
	}

	if (s_iMode == vmCmd) {
		if (ch == L'\r' || ch == L'\n') {
			const int type = s_iCmdType;
			char buf[128];
			memcpy(buf, s_szCmd, s_iCmdLen);
			buf[s_iCmdLen] = '\0';
			SetMode(vmNormal);
			if (type == ':') {
				RunExCommand(buf);
			} else {
				const bool forward = (type == '/');
				if (buf[0]) {
					memcpy(s_szLastSearch, buf, sizeof(s_szLastSearch) - 1);
					s_szLastSearch[sizeof(s_szLastSearch) - 1] = '\0';
					s_iLastSearchDir = forward ? 1 : -1;
					SearchRun(true);
					SearchHighlightAll(s_szLastSearch);
				} else if (s_szLastSearch[0]) {
					// bare /<Enter> or ?<Enter> repeats the previous search
					s_iLastSearchDir = forward ? 1 : -1;
					SearchRun(false);
				}
			}
			return true;
		}
		if (ch == 8) {
			if (s_iCmdLen > 0) s_szCmd[--s_iCmdLen] = '\0';
			CaretFeedback();
			return true;
		}
		if (ch >= 32 && ch < 127) {
			if (s_bPendingReg) {
				s_bPendingReg = false;
				s_cPendingReg = (char)ch;
				return true;
			}
			if (s_iCmdLen < (int)sizeof(s_szCmd) - 1) {
				s_szCmd[s_iCmdLen++] = (char)ch;
				s_szCmd[s_iCmdLen] = '\0';
				CaretFeedback();
			}
		}
		return true;
	}

	if (s_bPendingReg && s_iMode != vmVisual && s_iMode != vmVisualLine) {
		s_bPendingReg = false;
		s_cPendingReg = (char)ch;
		return true;
	}

	// counts
	if (ch >= L'1' && ch <= L'9') {
		s_iCount = s_iCount * 10 + (ch - L'0');
		return true;
	}
	if (ch == L'0' && s_iCount > 0) {
		s_iCount = s_iCount * 10;
		return true;
	}

	if (s_iMode == vmVisual || s_iMode == vmVisualLine) {
		if (HandleVisualKey((int)ch)) return true;
		Sci_Position target = 0;
		bool linewise = false;
		if (DoMotion((int)ch, s_iCount > 0 ? s_iCount : 1, target, linewise)) {
			s_iCount = 0;
			Sci(SCI_SETSEL, (WPARAM)s_iVisualAnchor, (LPARAM)target);
			if (s_iMode == vmVisualLine) {
				const Sci_Position a = (Sci_Position)Sci(SCI_GETSELECTIONSTART);
				const Sci_Position b = (Sci_Position)Sci(SCI_GETSELECTIONEND);
				Sci(SCI_SETSELEOLFILLED, 1);
				Sci(SCI_SETSEL, (WPARAM)LineFirstPos(LineOf(a < b ? a : b)),
					(LPARAM)LineStartAfter(LineOf(a < b ? b : a)));
			}
		}
		return true;
	}

	if (ch >= 32 && ch < 127) {
		HandleNormalKey((int)ch);
	}
	return true;
}

static bool OnKeyDown(UINT vk) noexcept {
	if (!s_bEnabled) return false;
	if (s_iMode == vmInsert || s_iMode == vmReplace) {
		if (vk == VK_ESCAPE) {
			SetMode(vmNormal);
			const Sci_Position caret = Caret();
			const Sci_Position lineStart = LineFirstPos(LineOf(caret));
			if (caret > lineStart) SetCaret(SciCall_PositionBefore(caret));
			return true;
		}
		return false;
	}
	if (vk == VK_ESCAPE) {
		SetMode(vmNormal);
		return true;
	}
	return false;
}

static LRESULT CALLBACK VimSubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR) noexcept {
	if (s_bEnabled) {
		switch (msg) {
		case WM_KEYDOWN:
			if ((GetKeyState(VK_CONTROL) & 0x8000) == 0) {
				if (OnKeyDown((UINT)wParam)) return 0;
			}
			break;
		case WM_CHAR:
			if (OnChar((WCHAR)wParam)) return 0;
			break;
		case WM_SIZE:
			BadgeReposition();
			break;
		case WM_LBUTTONDOWN:
			CaretFeedback();
			break;
		default:
			break;
		}
	}
	return DefSubclassProc(hwnd, msg, wParam, lParam);
}

}	// namespace

// ---------------------------------------------------------------------------
// public API
// ---------------------------------------------------------------------------

bool VimIsEnabled() noexcept {
	return s_bEnabled;
}

void VimRefreshTheme() noexcept {
	BadgeUpdate();
}

void VimSetEnabled(bool bEnable) noexcept {
	s_bEnabled = bEnable;
	if (bEnable) {
		if (!s_bInstalled && hwndEdit) VimInstall(hwndEdit);
		BadgeCreate();
		s_iMode = vmInsert;
		SetMode(vmNormal);
		ImeToggle(false);
	} else {
		ResetPending();
		s_iMode = vmInsert;
		ImeToggle(true);
		if (s_hEdit) {
			SearchClearHighlight();
			Sci(SCI_SETOVERTYPE, 0);
			Sci(SCI_SETCARETSTYLE, CARETSTYLE_LINE);
		}
	}
	CaretFeedback();
}

void VimInstall(HWND hwndEdit) noexcept {
	if (!hwndEdit) return;
	s_hEdit = hwndEdit;
	if (!s_bInstalled) {
		SetWindowSubclass(hwndEdit, VimSubclassProc, 0, 0);
		s_bInstalled = true;
	}
	BadgeCreate();
}
