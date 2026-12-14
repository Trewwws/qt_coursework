#include "core/TextUtils.hpp"

#include <algorithm>
#include <cctype>

namespace phonebook::core::text {

namespace {

bool isAsciiWhitespace(unsigned char ch) {
    return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' || ch == '\v' || ch == '\f';
}

char32_t primaryCollationCodePoint(char32_t lowerCp) {
    return lowerCp == 0x0451 ? 0x0435 : lowerCp;
}

}

std::string trim(const std::string& text) {
    std::size_t start = 0;
    while (start < text.size() && isAsciiWhitespace(static_cast<unsigned char>(text[start]))) {
        ++start;
    }

    std::size_t end = text.size();
    while (end > start && isAsciiWhitespace(static_cast<unsigned char>(text[end - 1]))) {
        --end;
    }

    return text.substr(start, end - start);
}

std::string normalizeSpaces(const std::string& text) {
    const std::string trimmed = trim(text);
    std::string result;
    result.reserve(trimmed.size());

    bool prevWasSpace = false;
    for (char ch : trimmed) {
        if (ch == ' ') {
            if (!prevWasSpace) {
                result.push_back(ch);
                prevWasSpace = true;
            }
        } else {
            result.push_back(ch);
            prevWasSpace = false;
        }
    }
    return result;
}

std::optional<std::vector<char32_t>> decodeUtf8(const std::string& utf8) {
    std::vector<char32_t> codePoints;
    codePoints.reserve(utf8.size());

    std::size_t i = 0;
    while (i < utf8.size()) {
        const auto b0 = static_cast<unsigned char>(utf8[i]);
        char32_t cp = 0;
        std::size_t extraBytes = 0;
        char32_t minCp = 0;

        if (b0 <= 0x7F) {
            cp = b0;
            extraBytes = 0;
        } else if ((b0 & 0xE0) == 0xC0) {
            cp = b0 & 0x1F;
            extraBytes = 1;
            minCp = 0x80;
        } else if ((b0 & 0xF0) == 0xE0) {
            cp = b0 & 0x0F;
            extraBytes = 2;
            minCp = 0x800;
        } else if ((b0 & 0xF8) == 0xF0) {
            cp = b0 & 0x07;
            extraBytes = 3;
            minCp = 0x10000;
        } else {
            return std::nullopt;
        }

        if (i + extraBytes >= utf8.size()) {
            return std::nullopt;
        }

        for (std::size_t k = 1; k <= extraBytes; ++k) {
            const auto bk = static_cast<unsigned char>(utf8[i + k]);
            if ((bk & 0xC0) != 0x80) {
                return std::nullopt;
            }
            cp = (cp << 6) | (bk & 0x3F);
        }

        if (cp < minCp || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) {
            return std::nullopt;
        }

        codePoints.push_back(cp);
        i += 1 + extraBytes;
    }

    return codePoints;
}

void appendUtf8(char32_t codePoint, std::string& out) {
    if (codePoint <= 0x7F) {
        out.push_back(static_cast<char>(codePoint));
    } else if (codePoint <= 0x7FF) {
        out.push_back(static_cast<char>(0xC0 | (codePoint >> 6)));
        out.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
    } else if (codePoint <= 0xFFFF) {
        out.push_back(static_cast<char>(0xE0 | (codePoint >> 12)));
        out.push_back(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (codePoint >> 18)));
        out.push_back(static_cast<char>(0x80 | ((codePoint >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (codePoint & 0x3F)));
    }
}

std::optional<std::wstring> utf8ToWString(const std::string& utf8) {
    const auto codePoints = decodeUtf8(utf8);
    if (!codePoints.has_value()) {
        return std::nullopt;
    }

    std::wstring result;
    result.reserve(codePoints->size());
    for (char32_t cp : *codePoints) {
        if constexpr (sizeof(wchar_t) >= 4) {
            result.push_back(static_cast<wchar_t>(cp));
        } else {
            if (cp <= 0xFFFF) {
                result.push_back(static_cast<wchar_t>(cp));
            } else {
                const char32_t adjusted = cp - 0x10000;
                result.push_back(static_cast<wchar_t>(0xD800 + (adjusted >> 10)));
                result.push_back(static_cast<wchar_t>(0xDC00 + (adjusted & 0x3FF)));
            }
        }
    }
    return result;
}

char32_t toLowerCodePoint(char32_t codePoint) {
    if (codePoint >= U'A' && codePoint <= U'Z') {
        return codePoint + (U'a' - U'A');
    }
    if (codePoint >= 0x0410 && codePoint <= 0x042F) {
        return codePoint + 0x20;
    }
    if (codePoint == 0x0401) {
        return 0x0451;
    }
    return codePoint;
}

std::string toLowerUtf8(const std::string& utf8) {
    const auto codePoints = decodeUtf8(utf8);
    if (!codePoints.has_value()) {
        std::string fallback = utf8;
        std::transform(fallback.begin(), fallback.end(), fallback.begin(), [](unsigned char ch) {
            return static_cast<char>(std::tolower(ch));
        });
        return fallback;
    }

    std::string result;
    result.reserve(utf8.size());
    for (char32_t cp : *codePoints) {
        appendUtf8(toLowerCodePoint(cp), result);
    }
    return result;
}

bool containsCaseInsensitive(const std::string& haystack, const std::string& needle) {
    if (needle.empty()) {
        return true;
    }
    const std::string lowerHaystack = toLowerUtf8(haystack);
    const std::string lowerNeedle = toLowerUtf8(needle);
    return lowerHaystack.find(lowerNeedle) != std::string::npos;
}

int compareCaseInsensitive(const std::string& lhs, const std::string& rhs) {
    const auto lhsPointsOpt = decodeUtf8(lhs);
    const auto rhsPointsOpt = decodeUtf8(rhs);
    if (!lhsPointsOpt.has_value() || !rhsPointsOpt.has_value()) {
        const std::string lowerLhs = toLowerUtf8(lhs);
        const std::string lowerRhs = toLowerUtf8(rhs);
        if (lowerLhs < lowerRhs) {
            return -1;
        }
        if (lowerLhs > lowerRhs) {
            return 1;
        }
        return 0;
    }

    const auto& lp = *lhsPointsOpt;
    const auto& rp = *rhsPointsOpt;
    const std::size_t minLen = std::min(lp.size(), rp.size());

    int secondaryDiff = 0;
    for (std::size_t i = 0; i < minLen; ++i) {
        const char32_t lc = toLowerCodePoint(lp[i]);
        const char32_t rc = toLowerCodePoint(rp[i]);
        const char32_t lPrimary = primaryCollationCodePoint(lc);
        const char32_t rPrimary = primaryCollationCodePoint(rc);

        if (lPrimary != rPrimary) {
            return lPrimary < rPrimary ? -1 : 1;
        }
        if (secondaryDiff == 0 && lc != rc) {
            secondaryDiff = (lc < rc) ? -1 : 1;
        }
    }

    if (lp.size() != rp.size()) {
        return lp.size() < rp.size() ? -1 : 1;
    }
    return secondaryDiff;
}

}
