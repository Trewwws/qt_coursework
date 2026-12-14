#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace phonebook::core::text {

std::string trim(const std::string& text);

std::string normalizeSpaces(const std::string& text);

std::optional<std::vector<char32_t>> decodeUtf8(const std::string& utf8);

void appendUtf8(char32_t codePoint, std::string& out);

std::optional<std::wstring> utf8ToWString(const std::string& utf8);

char32_t toLowerCodePoint(char32_t codePoint);

std::string toLowerUtf8(const std::string& utf8);

bool containsCaseInsensitive(const std::string& haystack, const std::string& needle);

int compareCaseInsensitive(const std::string& lhs, const std::string& rhs);

}
