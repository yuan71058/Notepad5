/******************************************************************************
*
*
* Notepad5
*
* UpdateChecker.cpp
*   Check for Updates / self-update support, following the update-channel
*   manifest format (yuan71058/update-channel):
*     mirror-first manifest fetch -> numeric version compare -> asset select ->
*     resumable download -> mandatory SHA-256 verify -> detached replace/restart.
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
#include <wincrypt.h>
#include <winhttp.h>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <cwchar>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include "config.h"
#include "SciCall.h"
#include "Helpers.h"
#include "DarkMode.h"
#include "Notepad4.h"
#include "Edit.h"
#include "Styles.h"
#include "Dialogs.h"
#include "UpdateChecker.h"
#include "resource.h"
#include "Version.h"

namespace {

// ---------------------------------------------------------------------------
// update manifest endpoints (latest.json in yuan71058/Notepad5)
// ---------------------------------------------------------------------------

constexpr LPCWSTR kUpdateManifestUrls[] = {
	L"https://ghgo.de5.net/raw.githubusercontent.com/yuan71058/Notepad5/main/latest.json",
	L"https://gh-proxy.com/raw.githubusercontent.com/yuan71058/Notepad5/main/latest.json",
	L"https://www.gh-proxy.cn/github/raw.githubusercontent.com/yuan71058/Notepad5/main/latest.json",
	L"https://gh.nxnow.top/raw.githubusercontent.com/yuan71058/Notepad5/main/latest.json",
	L"https://raw.githubusercontent.com/yuan71058/Notepad5/main/latest.json",
	L"https://ghgo.de5.net/github.com/yuan71058/Notepad5/releases/latest/download/latest.json",
	L"https://github.com/yuan71058/Notepad5/releases/latest/download/latest.json",
	L"https://gitee.com/yuan71058/notepad4/raw/main/latest.json",
};

constexpr LPCWSTR kUpdateMirrors[] = {
	L"https://ghgo.de5.net",
	L"https://gh-proxy.com",
	L"https://www.gh-proxy.cn/github",
	L"https://fastgit.cc",
	L"https://gh.07150721.xyz",
	L"https://gh.nxnow.top",
	L"https://ghproxy.net",
};

constexpr size_t kMaxManifestBytes = 512 * 1024;
constexpr size_t kDownloadBufferSize = 64 * 1024;

constexpr UINT WM_UPDATE_CHECK_RESULT = WM_APP + 0x40;
constexpr UINT WM_UPDATE_PROGRESS = WM_APP + 0x41;
constexpr UINT WM_UPDATE_DOWNLOAD_RESULT = WM_APP + 0x42;

// ---------------------------------------------------------------------------
// Localized text helpers
// ---------------------------------------------------------------------------

std::wstring UpdateString(UINT id) {
	WCHAR buf[512];
	buf[0] = L'\0';
	GetString(id, buf, COUNTOF(buf));
	return buf;
}

std::wstring FormatUpdateString1(UINT id, LPCWSTR arg1) {
	WCHAR fmt[512];
	GetString(id, fmt, COUNTOF(fmt));
	WCHAR buf[1024];
	wsprintfW(buf, fmt, arg1);
	return buf;
}

std::wstring FormatUpdateString2(UINT id, LPCWSTR arg1, LPCWSTR arg2) {
	WCHAR fmt[512];
	GetString(id, fmt, COUNTOF(fmt));
	WCHAR buf[1024];
	wsprintfW(buf, fmt, arg1, arg2);
	return buf;
}

std::wstring ToLowerAscii(std::wstring s) {
	for (wchar_t &c : s) {
		if (c >= L'A' && c <= L'Z') {
			c = static_cast<wchar_t>(c - L'A' + L'a');
		}
	}
	return s;
}

bool ContainsAscii(const std::wstring& haystack, LPCWSTR needle) {
	return haystack.find(needle) != std::wstring::npos;
}

std::wstring FormatBytes(unsigned long long bytes) {
	if (bytes >= 1024ULL * 1024ULL) {
		const unsigned long long tenths = (bytes * 10ULL + (1024ULL * 1024ULL) / 2ULL) / (1024ULL * 1024ULL);
		return std::to_wstring(tenths / 10ULL) + L"." + std::to_wstring(tenths % 10ULL) + L" MB";
	}
	if (bytes >= 1024ULL) {
		return std::to_wstring((bytes + 512ULL) / 1024ULL) + L" KB";
	}
	return std::to_wstring(bytes) + L" B";
}

std::wstring JoinPath(const std::wstring& dir, LPCWSTR name) {
	std::wstring result = dir;
	if (!result.empty() && result.back() != L'\\' && result.back() != L'/') {
		result.push_back(L'\\');
	}
	result += name;
	return result;
}

std::wstring GetLocalVersion() {
	return VERSION_FILEVERSION;
}

std::wstring GetSystemErrorText(DWORD code) {
	LPWSTR lpMsgBuf = nullptr;
	FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
		nullptr, code, 0, reinterpret_cast<LPWSTR>(&lpMsgBuf), 0, nullptr);
	std::wstring text;
	if (lpMsgBuf != nullptr) {
		text = lpMsgBuf;
		LocalFree(lpMsgBuf);
		while (!text.empty() && (text.back() == L'\r' || text.back() == L'\n' || text.back() == L' ' || text.back() == L'.')) {
			text.pop_back();
		}
	}
	if (text.empty()) {
		text = L"error";
	}
	return text + L" (" + std::to_wstring(code) + L")";
}

// Convert the manifest's \n line endings to \r\n for an EDIT control.
std::wstring ToEditText(const std::wstring& text) {
	std::wstring out;
	out.reserve(text.size() + text.size() / 16);
	wchar_t prev = L'\0';
	for (wchar_t c : text) {
		if (c == L'\n' && prev != L'\r') {
			out.push_back(L'\r');
		}
		out.push_back(c);
		prev = c;
	}
	return out;
}

// ---------------------------------------------------------------------------
// Minimal JSON parser (objects, arrays, strings, numbers, bool, null)
// ---------------------------------------------------------------------------

struct JsonValue {
	enum class Type { Null, Bool, Number, String, Array, Object };

	Type type = Type::Null;
	bool boolean = false;
	std::wstring text; // string value, or number token
	std::vector<JsonValue> items;
	std::vector<std::pair<std::wstring, JsonValue>> members;

	const JsonValue *Find(const wchar_t *key) const {
		if (type != Type::Object) {
			return nullptr;
		}
		for (const auto &member : members) {
			if (member.first == key) {
				return &member.second;
			}
		}
		return nullptr;
	}

	const std::wstring *GetString(const wchar_t *key) const {
		const JsonValue *value = Find(key);
		return (value != nullptr && value->type == Type::String) ? &value->text : nullptr;
	}
};

class JsonParser {
public:
	explicit JsonParser(const std::wstring &input) : input_(input) {}

	bool Parse(JsonValue &out) {
		SkipWhitespace();
		if (!ParseValue(out, 0)) {
			return false;
		}
		SkipWhitespace();
		return pos_ == input_.size();
	}

private:
	bool SkipWhitespace() {
		while (pos_ < input_.size()) {
			const wchar_t c = input_[pos_];
			if (c == L' ' || c == L'\t' || c == L'\r' || c == L'\n') {
				++pos_;
			} else {
				break;
			}
		}
		return true;
	}

	bool ParseValue(JsonValue &out, int depth) {
		if (depth > 24 || pos_ >= input_.size()) {
			return false;
		}
		SkipWhitespace();
		if (pos_ >= input_.size()) {
			return false;
		}
		const wchar_t c = input_[pos_];
		if (c == L'{') {
			return ParseObject(out, depth + 1);
		}
		if (c == L'[') {
			return ParseArray(out, depth + 1);
		}
		if (c == L'"') {
			out.type = JsonValue::Type::String;
			return ParseString(out.text);
		}
		if (c == L't' && input_.compare(pos_, 4, L"true") == 0) {
			pos_ += 4;
			out.type = JsonValue::Type::Bool;
			out.boolean = true;
			return true;
		}
		if (c == L'f' && input_.compare(pos_, 5, L"false") == 0) {
			pos_ += 5;
			out.type = JsonValue::Type::Bool;
			out.boolean = false;
			return true;
		}
		if (c == L'n' && input_.compare(pos_, 4, L"null") == 0) {
			pos_ += 4;
			out.type = JsonValue::Type::Null;
			return true;
		}
		if (c == L'-' || (c >= L'0' && c <= L'9')) {
			return ParseNumber(out);
		}
		return false;
	}

	bool ParseObject(JsonValue &out, int depth) {
		++pos_; // '{'
		out.type = JsonValue::Type::Object;
		SkipWhitespace();
		if (pos_ < input_.size() && input_[pos_] == L'}') {
			++pos_;
			return true;
		}
		while (pos_ < input_.size()) {
			SkipWhitespace();
			if (pos_ >= input_.size() || input_[pos_] != L'"') {
				return false;
			}
			std::wstring key;
			if (!ParseString(key)) {
				return false;
			}
			SkipWhitespace();
			if (pos_ >= input_.size() || input_[pos_] != L':') {
				return false;
			}
			++pos_;
			JsonValue value;
			if (!ParseValue(value, depth)) {
				return false;
			}
			out.members.emplace_back(std::move(key), std::move(value));
			SkipWhitespace();
			if (pos_ >= input_.size()) {
				return false;
			}
			if (input_[pos_] == L',') {
				++pos_;
				continue;
			}
			if (input_[pos_] == L'}') {
				++pos_;
				return true;
			}
			return false;
		}
		return false;
	}

	bool ParseArray(JsonValue &out, int depth) {
		++pos_; // '['
		out.type = JsonValue::Type::Array;
		SkipWhitespace();
		if (pos_ < input_.size() && input_[pos_] == L']') {
			++pos_;
			return true;
		}
		while (pos_ < input_.size()) {
			JsonValue value;
			if (!ParseValue(value, depth)) {
				return false;
			}
			out.items.push_back(std::move(value));
			SkipWhitespace();
			if (pos_ >= input_.size()) {
				return false;
			}
			if (input_[pos_] == L',') {
				++pos_;
				continue;
			}
			if (input_[pos_] == L']') {
				++pos_;
				return true;
			}
			return false;
		}
		return false;
	}

	bool ParseString(std::wstring &out) {
		if (pos_ >= input_.size() || input_[pos_] != L'"') {
			return false;
		}
		++pos_;
		while (pos_ < input_.size()) {
			wchar_t c = input_[pos_++];
			if (c == L'"') {
				return true;
			}
			if (c < 0x20) {
				return false;
			}
			if (c != L'\\') {
				out.push_back(c);
				continue;
			}
			if (pos_ >= input_.size()) {
				return false;
			}
			const wchar_t esc = input_[pos_++];
			switch (esc) {
			case L'"':
			case L'\\':
			case L'/':
				out.push_back(esc);
				break;
			case L'b':
				out.push_back(L'\b');
				break;
			case L'f':
				out.push_back(L'\f');
				break;
			case L'n':
				out.push_back(L'\n');
				break;
			case L'r':
				out.push_back(L'\r');
				break;
			case L't':
				out.push_back(L'\t');
				break;
			case L'u': {
				unsigned int code = 0;
				if (!ParseHex4(code)) {
					return false;
				}
				if (code >= 0xD800 && code <= 0xDBFF && pos_ + 1 < input_.size()
					&& input_[pos_] == L'\\' && input_[pos_ + 1] == L'u') {
					const size_t save = pos_;
					pos_ += 2;
					unsigned int low = 0;
					if (ParseHex4(low) && low >= 0xDC00 && low <= 0xDFFF) {
						code = 0x10000 + ((code - 0xD800) << 10) + (low - 0xDC00);
					} else {
						pos_ = save;
					}
				}
				if (code >= 0x10000) {
					out.push_back(static_cast<wchar_t>(0xD800 + ((code - 0x10000) >> 10)));
					out.push_back(static_cast<wchar_t>(0xDC00 + ((code - 0x10000) & 0x3FF)));
				} else {
					out.push_back(static_cast<wchar_t>(code));
				}
				break;
			}
			default:
				return false;
			}
		}
		return false;
	}

	bool ParseHex4(unsigned int &code) {
		if (pos_ + 4 > input_.size()) {
			return false;
		}
		code = 0;
		for (int i = 0; i < 4; ++i) {
			const wchar_t c = input_[pos_++];
			code <<= 4;
			if (c >= L'0' && c <= L'9') {
				code |= static_cast<unsigned int>(c - L'0');
			} else if (c >= L'a' && c <= L'f') {
				code |= static_cast<unsigned int>(c - L'a' + 10);
			} else if (c >= L'A' && c <= L'F') {
				code |= static_cast<unsigned int>(c - L'A' + 10);
			} else {
				return false;
			}
		}
		return true;
	}

	bool ParseNumber(JsonValue &out) {
		const size_t start = pos_;
		if (input_[pos_] == L'-') {
			++pos_;
		}
		while (pos_ < input_.size()) {
			const wchar_t c = input_[pos_];
			if ((c >= L'0' && c <= L'9') || c == L'.' || c == L'e' || c == L'E' || c == L'+' || c == L'-') {
				++pos_;
			} else {
				break;
			}
		}
		if (pos_ == start) {
			return false;
		}
		out.type = JsonValue::Type::Number;
		out.text = input_.substr(start, pos_ - start);
		return true;
	}

	const std::wstring &input_;
	size_t pos_ = 0;
};

// ---------------------------------------------------------------------------
// update-channel manifest model
// ---------------------------------------------------------------------------

struct ManifestAsset {
	std::wstring name;
	std::wstring platform;
	std::wstring variant;
	std::wstring sha256;
	std::wstring url;
	unsigned long long size = 0;
};

struct Manifest {
	std::wstring app;
	std::wstring version;
	std::wstring channel;
	std::wstring tag;
	std::wstring notes;
	std::vector<ManifestAsset> assets;
};

std::wstring TrimWhitespace(const std::wstring &text) {
	size_t start = 0;
	size_t end = text.size();
	while (start < end && (text[start] == L' ' || text[start] == L'\t' || text[start] == L'\r' || text[start] == L'\n')) {
		++start;
	}
	while (end > start && (text[end - 1] == L' ' || text[end - 1] == L'\t' || text[end - 1] == L'\r' || text[end - 1] == L'\n')) {
		--end;
	}
	return text.substr(start, end - start);
}

std::wstring NormalizeSha256(std::wstring sha) {
	sha = TrimWhitespace(sha);
	if (sha.size() > 7 && _wcsnicmp(sha.c_str(), L"sha256:", 7) == 0) {
		sha = sha.substr(7);
	}
	sha = TrimWhitespace(sha);
	for (wchar_t &c : sha) {
		if (c >= L'a' && c <= L'f') {
			c = static_cast<wchar_t>(c - L'a' + L'A');
		}
	}
	return sha;
}

bool IsSha256Hex(const std::wstring &sha) {
	if (sha.size() != 64) {
		return false;
	}
	for (wchar_t c : sha) {
		if (!((c >= L'0' && c <= L'9') || (c >= L'A' && c <= L'F'))) {
			return false;
		}
	}
	return true;
}

bool ParseManifest(const std::wstring &json, Manifest &manifest, std::wstring &error) {
	JsonValue root;
	JsonParser parser(json);
	if (!parser.Parse(root) || root.type != JsonValue::Type::Object) {
		error = UpdateString(IDS_UPDATE_ERR_PARSE);
		return false;
	}
	if (const auto *app = root.GetString(L"app")) {
		manifest.app = *app;
	}
	if (const auto *version = root.GetString(L"version")) {
		manifest.version = TrimWhitespace(*version);
	}
	if (const auto *channel = root.GetString(L"channel")) {
		manifest.channel = *channel;
	}
	if (const auto *tag = root.GetString(L"tag")) {
		manifest.tag = *tag;
	}
	if (const auto *notes = root.GetString(L"notes")) {
		manifest.notes = *notes;
	}
	if (manifest.version.empty()) {
		error = UpdateString(IDS_UPDATE_ERR_MANIFEST_VERSION);
		return false;
	}
	const JsonValue *assets = root.Find(L"assets");
	if (assets != nullptr && assets->type == JsonValue::Type::Array) {
		for (const JsonValue &item : assets->items) {
			if (item.type != JsonValue::Type::Object) {
				continue;
			}
			ManifestAsset asset;
			if (const auto *name = item.GetString(L"name")) {
				asset.name = *name;
			}
			if (const auto *platform = item.GetString(L"platform")) {
				asset.platform = *platform;
			}
			if (const auto *variant = item.GetString(L"variant")) {
				asset.variant = *variant;
			}
			if (const auto *sha = item.GetString(L"sha256")) {
				asset.sha256 = NormalizeSha256(*sha);
			}
			if (const auto *url = item.GetString(L"url")) {
				asset.url = *url;
			}
			if (const JsonValue *size = item.Find(L"size");
				size != nullptr && size->type == JsonValue::Type::Number) {
				asset.size = static_cast<unsigned long long>(wcstoull(size->text.c_str(), nullptr, 10));
			}
			manifest.assets.push_back(std::move(asset));
		}
	}
	return true;
}

// Numeric dotted version compare: 1.10.0 > 1.9.0, optional leading v.
void ParseVersion(const std::wstring &version, unsigned int parts[4]) {
	parts[0] = parts[1] = parts[2] = parts[3] = 0;
	size_t pos = 0;
	for (int index = 0; index < 4 && pos < version.size();) {
		while (pos < version.size() && (version[pos] < L'0' || version[pos] > L'9')) {
			++pos;
		}
		if (pos >= version.size()) {
			break;
		}
		unsigned int value = 0;
		while (pos < version.size() && version[pos] >= L'0' && version[pos] <= L'9') {
			value = value * 10U + static_cast<unsigned int>(version[pos] - L'0');
			++pos;
		}
		parts[index++] = value;
	}
}

bool IsRemoteNewer(const std::wstring &remote, const std::wstring &local) {
	unsigned int remoteParts[4];
	unsigned int localParts[4];
	ParseVersion(remote, remoteParts);
	ParseVersion(local, localParts);
	for (int i = 0; i < 4; ++i) {
		if (remoteParts[i] != localParts[i]) {
			return remoteParts[i] > localParts[i];
		}
	}
	return false;
}

bool EndsWith(const std::wstring &text, LPCWSTR suffix) {
	const size_t len = wcslen(suffix);
	return text.size() >= len && text.compare(text.size() - len, len, suffix) == 0;
}

std::wstring GetCurrentVariant() {
#if NP2_ENABLE_EMBED_LOCALE_DLL
	return L"single";
#elif NP2_DEFAULT_UILANGUAGE == 1033
	return L"folder-en";
#else
	return L"folder-zh";
#endif
}

bool SelectAsset(const Manifest &manifest, ManifestAsset &chosen, std::wstring &error) {
#if defined(_WIN64)
	const wchar_t *wantArch = L"win64";
	const wchar_t *otherArch = L"win32";
	const wchar_t *wantPlatform = L"win-x64";
	const wchar_t *otherPlatform = L"win-x86";
#else
	const wchar_t *wantArch = L"win32";
	const wchar_t *otherArch = L"win64";
	const wchar_t *wantPlatform = L"win-x86";
	const wchar_t *otherPlatform = L"win-x64";
#endif
	const std::wstring wantVariant = GetCurrentVariant();
	int bestScore = -1;
	for (const ManifestAsset &asset : manifest.assets) {
		const std::wstring low = ToLowerAscii(asset.name);
		if (!ContainsAscii(low, L"notepad5")) {
			continue;
		}
		const bool isZip = EndsWith(low, L".zip");
		const bool isExe = EndsWith(low, L".exe");
		if (!isZip && !isExe) {
			continue;
		}
		std::wstring variant = ToLowerAscii(asset.variant);
		if (variant.empty()) {
			// Backward compatibility for manifests without a variant field.
			const bool hasFolder = ContainsAscii(low, L"folder");
			const bool hasZh = ContainsAscii(low, L"-zh");
			const bool hasEn = ContainsAscii(low, L"-en");
			if (hasFolder) {
				if (hasZh) {
					variant = L"folder-zh";
				} else if (hasEn) {
					variant = L"folder-en";
				} else {
					continue;
				}
			} else {
				if (hasZh || hasEn) {
					continue;
				}
				variant = L"single";
			}
		}
		if (variant != wantVariant) {
			continue;
		}
		int score = 0;
		if (ContainsAscii(low, wantArch)) {
			score += 4;
		} else if (ContainsAscii(low, otherArch)) {
			continue;
		}
		if (!asset.platform.empty()) {
			const std::wstring platform = ToLowerAscii(asset.platform);
			if (platform == wantPlatform) {
				score += 3;
			} else if (platform == otherPlatform) {
				continue;
			}
		}
		score += isZip ? 2 : 1;
		if (score > bestScore) {
			bestScore = score;
			chosen = asset;
			chosen.variant = wantVariant;
		}
	}
	if (bestScore < 0) {
		error = UpdateString(IDS_UPDATE_ERR_NO_ASSET);
		return false;
	}
	if (chosen.url.empty()) {
		error = UpdateString(IDS_UPDATE_ERR_NO_ASSET);
		return false;
	}
	if (!IsSha256Hex(chosen.sha256)) {
		error = UpdateString(IDS_UPDATE_ERR_NO_SHA);
		return false;
	}
	return true;
}

// ---------------------------------------------------------------------------
// Cancellation token shared between dialog and worker thread
// ---------------------------------------------------------------------------

struct CancelToken {
	HANDLE event = CreateEventW(nullptr, TRUE, FALSE, nullptr);

	CancelToken() = default;
	~CancelToken() {
		if (event != nullptr) {
			CloseHandle(event);
		}
	}
	CancelToken(const CancelToken &) = delete;
	CancelToken &operator=(const CancelToken &) = delete;

	void Cancel() const noexcept {
		if (event != nullptr) {
			SetEvent(event);
		}
	}
	bool IsCancelled() const noexcept {
		return event != nullptr && WaitForSingleObject(event, 0) == WAIT_OBJECT_0;
	}
};

// ---------------------------------------------------------------------------
// WinHTTP helpers
// ---------------------------------------------------------------------------

struct WinHttpHandle {
	HINTERNET h = nullptr;

	explicit WinHttpHandle(HINTERNET handle = nullptr) noexcept : h(handle) {}
	~WinHttpHandle() {
		if (h != nullptr) {
			WinHttpCloseHandle(h);
		}
	}
	WinHttpHandle(const WinHttpHandle &) = delete;
	WinHttpHandle &operator=(const WinHttpHandle &) = delete;
};

struct ParsedHttpUrl {
	std::wstring host;
	std::wstring path;
	INTERNET_PORT port = INTERNET_DEFAULT_HTTPS_PORT;
	bool secure = true;
};

bool ParseHttpUrl(const std::wstring &url, ParsedHttpUrl &out) {
	const size_t schemeEnd = url.find(L"://");
	if (schemeEnd == std::wstring::npos) {
		return false;
	}
	const std::wstring scheme = ToLowerAscii(url.substr(0, schemeEnd));
	if (scheme == L"https") {
		out.secure = true;
		out.port = INTERNET_DEFAULT_HTTPS_PORT;
	} else if (scheme == L"http") {
		out.secure = false;
		out.port = INTERNET_DEFAULT_HTTP_PORT;
	} else {
		return false;
	}
	const size_t hostStart = schemeEnd + 3;
	const size_t slash = url.find(L'/', hostStart);
	std::wstring authority = (slash == std::wstring::npos)
		? url.substr(hostStart) : url.substr(hostStart, slash - hostStart);
	const size_t at = authority.rfind(L'@');
	if (at != std::wstring::npos) {
		authority = authority.substr(at + 1);
	}
	if (authority.empty()) {
		return false;
	}
	if (authority[0] == L'[') {
		const size_t close = authority.find(L']');
		if (close == std::wstring::npos) {
			return false;
		}
		out.host = authority.substr(0, close + 1);
		if (close + 1 < authority.size() && authority[close + 1] == L':') {
			const int parsedPort = _wtoi(authority.c_str() + close + 2);
			if (parsedPort > 0 && parsedPort < 65536) {
				out.port = static_cast<INTERNET_PORT>(parsedPort);
			}
		}
	} else {
		const size_t colon = authority.rfind(L':');
		if (colon != std::wstring::npos) {
			out.host = authority.substr(0, colon);
			const int parsedPort = _wtoi(authority.c_str() + colon + 1);
			if (parsedPort > 0 && parsedPort < 65536) {
				out.port = static_cast<INTERNET_PORT>(parsedPort);
			}
		} else {
			out.host = authority;
		}
	}
	if (out.host.empty()) {
		return false;
	}
	out.path = (slash == std::wstring::npos) ? L"/" : url.substr(slash);
	return true;
}

HINTERNET CreateHttpSession() {
	HINTERNET hSession = WinHttpOpen(L"Notepad5-Updater/1.0",
		WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
	if (hSession == nullptr) {
		return nullptr;
	}
	DWORD redirect = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
	WinHttpSetOption(hSession, WINHTTP_OPTION_REDIRECT_POLICY, &redirect, sizeof(redirect));
	DWORD protocols = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2;
#if defined(WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_1)
	protocols |= WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_1;
#endif
#if defined(WINHTTP_FLAG_SECURE_PROTOCOL_TLS1)
	protocols |= WINHTTP_FLAG_SECURE_PROTOCOL_TLS1;
#endif
	WinHttpSetOption(hSession, WINHTTP_OPTION_SECURE_PROTOCOLS, &protocols, sizeof(protocols));
	WinHttpSetTimeouts(hSession, 10000, 10000, 15000, 20000);
	return hSession;
}

enum class HttpOutcome { Ok, Cancelled, Error };

HttpOutcome FetchText(HINTERNET hSession, const std::wstring &url, const CancelToken &cancel,
	std::wstring &body, std::wstring &error) {
	ParsedHttpUrl parsed;
	if (!ParseHttpUrl(url, parsed)) {
		error = L"invalid URL";
		return HttpOutcome::Error;
	}
	WinHttpHandle hConnect(WinHttpConnect(hSession, parsed.host.c_str(), parsed.port, 0));
	if (!hConnect.h) {
		error = GetSystemErrorText(GetLastError());
		return HttpOutcome::Error;
	}
	WinHttpHandle hRequest(WinHttpOpenRequest(hConnect.h, L"GET", parsed.path.c_str(), nullptr,
		WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, parsed.secure ? WINHTTP_FLAG_SECURE : 0));
	if (!hRequest.h) {
		error = GetSystemErrorText(GetLastError());
		return HttpOutcome::Error;
	}
	if (!WinHttpSendRequest(hRequest.h, L"Accept: */*\r\nCache-Control: no-cache\r\n", static_cast<DWORD>(-1L),
		WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) {
		error = GetSystemErrorText(GetLastError());
		return HttpOutcome::Error;
	}
	if (cancel.IsCancelled()) {
		return HttpOutcome::Cancelled;
	}
	if (!WinHttpReceiveResponse(hRequest.h, nullptr)) {
		error = GetSystemErrorText(GetLastError());
		return HttpOutcome::Error;
	}
	DWORD status = 0;
	DWORD statusSize = sizeof(status);
	if (!WinHttpQueryHeaders(hRequest.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
		WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize, WINHTTP_NO_HEADER_INDEX)) {
		error = GetSystemErrorText(GetLastError());
		return HttpOutcome::Error;
	}
	if (status < 200 || status >= 300) {
		error = L"HTTP " + std::to_wstring(status);
		return HttpOutcome::Error;
	}
	std::string utf8;
	for (;;) {
		if (cancel.IsCancelled()) {
			return HttpOutcome::Cancelled;
		}
		DWORD available = 0;
		if (!WinHttpQueryDataAvailable(hRequest.h, &available)) {
			error = GetSystemErrorText(GetLastError());
			return HttpOutcome::Error;
		}
		if (available == 0) {
			break;
		}
		char buffer[16384];
		DWORD toRead = (available < sizeof(buffer)) ? available : static_cast<DWORD>(sizeof(buffer));
		DWORD bytesRead = 0;
		if (!WinHttpReadData(hRequest.h, buffer, toRead, &bytesRead)) {
			error = GetSystemErrorText(GetLastError());
			return HttpOutcome::Error;
		}
		if (bytesRead == 0) {
			break;
		}
		utf8.append(buffer, bytesRead);
		if (utf8.size() > kMaxManifestBytes) {
			error = UpdateString(IDS_UPDATE_ERR_PARSE);
			return HttpOutcome::Error;
		}
	}
	if (utf8.size() >= 3 && static_cast<unsigned char>(utf8[0]) == 0xEF
		&& static_cast<unsigned char>(utf8[1]) == 0xBB && static_cast<unsigned char>(utf8[2]) == 0xBF) {
		utf8.erase(0, 3);
	}
	if (utf8.empty()) {
		error = UpdateString(IDS_UPDATE_ERR_PARSE);
		return HttpOutcome::Error;
	}
	const int wideLen = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
	if (wideLen <= 0) {
		error = UpdateString(IDS_UPDATE_ERR_PARSE);
		return HttpOutcome::Error;
	}
	body.resize(static_cast<size_t>(wideLen));
	MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), body.data(), wideLen);
	return HttpOutcome::Ok;
}

// Add the mirror A/B forms followed by the original URL (update-channel order).
void BuildDownloadCandidates(const std::wstring &url, std::vector<std::wstring> &candidates) {
	const bool isGithub = url.find(L"github.com/") != std::wstring::npos
		|| url.find(L"githubusercontent.com/") != std::wstring::npos;
	if (isGithub) {
		std::wstring hostPath = url;
		const size_t pos = hostPath.find(L"://");
		if (pos != std::wstring::npos) {
			hostPath = hostPath.substr(pos + 3);
		}
		for (LPCWSTR mirror : kUpdateMirrors) {
			std::wstring base = mirror;
			while (!base.empty() && base.back() == L'/') {
				base.pop_back();
			}
			const std::wstring formA = base + L"/" + url;
			const std::wstring formB = base + L"/" + hostPath;
			if (std::find(candidates.begin(), candidates.end(), formA) == candidates.end()) {
				candidates.push_back(formA);
			}
			if (std::find(candidates.begin(), candidates.end(), formB) == candidates.end()) {
				candidates.push_back(formB);
			}
		}
	}
	if (std::find(candidates.begin(), candidates.end(), url) == candidates.end()) {
		candidates.push_back(url);
	}
}

unsigned long long GetExistingFileSize(const std::wstring &path) {
	WIN32_FILE_ATTRIBUTE_DATA data;
	if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &data)) {
		return 0;
	}
	if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
		return 0;
	}
	return (static_cast<unsigned long long>(data.nFileSizeHigh) << 32) | data.nFileSizeLow;
}

bool Sha256File(const std::wstring &path, std::wstring &hex) {
	HANDLE hFile = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (hFile == INVALID_HANDLE_VALUE) {
		return false;
	}
	HCRYPTPROV hProv = 0;
	HCRYPTHASH hHash = 0;
	bool ok = CryptAcquireContextW(&hProv, nullptr, nullptr, PROV_RSA_AES, CRYPT_VERIFYCONTEXT | CRYPT_SILENT) != FALSE;
	if (!ok) {
		ok = CryptAcquireContextW(&hProv, nullptr, nullptr, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT | CRYPT_SILENT) != FALSE;
	}
	if (ok) {
		ok = CryptCreateHash(hProv, CALG_SHA_256, 0, 0, &hHash) != FALSE;
	}
	BYTE buffer[65536];
	bool readOk = true;
	while (ok) {
		DWORD bytesRead = 0;
		if (!ReadFile(hFile, buffer, sizeof(buffer), &bytesRead, nullptr)) {
			readOk = false;
			break;
		}
		if (bytesRead == 0) {
			break;
		}
		if (!CryptHashData(hHash, buffer, bytesRead, 0)) {
			ok = false;
		}
	}
	ok = ok && readOk;
	BYTE digest[32];
	DWORD digestLen = sizeof(digest);
	if (ok) {
		ok = CryptGetHashParam(hHash, HP_HASHVAL, digest, &digestLen, 0) != FALSE && digestLen == sizeof(digest);
	}
	if (hHash != 0) {
		CryptDestroyHash(hHash);
	}
	if (hProv != 0) {
		CryptReleaseContext(hProv, 0);
	}
	CloseHandle(hFile);
	if (!ok) {
		return false;
	}
	static constexpr wchar_t kHex[] = L"0123456789ABCDEF";
	hex.resize(64);
	for (size_t i = 0; i < sizeof(digest); ++i) {
		hex[i * 2] = kHex[(digest[i] >> 4) & 0xF];
		hex[i * 2 + 1] = kHex[digest[i] & 0xF];
	}
	return true;
}

enum class AttemptOutcome { Ok, Cancelled, Error };

AttemptOutcome DownloadToPartFile(HINTERNET hSession, const std::wstring &url, const std::wstring &partPath,
	HWND hwndNotify, const CancelToken &cancel, std::wstring &error) {
	ParsedHttpUrl parsed;
	if (!ParseHttpUrl(url, parsed)) {
		error = L"invalid URL";
		return AttemptOutcome::Error;
	}
	unsigned long long offset = GetExistingFileSize(partPath);
	WinHttpHandle hConnect(WinHttpConnect(hSession, parsed.host.c_str(), parsed.port, 0));
	if (!hConnect.h) {
		error = GetSystemErrorText(GetLastError());
		return AttemptOutcome::Error;
	}
	WinHttpHandle hRequest(WinHttpOpenRequest(hConnect.h, L"GET", parsed.path.c_str(), nullptr,
		WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, parsed.secure ? WINHTTP_FLAG_SECURE : 0));
	if (!hRequest.h) {
		error = GetSystemErrorText(GetLastError());
		return AttemptOutcome::Error;
	}
	std::wstring headers = L"Accept: */*\r\n";
	if (offset > 0) {
		headers += L"Range: bytes=" + std::to_wstring(offset) + L"-\r\n";
	}
	if (!WinHttpAddRequestHeaders(hRequest.h, headers.c_str(), static_cast<DWORD>(-1L),
		WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE)) {
		error = GetSystemErrorText(GetLastError());
		return AttemptOutcome::Error;
	}
	if (!WinHttpSendRequest(hRequest.h, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)) {
		error = GetSystemErrorText(GetLastError());
		return AttemptOutcome::Error;
	}
	if (cancel.IsCancelled()) {
		return AttemptOutcome::Cancelled;
	}
	if (!WinHttpReceiveResponse(hRequest.h, nullptr)) {
		error = GetSystemErrorText(GetLastError());
		return AttemptOutcome::Error;
	}
	DWORD status = 0;
	DWORD statusSize = sizeof(status);
	if (!WinHttpQueryHeaders(hRequest.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
		WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize, WINHTTP_NO_HEADER_INDEX)) {
		error = GetSystemErrorText(GetLastError());
		return AttemptOutcome::Error;
	}
	if (status == 416) {
		error = L"HTTP 416";
		return AttemptOutcome::Error;
	}
	if (status != 200 && status != 206) {
		error = L"HTTP " + std::to_wstring(status);
		return AttemptOutcome::Error;
	}
	DWORD contentLength = 0;
	DWORD contentLengthSize = sizeof(contentLength);
	if (!WinHttpQueryHeaders(hRequest.h, WINHTTP_QUERY_CONTENT_LENGTH | WINHTTP_QUERY_FLAG_NUMBER,
		WINHTTP_HEADER_NAME_BY_INDEX, &contentLength, &contentLengthSize, WINHTTP_NO_HEADER_INDEX)) {
		contentLength = 0;
	}
	bool append = (status == 206 && offset > 0);
	if (!append) {
		offset = 0;
	}
	HANDLE hFile = CreateFileW(partPath.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr,
		append ? OPEN_EXISTING : CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (hFile == INVALID_HANDLE_VALUE) {
		error = GetSystemErrorText(GetLastError());
		return AttemptOutcome::Error;
	}
	if (append) {
		LARGE_INTEGER pos;
		pos.QuadPart = 0;
		SetFilePointerEx(hFile, pos, nullptr, FILE_END);
	}
	unsigned long long received = 0;
	int lastPercent = -2;
	DWORD lastTick = 0;
	auto fail = [&](const std::wstring &message) {
		CloseHandle(hFile);
		error = message;
		return AttemptOutcome::Error;
	};
	for (;;) {
		if (cancel.IsCancelled()) {
			CloseHandle(hFile);
			return AttemptOutcome::Cancelled;
		}
		DWORD available = 0;
		if (!WinHttpQueryDataAvailable(hRequest.h, &available)) {
			return fail(GetSystemErrorText(GetLastError()));
		}
		if (available == 0) {
			break;
		}
		char buffer[kDownloadBufferSize];
		DWORD toRead = (available < sizeof(buffer)) ? available : static_cast<DWORD>(sizeof(buffer));
		DWORD bytesRead = 0;
		if (!WinHttpReadData(hRequest.h, buffer, toRead, &bytesRead)) {
			return fail(GetSystemErrorText(GetLastError()));
		}
		if (bytesRead == 0) {
			break;
		}
		DWORD written = 0;
		if (!WriteFile(hFile, buffer, bytesRead, &written, nullptr) || written != bytesRead) {
			return fail(GetSystemErrorText(GetLastError()));
		}
		received += bytesRead;
		const unsigned long long totalNow = offset + received;
		unsigned long long total = 0;
		if (contentLength > 0) {
			total = offset + contentLength;
		}
		int percent = -1;
		if (total > 0) {
			percent = static_cast<int>((totalNow * 100ULL) / total);
			if (percent > 100) {
				percent = 100;
			}
		}
		const DWORD tick = GetTickCount();
		if (percent != lastPercent || lastTick == 0 || tick - lastTick >= 150) {
			lastPercent = percent;
			lastTick = tick;
			PostMessageW(hwndNotify, WM_UPDATE_PROGRESS, static_cast<WPARAM>(percent),
				static_cast<LPARAM>(totalNow > 0x7FFFFFFFULL ? 0x7FFFFFFFULL : totalNow));
		}
	}
	CloseHandle(hFile);
	if (contentLength > 0 && received < contentLength) {
		error = L"incomplete download";
		return AttemptOutcome::Error;
	}
	return AttemptOutcome::Ok;
}

// ---------------------------------------------------------------------------
// Worker tasks
// ---------------------------------------------------------------------------

struct CheckContext {
	HWND hwnd = nullptr;
	std::shared_ptr<CancelToken> cancel;
};

enum class CheckStatus { UpToDate, UpdateAvailable, Error, Cancelled };

struct CheckResult {
	CheckStatus status = CheckStatus::Error;
	Manifest manifest;
	ManifestAsset asset;
	std::wstring error;
};

std::vector<std::wstring> BuildManifestUrls() {
	std::vector<std::wstring> urls;
	WCHAR overrideUrl[2048];
	const DWORD len = GetEnvironmentVariableW(L"NOTEPAD5_UPDATE_MANIFEST_URL", overrideUrl, COUNTOF(overrideUrl));
	if (len > 0 && len < COUNTOF(overrideUrl)) {
		urls.emplace_back(overrideUrl);
		return urls;
	}
	const unsigned long long now = static_cast<unsigned long long>(time(nullptr));
	for (LPCWSTR url : kUpdateManifestUrls) {
		std::wstring candidate = url;
		if (candidate.find(L"raw.githubusercontent.com") != std::wstring::npos
			|| candidate.find(L"gitee.com/") != std::wstring::npos) {
			candidate += (candidate.find(L'?') == std::wstring::npos) ? L"?" : L"&";
			candidate += L"t=" + std::to_wstring(now);
		}
		urls.push_back(std::move(candidate));
	}
	return urls;
}

template <typename T>
void PostOwnedResult(HWND hwnd, UINT message, std::unique_ptr<T> result) {
	T *raw = result.release();
	if (!PostMessageW(hwnd, message, 0, reinterpret_cast<LPARAM>(raw))) {
		delete raw;
	}
}

DWORD WINAPI CheckThreadProc(LPVOID param) {
	std::unique_ptr<CheckContext> context(static_cast<CheckContext *>(param));
	auto result = std::make_unique<CheckResult>();
	try {
		WinHttpHandle hSession(CreateHttpSession());
		if (!hSession.h) {
			result->error = GetSystemErrorText(GetLastError());
			PostOwnedResult(context->hwnd, WM_UPDATE_CHECK_RESULT, std::move(result));
			return 0;
		}
		std::wstring lastNetworkError;
		bool parseFailed = false;
		bool gotManifest = false;
		Manifest manifest;
		const std::vector<std::wstring> urls = BuildManifestUrls();
		for (const std::wstring &url : urls) {
			if (context->cancel->IsCancelled()) {
				result->status = CheckStatus::Cancelled;
				PostOwnedResult(context->hwnd, WM_UPDATE_CHECK_RESULT, std::move(result));
				return 0;
			}
			std::wstring body;
			std::wstring error;
			const HttpOutcome outcome = FetchText(hSession.h, url, *context->cancel, body, error);
			if (outcome == HttpOutcome::Cancelled) {
				result->status = CheckStatus::Cancelled;
				PostOwnedResult(context->hwnd, WM_UPDATE_CHECK_RESULT, std::move(result));
				return 0;
			}
			if (outcome == HttpOutcome::Error) {
				lastNetworkError = error;
				continue;
			}
			Manifest parsed;
			std::wstring parseError;
			if (ParseManifest(body, parsed, parseError)) {
				manifest = std::move(parsed);
				gotManifest = true;
				break;
			}
			parseFailed = true;
		}
		if (!gotManifest) {
			if (parseFailed) {
				result->error = UpdateString(IDS_UPDATE_ERR_PARSE);
			} else if (!lastNetworkError.empty()) {
				result->error = UpdateString(IDS_UPDATE_ERR_NETWORK) + L" (" + lastNetworkError + L")";
			} else {
				result->error = UpdateString(IDS_UPDATE_ERR_NETWORK);
			}
			PostOwnedResult(context->hwnd, WM_UPDATE_CHECK_RESULT, std::move(result));
			return 0;
		}
		const std::wstring localVersion = GetLocalVersion();
		result->manifest = std::move(manifest);
		if (!IsRemoteNewer(result->manifest.version, localVersion)) {
			result->status = CheckStatus::UpToDate;
			PostOwnedResult(context->hwnd, WM_UPDATE_CHECK_RESULT, std::move(result));
			return 0;
		}
		std::wstring assetError;
		if (!SelectAsset(result->manifest, result->asset, assetError)) {
			result->error = assetError;
			PostOwnedResult(context->hwnd, WM_UPDATE_CHECK_RESULT, std::move(result));
			return 0;
		}
		result->status = CheckStatus::UpdateAvailable;
	} catch (...) {
		result->status = CheckStatus::Error;
		result->error = UpdateString(IDS_UPDATE_ERR_NETWORK);
	}
	PostOwnedResult(context->hwnd, WM_UPDATE_CHECK_RESULT, std::move(result));
	return 0;
}

struct DownloadContext {
	HWND hwnd = nullptr;
	std::shared_ptr<CancelToken> cancel;
	std::wstring name;
	std::wstring url;
	std::wstring sha256;
	unsigned long long size = 0;
};

enum class DownloadStatus { Ok, Cancelled, Error };

struct DownloadResult {
	DownloadStatus status = DownloadStatus::Error;
	std::wstring filePath;
	std::wstring error;
};

bool EnsureUpdateTempDir(std::wstring &dir) {
	WCHAR tempPath[MAX_PATH];
	const DWORD len = GetTempPathW(COUNTOF(tempPath), tempPath);
	if (len == 0 || len >= COUNTOF(tempPath)) {
		return false;
	}
	dir = tempPath;
	if (!dir.empty() && dir.back() == L'\\') {
		dir.pop_back();
	}
	dir += L"\\Notepad5-update";
	if (!CreateDirectoryW(dir.c_str(), nullptr)) {
		const DWORD err = GetLastError();
		if (err != ERROR_ALREADY_EXISTS) {
			return false;
		}
	}
	return true;
}

std::wstring SanitizeFileName(const std::wstring &name) {
	size_t start = name.find_last_of(L"\\/");
	std::wstring base = (start == std::wstring::npos) ? name : name.substr(start + 1);
	for (wchar_t &c : base) {
		if (c < 0x20 || c == L'<' || c == L'>' || c == L':' || c == L'"'
			|| c == L'/' || c == L'\\' || c == L'|' || c == L'?' || c == L'*') {
			c = L'_';
		}
	}
	while (!base.empty() && (base.back() == L'.' || base.back() == L' ')) {
		base.pop_back();
	}
	if (base.empty() || base == L"." || base == L"..") {
		base = L"Notepad5-update.zip";
	}
	return base;
}

bool FileMatchesSha256(const std::wstring &path, const std::wstring &expectedSha) {
	if (GetExistingFileSize(path) == 0) {
		return false;
	}
	std::wstring actual;
	if (!Sha256File(path, actual)) {
		return false;
	}
	return _wcsicmp(actual.c_str(), expectedSha.c_str()) == 0;
}

DWORD WINAPI DownloadThreadProc(LPVOID param) {
	std::unique_ptr<DownloadContext> context(static_cast<DownloadContext *>(param));
	auto result = std::make_unique<DownloadResult>();
	try {
		std::wstring tempDir;
		if (!EnsureUpdateTempDir(tempDir)) {
			result->error = UpdateString(IDS_UPDATE_ERR_DOWNLOAD) + L" (" + GetSystemErrorText(GetLastError()) + L")";
			PostOwnedResult(context->hwnd, WM_UPDATE_DOWNLOAD_RESULT, std::move(result));
			return 0;
		}
		const std::wstring fileName = SanitizeFileName(context->name);
		const std::wstring destPath = JoinPath(tempDir, fileName.c_str());
		const std::wstring partPath = destPath + L".part";
		if (FileMatchesSha256(destPath, context->sha256)) {
			result->status = DownloadStatus::Ok;
			result->filePath = destPath;
			PostOwnedResult(context->hwnd, WM_UPDATE_DOWNLOAD_RESULT, std::move(result));
			return 0;
		}
		if (context->size > 0 && GetExistingFileSize(partPath) == context->size
			&& FileMatchesSha256(partPath, context->sha256)) {
			if (MoveFileExW(partPath.c_str(), destPath.c_str(), MOVEFILE_REPLACE_EXISTING)) {
				result->status = DownloadStatus::Ok;
				result->filePath = destPath;
				PostOwnedResult(context->hwnd, WM_UPDATE_DOWNLOAD_RESULT, std::move(result));
				return 0;
			}
		}
		if (context->size > 0 && GetExistingFileSize(partPath) >= context->size) {
			DeleteFileW(partPath.c_str());
		}
		WinHttpHandle hSession(CreateHttpSession());
		if (!hSession.h) {
			result->error = GetSystemErrorText(GetLastError());
			PostOwnedResult(context->hwnd, WM_UPDATE_DOWNLOAD_RESULT, std::move(result));
			return 0;
		}
		std::vector<std::wstring> candidates;
		BuildDownloadCandidates(context->url, candidates);
		std::wstring lastError;
		for (const std::wstring &candidate : candidates) {
			if (context->cancel->IsCancelled()) {
				result->status = DownloadStatus::Cancelled;
				PostOwnedResult(context->hwnd, WM_UPDATE_DOWNLOAD_RESULT, std::move(result));
				return 0;
			}
			std::wstring error;
			const AttemptOutcome outcome = DownloadToPartFile(hSession.h, candidate, partPath,
				context->hwnd, *context->cancel, error);
			if (outcome == AttemptOutcome::Cancelled) {
				result->status = DownloadStatus::Cancelled;
				PostOwnedResult(context->hwnd, WM_UPDATE_DOWNLOAD_RESULT, std::move(result));
				return 0;
			}
			if (outcome == AttemptOutcome::Error) {
				lastError = error;
				continue;
			}
			std::wstring actualSha;
			if (!Sha256File(partPath, actualSha)) {
				lastError = UpdateString(IDS_UPDATE_ERR_DOWNLOAD);
				continue;
			}
			if (_wcsicmp(actualSha.c_str(), context->sha256.c_str()) != 0) {
				DeleteFileW(partPath.c_str());
				lastError = UpdateString(IDS_UPDATE_ERR_SHA);
				continue;
			}
			if (!MoveFileExW(partPath.c_str(), destPath.c_str(), MOVEFILE_REPLACE_EXISTING)) {
				lastError = GetSystemErrorText(GetLastError());
				continue;
			}
			result->status = DownloadStatus::Ok;
			result->filePath = destPath;
			PostOwnedResult(context->hwnd, WM_UPDATE_DOWNLOAD_RESULT, std::move(result));
			return 0;
		}
		result->error = UpdateString(IDS_UPDATE_ERR_DOWNLOAD);
		if (!lastError.empty()) {
			result->error += L" (" + lastError + L")";
		}
	} catch (...) {
		result->error = UpdateString(IDS_UPDATE_ERR_DOWNLOAD);
	}
	PostOwnedResult(context->hwnd, WM_UPDATE_DOWNLOAD_RESULT, std::move(result));
	return 0;
}

// ---------------------------------------------------------------------------
// Apply: detached PowerShell script waits for exit, extracts Notepad5.exe from
// the zip, swaps it in with backup/rollback and restarts the new version.
// ---------------------------------------------------------------------------

constexpr const char *kApplyUpdateScript = R"PS(
param(
    [Parameter(Mandatory = $true)][string]$Package,
    [Parameter(Mandatory = $true)][string]$Target,
    [Parameter(Mandatory = $true)][int]$ParentPid,
    [Parameter(Mandatory = $true)][string]$LogPath,
    [Parameter(Mandatory = $true)][string]$Variant
)
$ErrorActionPreference = 'Stop'
function Write-Log([string]$Message) {
    try {
        Add-Content -LiteralPath $LogPath -Value ((Get-Date -Format 'yyyy-MM-dd HH:mm:ss') + ' ' + $Message) -Encoding UTF8
    } catch { }
}
function Get-SafePath([string]$Base, [string]$Relative) {
    $rel = $Relative -replace '/', '\'
    if ([string]::IsNullOrEmpty($rel) -or $rel.EndsWith('\')) { return $null }
    if ([IO.Path]::IsPathRooted($rel) -or $rel -match '(^|\\)\.\.(\\|$)') { throw "unsafe zip entry: $Relative" }
    $baseFull = [IO.Path]::GetFullPath($Base).TrimEnd('\') + '\'
    $full = [IO.Path]::GetFullPath((Join-Path $Base $rel))
    if (-not $full.StartsWith($baseFull, [StringComparison]::OrdinalIgnoreCase)) { throw "unsafe zip entry: $Relative" }
    return $full
}
$work = $null
$staged = $null
$backup = $Target + '.bak'
$backupRoot = $null
$replaced = $false
try {
    Write-Log "start package=$Package target=$Target pid=$ParentPid variant=$Variant"
    $deadline = (Get-Date).AddSeconds(60)
    while ((Get-Date) -lt $deadline) {
        $proc = Get-Process -Id $ParentPid -ErrorAction SilentlyContinue
        if (-not $proc) { break }
        Start-Sleep -Milliseconds 200
    }
    $proc = Get-Process -Id $ParentPid -ErrorAction SilentlyContinue
    if ($proc -and $proc.ProcessName -ieq 'Notepad5') {
        Write-Log "parent still running after timeout, stopping pid $ParentPid"
        try { Stop-Process -Id $ParentPid -Force -ErrorAction SilentlyContinue } catch { }
        Start-Sleep -Milliseconds 500
    }
    $work = Join-Path (Split-Path -Parent $LogPath) ('work-' + [guid]::NewGuid().ToString('N'))
    New-Item -ItemType Directory -Force -Path $work | Out-Null
    $targetDir = Split-Path -Parent $Target
    $newFile = $Package
    if ($Variant -like 'folder*') {
        if ([IO.Path]::GetExtension($Package).ToLowerInvariant() -ne '.zip') { throw 'folder package must be a zip archive' }
        Add-Type -AssemblyName System.IO.Compression.FileSystem
        $entries = @()
        $archive = [IO.Compression.ZipFile]::OpenRead($Package)
        try {
            foreach ($entry in $archive.Entries) {
                $rel = $entry.FullName -replace '/', '\'
                if ([string]::IsNullOrEmpty($rel) -or $rel.EndsWith('\')) { continue }
                $dest = Get-SafePath $targetDir $rel
                $stage = Get-SafePath $work $rel
                if (-not $stage) { throw "unsafe zip entry: $($entry.FullName)" }
                $stageDir = Split-Path -Parent $stage
                if (-not (Test-Path -LiteralPath $stageDir)) { New-Item -ItemType Directory -Force -Path $stageDir | Out-Null }
                $inStream = $entry.Open()
                try {
                    $outStream = [IO.File]::Create($stage)
                    try { $inStream.CopyTo($outStream) } finally { $outStream.Dispose() }
                } finally { $inStream.Dispose() }
                $entries += [pscustomobject]@{ Relative = $rel; Dest = $dest; Stage = $stage }
            }
        } finally { $archive.Dispose() }
        $required = @('Notepad5.exe', 'matepath.exe')
        if ($Variant -ieq 'folder-zh') { $required += 'locale\zh-Hans\Notepad5.dll' }
        foreach ($req in $required) {
            if (-not ($entries | Where-Object { $_.Relative -ieq $req })) { throw "package missing $req" }
        }
        $backupRoot = Join-Path $targetDir ('Notepad5.update-backup.' + $PID)
        for ($attempt = 1; $attempt -le 10; $attempt++) {
            if (Test-Path -LiteralPath $backupRoot) { Remove-Item -LiteralPath $backupRoot -Recurse -Force -ErrorAction SilentlyContinue }
            New-Item -ItemType Directory -Force -Path $backupRoot | Out-Null
            $done = @()
            try {
                foreach ($item in $entries) {
                    $destDir = Split-Path -Parent $item.Dest
                    if (-not (Test-Path -LiteralPath $destDir)) { New-Item -ItemType Directory -Force -Path $destDir | Out-Null }
                    $existed = Test-Path -LiteralPath $item.Dest
                    $stored = $null
                    if ($existed) {
                        $stored = Join-Path $backupRoot $item.Relative
                        $storedDir = Split-Path -Parent $stored
                        if (-not (Test-Path -LiteralPath $storedDir)) { New-Item -ItemType Directory -Force -Path $storedDir | Out-Null }
                        Move-Item -LiteralPath $item.Dest -Destination $stored -Force
                    }
                    $done += [pscustomobject]@{ Dest = $item.Dest; Stored = $stored; Existed = $existed }
                    Copy-Item -LiteralPath $item.Stage -Destination $item.Dest -Force
                }
                $replaced = $true
                break
            } catch {
                Write-Log ("folder replace attempt " + $attempt + " failed: " + $_.Exception.Message)
                for ($i = $done.Count - 1; $i -ge 0; $i--) {
                    $d = $done[$i]
                    if ($d.Stored -and (Test-Path -LiteralPath $d.Stored)) {
                        if (Test-Path -LiteralPath $d.Dest) { Remove-Item -LiteralPath $d.Dest -Force -ErrorAction SilentlyContinue }
                        $destDir = Split-Path -Parent $d.Dest
                        if (-not (Test-Path -LiteralPath $destDir)) { New-Item -ItemType Directory -Force -Path $destDir | Out-Null }
                        Move-Item -LiteralPath $d.Stored -Destination $d.Dest -Force -ErrorAction SilentlyContinue
                    } elseif (-not $d.Existed -and (Test-Path -LiteralPath $d.Dest)) {
                        Remove-Item -LiteralPath $d.Dest -Force -ErrorAction SilentlyContinue
                    }
                }
                Start-Sleep -Milliseconds 500
            }
        }
        if (-not $replaced) { throw 'could not replace folder files' }
    } else {
        if ([IO.Path]::GetExtension($Package).ToLowerInvariant() -eq '.zip') {
            Add-Type -AssemblyName System.IO.Compression.FileSystem
            $archive = [IO.Compression.ZipFile]::OpenRead($Package)
            try {
                $entry = $archive.Entries | Where-Object { $_.FullName -ieq 'Notepad5.exe' } | Select-Object -First 1
                if (-not $entry) { throw 'package does not contain Notepad5.exe' }
                $newFile = Join-Path $work 'Notepad5.exe'
                $inStream = $entry.Open()
                try {
                    $outStream = [IO.File]::Create($newFile)
                    try { $inStream.CopyTo($outStream) } finally { $outStream.Dispose() }
                } finally { $inStream.Dispose() }
            } finally { $archive.Dispose() }
        }
        if (-not (Test-Path -LiteralPath $newFile)) { throw "new program not found: $newFile" }
        $staged = Join-Path $targetDir ('Notepad5.new.' + $PID + '.tmp')
        for ($i = 1; $i -le 10; $i++) {
            try {
                Copy-Item -LiteralPath $newFile -Destination $staged -Force
                if (Test-Path -LiteralPath $backup) { Remove-Item -LiteralPath $backup -Force -ErrorAction SilentlyContinue }
                if (Test-Path -LiteralPath $Target) { Move-Item -LiteralPath $Target -Destination $backup -Force }
                try {
                    Move-Item -LiteralPath $staged -Destination $Target -Force
                } catch {
                    if (-not (Test-Path -LiteralPath $Target)) {
                        if (Test-Path -LiteralPath $backup) { Move-Item -LiteralPath $backup -Destination $Target -Force -ErrorAction SilentlyContinue }
                    }
                    throw
                }
                $replaced = $true
                break
            } catch {
                Write-Log ("replace attempt " + $i + " failed: " + $_.Exception.Message)
                Start-Sleep -Milliseconds 500
            }
        }
        if (-not $replaced) { throw 'could not replace target file' }
    }
    Write-Log 'replace ok'
    Start-Process -FilePath $Target -WorkingDirectory $targetDir
    Start-Sleep -Milliseconds 800
    if (Test-Path -LiteralPath $backup) { Remove-Item -LiteralPath $backup -Force -ErrorAction SilentlyContinue }
    if ($backupRoot -and (Test-Path -LiteralPath $backupRoot)) { Remove-Item -LiteralPath $backupRoot -Recurse -Force -ErrorAction SilentlyContinue }
    if (Test-Path -LiteralPath $Package) { Remove-Item -LiteralPath $Package -Force -ErrorAction SilentlyContinue }
    Write-Log 'success'
} catch {
    Write-Log ('error: ' + $_.Exception.Message)
    try {
        if ($Target -and (Test-Path -LiteralPath $Target)) {
            Start-Process -FilePath $Target -WorkingDirectory (Split-Path -Parent $Target)
        }
    } catch { }
} finally {
    if ($staged -and (Test-Path -LiteralPath $staged)) { Remove-Item -LiteralPath $staged -Force -ErrorAction SilentlyContinue }
    if ($work -and (Test-Path -LiteralPath $work)) { Remove-Item -LiteralPath $work -Recurse -Force -ErrorAction SilentlyContinue }
})PS";

std::wstring QuoteArgument(const std::wstring &arg) {
	std::wstring result = L"\"";
	size_t backslashes = 0;
	for (wchar_t c : arg) {
		if (c == L'\\') {
			++backslashes;
		} else if (c == L'"') {
			result.append(backslashes * 2 + 1, L'\\');
			result.push_back(L'"');
			backslashes = 0;
		} else {
			result.append(backslashes, L'\\');
			backslashes = 0;
			result.push_back(c);
		}
	}
	result.append(backslashes * 2, L'\\');
	result.push_back(L'"');
	return result;
}

bool IsProgramFolderWritable(std::wstring &exePath) {
	WCHAR modulePath[MAX_PATH];
	const DWORD len = GetModuleFileNameW(nullptr, modulePath, COUNTOF(modulePath));
	if (len == 0 || len >= COUNTOF(modulePath)) {
		return false;
	}
	exePath = modulePath;
	std::wstring folder = exePath;
	const size_t slash = folder.find_last_of(L"\\/");
	if (slash == std::wstring::npos) {
		return false;
	}
	folder.resize(slash);
	const std::wstring probe = folder + L"\\Notepad5.update." + std::to_wstring(GetCurrentProcessId()) + L".tmp";
	HANDLE hFile = CreateFileW(probe.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
		FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
	if (hFile == INVALID_HANDLE_VALUE) {
		return false;
	}
	CloseHandle(hFile);
	return true;
}

bool LaunchUpdateScript(const std::wstring &packagePath, const std::wstring &variant, std::wstring &error) {
	std::wstring targetExe;
	if (!IsProgramFolderWritable(targetExe)) {
		error = UpdateString(IDS_UPDATE_WRITE_DENIED);
		return false;
	}
	std::wstring tempDir;
	if (!EnsureUpdateTempDir(tempDir)) {
		error = GetSystemErrorText(GetLastError());
		return false;
	}
	const std::wstring scriptPath = JoinPath(tempDir, L"apply-update.ps1");
	const std::wstring logPath = JoinPath(tempDir, L"apply-update.log");
	HANDLE hScript = CreateFileW(scriptPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (hScript == INVALID_HANDLE_VALUE) {
		error = GetSystemErrorText(GetLastError());
		return false;
	}
	const DWORD scriptLen = static_cast<DWORD>(strlen(kApplyUpdateScript));
	DWORD written = 0;
	const BOOL writeOk = WriteFile(hScript, kApplyUpdateScript, scriptLen, &written, nullptr);
	CloseHandle(hScript);
	if (!writeOk || written != scriptLen) {
		error = GetSystemErrorText(GetLastError());
		return false;
	}
	WCHAR systemRoot[MAX_PATH];
	std::wstring powershell = L"powershell.exe";
	if (GetEnvironmentVariableW(L"SystemRoot", systemRoot, COUNTOF(systemRoot)) > 0) {
		std::wstring candidate = std::wstring(systemRoot) + L"\\System32\\WindowsPowerShell\\v1.0\\powershell.exe";
		if (GetFileAttributesW(candidate.c_str()) != INVALID_FILE_ATTRIBUTES) {
			powershell = candidate;
		}
	}
	std::wstring commandLine = QuoteArgument(powershell)
		+ L" -NoProfile -NonInteractive -ExecutionPolicy Bypass -WindowStyle Hidden -File " + QuoteArgument(scriptPath)
		+ L" -Package " + QuoteArgument(packagePath)
		+ L" -Target " + QuoteArgument(targetExe)
		+ L" -ParentPid " + std::to_wstring(GetCurrentProcessId())
		+ L" -LogPath " + QuoteArgument(logPath)
		+ L" -Variant " + QuoteArgument(variant);
	STARTUPINFOW startupInfo{};
	startupInfo.cb = sizeof(startupInfo);
	startupInfo.dwFlags = STARTF_USESHOWWINDOW;
	startupInfo.wShowWindow = SW_HIDE;
	PROCESS_INFORMATION processInfo{};
	std::vector<wchar_t> mutableCmd(commandLine.begin(), commandLine.end());
	mutableCmd.push_back(L'\0');
	const BOOL created = CreateProcessW(nullptr, mutableCmd.data(), nullptr, nullptr, FALSE,
		CREATE_NO_WINDOW, nullptr, tempDir.c_str(), &startupInfo, &processInfo);
	if (!created) {
		error = GetSystemErrorText(GetLastError());
		return false;
	}
	CloseHandle(processInfo.hThread);
	CloseHandle(processInfo.hProcess);
	return true;
}

// ---------------------------------------------------------------------------
// Update dialog
// ---------------------------------------------------------------------------

enum class UpdatePhase { Checking, Available, Downloading, Cancelling, Ready, FailedCheck, FailedDownload, UpToDate };

struct UpdateDialogState {
	HWND hwnd = nullptr;
	UpdatePhase phase = UpdatePhase::Checking;
	CheckResult check;
	std::shared_ptr<CancelToken> cancel;
	HFONT hBoldFont = nullptr;
	std::wstring downloadedFile;
	bool restartRequested = false;
};

UpdateDialogState *GetDialogState(HWND hwnd) {
	return reinterpret_cast<UpdateDialogState *>(GetWindowLongPtrW(hwnd, DWLP_USER));
}

void SetDlgText(HWND hwnd, int id, const std::wstring &text) {
	SetDlgItemTextW(hwnd, id, text.c_str());
}

void StartCheckWorker(UpdateDialogState *state) {
	state->phase = UpdatePhase::Checking;
	state->cancel = std::make_shared<CancelToken>();
	auto *context = new CheckContext{state->hwnd, state->cancel};
	HANDLE hThread = CreateThread(nullptr, 0, CheckThreadProc, context, 0, nullptr);
	if (hThread != nullptr) {
		CloseHandle(hThread);
	} else {
		const DWORD errorCode = GetLastError();
		delete context;
		state->phase = UpdatePhase::FailedCheck;
		SetDlgText(state->hwnd, IDC_UPDATE_STATUS,
			FormatUpdateString1(IDS_UPDATE_CHECK_FAILED, GetSystemErrorText(errorCode).c_str()));
		SetDlgText(state->hwnd, IDC_UPDATE_ACTION, UpdateString(IDS_UPDATE_BTN_RETRY));
		ShowWindow(GetDlgItem(state->hwnd, IDC_UPDATE_ACTION), SW_SHOW);
		EnableWindow(GetDlgItem(state->hwnd, IDC_UPDATE_ACTION), TRUE);
	}
}

void ShowProgress(HWND hwnd, bool visible) {
	ShowWindow(GetDlgItem(hwnd, IDC_UPDATE_PROGRESS), visible ? SW_SHOW : SW_HIDE);
}

void ShowActionButton(HWND hwnd, bool visible) {
	HWND hwndButton = GetDlgItem(hwnd, IDC_UPDATE_ACTION);
	ShowWindow(hwndButton, visible ? SW_SHOW : SW_HIDE);
	EnableWindow(hwndButton, visible ? TRUE : FALSE);
}

void StartDownloadWorker(UpdateDialogState *state) {
	state->phase = UpdatePhase::Downloading;
	state->cancel = std::make_shared<CancelToken>();
	ShowProgress(state->hwnd, true);
	SendDlgItemMessageW(state->hwnd, IDC_UPDATE_PROGRESS, PBM_SETRANGE32, 0, 100);
	SendDlgItemMessageW(state->hwnd, IDC_UPDATE_PROGRESS, PBM_SETPOS, 0, 0);
	ShowActionButton(state->hwnd, false);
	SetDlgText(state->hwnd, IDCANCEL, UpdateString(IDS_UPDATE_BTN_CANCEL));
	EnableWindow(GetDlgItem(state->hwnd, IDCANCEL), TRUE);
	SetDlgText(state->hwnd, IDC_UPDATE_STATUS,
		FormatUpdateString1(IDS_UPDATE_DOWNLOADING, state->check.asset.name.c_str()));
	auto *context = new DownloadContext{
		state->hwnd, state->cancel, state->check.asset.name, state->check.asset.url,
		state->check.asset.sha256, state->check.asset.size,
	};
	HANDLE hThread = CreateThread(nullptr, 0, DownloadThreadProc, context, 0, nullptr);
	if (hThread != nullptr) {
		CloseHandle(hThread);
	} else {
		const DWORD errorCode = GetLastError();
		delete context;
		state->phase = UpdatePhase::FailedDownload;
		ShowProgress(state->hwnd, false);
		SetDlgText(state->hwnd, IDC_UPDATE_STATUS,
			FormatUpdateString1(IDS_UPDATE_FAILED, GetSystemErrorText(errorCode).c_str()));
		SetDlgText(state->hwnd, IDC_UPDATE_ACTION, UpdateString(IDS_UPDATE_BTN_RETRY));
		ShowActionButton(state->hwnd, true);
	}
}

void ShowAvailableState(UpdateDialogState *state) {
	state->phase = UpdatePhase::Available;
	state->cancel.reset();
	ShowProgress(state->hwnd, false);
	ShowWindow(GetDlgItem(state->hwnd, IDC_UPDATE_NOTES), SW_SHOW);
	SetDlgText(state->hwnd, IDC_UPDATE_STATUS,
		FormatUpdateString2(IDS_UPDATE_AVAILABLE, state->check.manifest.version.c_str(), GetLocalVersion().c_str()));
	std::wstring notes = state->check.manifest.notes;
	if (notes.empty()) {
		notes = UpdateString(IDS_UPDATE_NO_NOTES);
	}
	std::wstring notesText;
	if (state->check.asset.size > 0) {
		notesText = FormatUpdateString1(IDS_UPDATE_PACKAGE_SIZE, FormatBytes(state->check.asset.size).c_str());
		notesText += L"\r\n\r\n";
	}
	notesText += notes;
	SetDlgText(state->hwnd, IDC_UPDATE_NOTES, ToEditText(notesText));
	SetDlgText(state->hwnd, IDC_UPDATE_ACTION, UpdateString(IDS_UPDATE_BTN_DOWNLOAD));
	ShowActionButton(state->hwnd, true);
	SetDlgText(state->hwnd, IDCANCEL, UpdateString(IDS_UPDATE_BTN_CANCEL));
	EnableWindow(GetDlgItem(state->hwnd, IDCANCEL), TRUE);
	SetFocus(GetDlgItem(state->hwnd, IDC_UPDATE_ACTION));
}

bool HandleInstallAction(UpdateDialogState *state) {
	std::wstring error;
	if (!LaunchUpdateScript(state->downloadedFile, state->check.asset.variant, error)) {
		SetDlgText(state->hwnd, IDC_UPDATE_STATUS,
			FormatUpdateString1(IDS_UPDATE_LAUNCH_FAILED, error.c_str()));
		return false;
	}
	state->restartRequested = true;
	return true;
}

INT_PTR CALLBACK UpdateDlgProc(HWND hwnd, UINT umsg, WPARAM wParam, LPARAM lParam) {
	switch (umsg) {
	case WM_INITDIALOG: {
		auto *state = new UpdateDialogState();
		state->hwnd = hwnd;
		SetWindowLongPtrW(hwnd, DWLP_USER, reinterpret_cast<LONG_PTR>(state));
		DarkMode_InitDialog(hwnd);
		HFONT hFont = reinterpret_cast<HFONT>(SendMessageW(hwnd, WM_GETFONT, 0, 0));
		if (hFont != nullptr) {
			LOGFONTW lf;
			if (GetObjectW(hFont, sizeof(lf), &lf) != 0) {
				lf.lfWeight = FW_BOLD;
				state->hBoldFont = CreateFontIndirectW(&lf);
				if (state->hBoldFont != nullptr) {
					SendDlgItemMessageW(hwnd, IDC_UPDATE_HEADLINE, WM_SETFONT,
						reinterpret_cast<WPARAM>(state->hBoldFont), TRUE);
				}
			}
		}
		SetDlgText(hwnd, IDC_UPDATE_HEADLINE, UpdateString(IDS_UPDATE_TITLE));
		SetDlgText(hwnd, IDC_UPDATE_STATUS, UpdateString(IDS_UPDATE_CHECKING));
		SetDlgText(hwnd, IDC_UPDATE_NOTES, L"");
		SetDlgText(hwnd, IDCANCEL, UpdateString(IDS_UPDATE_BTN_CLOSE));
		ShowWindow(GetDlgItem(hwnd, IDC_UPDATE_NOTES), SW_HIDE);
		ShowProgress(hwnd, false);
		ShowActionButton(hwnd, false);
		StartCheckWorker(state);
	}
	return TRUE;

	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDC_UPDATE_ACTION: {
			auto *state = GetDialogState(hwnd);
			if (state == nullptr) {
				break;
			}
			if (state->phase == UpdatePhase::Available) {
				StartDownloadWorker(state);
			} else if (state->phase == UpdatePhase::FailedCheck) {
				SetDlgText(hwnd, IDC_UPDATE_STATUS, UpdateString(IDS_UPDATE_CHECKING));
				ShowActionButton(hwnd, false);
				SetDlgText(hwnd, IDCANCEL, UpdateString(IDS_UPDATE_BTN_CLOSE));
				StartCheckWorker(state);
			} else if (state->phase == UpdatePhase::FailedDownload) {
				StartDownloadWorker(state);
			} else if (state->phase == UpdatePhase::Ready) {
				if (HandleInstallAction(state)) {
					EndDialog(hwnd, IDOK);
				}
			}
		}
		return TRUE;

		case IDCANCEL:
		case IDOK:
		case IDCLOSE: {
			auto *state = GetDialogState(hwnd);
			if (state == nullptr) {
				EndDialog(hwnd, IDCANCEL);
				break;
			}
			if (state->phase == UpdatePhase::Downloading) {
				state->phase = UpdatePhase::Cancelling;
				if (state->cancel) {
					state->cancel->Cancel();
				}
				SetDlgText(hwnd, IDC_UPDATE_STATUS, UpdateString(IDS_UPDATE_CANCELING));
				EnableWindow(GetDlgItem(hwnd, IDCANCEL), FALSE);
				ShowActionButton(hwnd, false);
				break;
			}
			if (state->phase == UpdatePhase::Cancelling) {
				break;
			}
			if (state->phase == UpdatePhase::Checking && state->cancel) {
				state->cancel->Cancel();
			}
			EndDialog(hwnd, IDCANCEL);
		}
		return TRUE;
		}
		break;

	case WM_CLOSE: {
		auto *state = GetDialogState(hwnd);
		if (state == nullptr) {
			EndDialog(hwnd, IDCANCEL);
			break;
		}
		if (state->phase == UpdatePhase::Downloading) {
			state->phase = UpdatePhase::Cancelling;
			if (state->cancel) {
				state->cancel->Cancel();
			}
			SetDlgText(hwnd, IDC_UPDATE_STATUS, UpdateString(IDS_UPDATE_CANCELING));
			EnableWindow(GetDlgItem(hwnd, IDCANCEL), FALSE);
			ShowActionButton(hwnd, false);
			break;
		}
		if (state->phase == UpdatePhase::Cancelling) {
			break;
		}
		if (state->phase == UpdatePhase::Checking && state->cancel) {
			state->cancel->Cancel();
		}
		EndDialog(hwnd, IDCANCEL);
	}
	return TRUE;

	case WM_UPDATE_CHECK_RESULT: {
		auto *state = GetDialogState(hwnd);
		std::unique_ptr<CheckResult> result(reinterpret_cast<CheckResult *>(lParam));
		if (state == nullptr || !result) {
			break;
		}
		if (result->status == CheckStatus::Cancelled) {
			EndDialog(hwnd, IDCANCEL);
			break;
		}
		state->check = std::move(*result);
		if (state->check.status == CheckStatus::UpToDate) {
			state->phase = UpdatePhase::UpToDate;
			state->cancel.reset();
			SetDlgText(hwnd, IDC_UPDATE_STATUS,
				FormatUpdateString1(IDS_UPDATE_UP_TO_DATE, GetLocalVersion().c_str()));
			SetDlgText(hwnd, IDCANCEL, UpdateString(IDS_UPDATE_BTN_CLOSE));
			ShowActionButton(hwnd, false);
			ShowProgress(hwnd, false);
			ShowWindow(GetDlgItem(hwnd, IDC_UPDATE_NOTES), SW_HIDE);
		} else if (state->check.status == CheckStatus::UpdateAvailable) {
			ShowAvailableState(state);
		} else {
			state->phase = UpdatePhase::FailedCheck;
			state->cancel.reset();
			SetDlgText(hwnd, IDC_UPDATE_STATUS,
				FormatUpdateString1(IDS_UPDATE_CHECK_FAILED, state->check.error.c_str()));
			SetDlgText(hwnd, IDC_UPDATE_ACTION, UpdateString(IDS_UPDATE_BTN_RETRY));
			ShowActionButton(hwnd, true);
			ShowProgress(hwnd, false);
			SetDlgText(hwnd, IDCANCEL, UpdateString(IDS_UPDATE_BTN_CLOSE));
		}
	}
	return TRUE;

	case WM_UPDATE_PROGRESS: {
		auto *state = GetDialogState(hwnd);
		if (state == nullptr || state->phase != UpdatePhase::Downloading) {
			break;
		}
		const int percent = static_cast<int>(wParam);
		const unsigned long long bytes = static_cast<unsigned long long>(lParam);
		if (percent >= 0 && percent <= 100) {
			SendDlgItemMessageW(hwnd, IDC_UPDATE_PROGRESS, PBM_SETPOS, static_cast<WPARAM>(percent), 0);
		}
		std::wstring status = FormatUpdateString1(IDS_UPDATE_DOWNLOADING, state->check.asset.name.c_str());
		if (percent >= 0) {
			status += L" " + std::to_wstring(percent) + L"%";
		}
		const unsigned long long total = state->check.asset.size;
		status += L" (" + FormatBytes(bytes);
		if (total > 0) {
			status += L" / " + FormatBytes(total);
		}
		status += L")";
		SetDlgText(hwnd, IDC_UPDATE_STATUS, status);
	}
	return TRUE;

	case WM_UPDATE_DOWNLOAD_RESULT: {
		auto *state = GetDialogState(hwnd);
		std::unique_ptr<DownloadResult> result(reinterpret_cast<DownloadResult *>(lParam));
		if (state == nullptr || !result) {
			break;
		}
		if (state->phase == UpdatePhase::Cancelling || result->status == DownloadStatus::Cancelled) {
			EndDialog(hwnd, IDCANCEL);
			break;
		}
		if (result->status == DownloadStatus::Ok) {
			state->phase = UpdatePhase::Ready;
			state->cancel.reset();
			state->downloadedFile = result->filePath;
			SendDlgItemMessageW(hwnd, IDC_UPDATE_PROGRESS, PBM_SETPOS, 100, 0);
			SetDlgText(hwnd, IDC_UPDATE_STATUS, UpdateString(IDS_UPDATE_VERIFIED));
			SetDlgText(hwnd, IDC_UPDATE_ACTION, UpdateString(IDS_UPDATE_BTN_INSTALL));
			ShowActionButton(hwnd, true);
			SetDlgText(hwnd, IDCANCEL, UpdateString(IDS_UPDATE_BTN_CLOSE));
			EnableWindow(GetDlgItem(hwnd, IDCANCEL), TRUE);
			SetFocus(GetDlgItem(hwnd, IDC_UPDATE_ACTION));
		} else {
			state->phase = UpdatePhase::FailedDownload;
			state->cancel.reset();
			ShowProgress(hwnd, false);
			SetDlgText(hwnd, IDC_UPDATE_STATUS,
				FormatUpdateString1(IDS_UPDATE_FAILED, result->error.c_str()));
			SetDlgText(hwnd, IDC_UPDATE_ACTION, UpdateString(IDS_UPDATE_BTN_RETRY));
			ShowActionButton(hwnd, true);
			SetDlgText(hwnd, IDCANCEL, UpdateString(IDS_UPDATE_BTN_CLOSE));
			EnableWindow(GetDlgItem(hwnd, IDCANCEL), TRUE);
		}
	}
	return TRUE;

	case WM_DESTROY: {
		auto *state = GetDialogState(hwnd);
		if (state != nullptr) {
			if (state->cancel) {
				state->cancel->Cancel();
			}
			if (state->hBoldFont != nullptr) {
				DeleteObject(state->hBoldFont);
			}
			delete state;
			SetWindowLongPtrW(hwnd, DWLP_USER, 0);
		}
	}
	break;
	}
	return FALSE;
}

} // namespace

bool CheckForUpdatesDlg(HWND hwndOwner) {
	// The dialog returns IDOK only after the updater was launched successfully.
	const INT_PTR dialogResult = ThemedDialogBoxParam(g_hInstance, MAKEINTRESOURCEW(IDD_UPDATE),
		hwndOwner, UpdateDlgProc, 0);
	return dialogResult == IDOK;
}