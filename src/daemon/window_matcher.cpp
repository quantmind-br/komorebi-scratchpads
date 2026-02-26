#include "window_matcher.h"
#include "common/winapi_helpers.h"
#include "common/logging.h"
#include <algorithm>
#include <dwmapi.h>

#ifndef DWMWA_CLOAKED
#define DWMWA_CLOAKED 14
#endif

namespace kspad {

struct EnumContext {
    const MatchSpec* spec;
    HWND result;
};

static bool MatchString(const std::string& haystack, const std::string& needle, MatchStrategy strategy) {
    switch (strategy) {
        case MatchStrategy::Equals:
            return haystack == needle;
        case MatchStrategy::Contains:
            return haystack.find(needle) != std::string::npos;
        case MatchStrategy::StartsWith:
            return haystack.rfind(needle, 0) == 0;
    }
    return false;
}

static BOOL CALLBACK EnumWindowProc(HWND hwnd, LPARAM lParam) {
    auto* ctx = reinterpret_cast<EnumContext*>(lParam);

    // Skip child/owned windows
    if (GetWindow(hwnd, GW_OWNER) != nullptr) return TRUE;

    // Get window property based on match kind
    std::string value;
    switch (ctx->spec->kind) {
        case MatchKind::Class: {
            wchar_t buf[256];
            if (GetClassNameW(hwnd, buf, 256) > 0) {
                value = WideToUtf8(buf);
            }
            break;
        }
        case MatchKind::Title: {
            int len = GetWindowTextLengthW(hwnd);
            if (len > 0) {
                std::wstring buf(len + 1, 0);
                GetWindowTextW(hwnd, buf.data(), len + 1);
                buf.resize(len);
                value = WideToUtf8(buf);
            }
            break;
        }
        case MatchKind::Exe: {
            value = GetWindowExeName(hwnd);
            break;
        }
    }

    if (value.empty()) return TRUE;

    if (MatchString(value, ctx->spec->value, ctx->spec->strategy)) {
        ctx->result = hwnd;
        return FALSE; // Stop enumeration
    }
    return TRUE;
}

HWND FindMatchingWindow(const MatchSpec& spec) {
    EnumContext ctx{&spec, nullptr};
    EnumWindows(EnumWindowProc, reinterpret_cast<LPARAM>(&ctx));
    return ctx.result;
}

} // namespace kspad
