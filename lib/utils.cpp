/*
 * Cppcheck - A tool for static C/C++ code analysis
 * Copyright (C) 2007-2026 Cppcheck team.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "utils.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <functional>
#include <ios>
#include <sstream>
#include <stack>
#include <utility>


int caseInsensitiveStringCompare(const std::string &lhs, const std::string &rhs)
{
    if (lhs.size() != rhs.size())
        return (lhs.size() < rhs.size()) ? -1 : 1;
    for (unsigned int i = 0; i < lhs.size(); ++i) {
        const int c1 = std::toupper(lhs[i]);
        const int c2 = std::toupper(rhs[i]);
        if (c1 != c2)
            return (c1 < c2) ? -1 : 1;
    }
    return 0;
}

bool isValidGlobPattern(const std::string& pattern)
{
    int consecutiveAsterisks = 0;
    for (auto i = pattern.cbegin(); i != pattern.cend(); ++i) {
        if (*i == '*') {
            ++consecutiveAsterisks;
            if (consecutiveAsterisks > 2) {
                return false;
            }
        } else if (*i == '?') {
            if (consecutiveAsterisks > 0) {
                return false;
            }
        } else {
            consecutiveAsterisks = 0;
        }
    }
    return true;
}

bool matchglob(const std::string& pattern, const std::string& name, bool caseInsensitive)
{
    const char* p = pattern.c_str();
    const char* n = name.c_str();
    std::stack<std::pair<const char*, const char*>, std::vector<std::pair<const char*, const char*>>> backtrack;

    for (;;) {
        bool matching = true;
        while (*p != '\0' && matching) {
            switch (*p) {
            case '*':
                // Step forward until we match the next character after *
                while (*n != '\0' && *n != p[1]) {
                    n++;
                }
                if (*n != '\0') {
                    // If this isn't the last possibility, save it for later
                    backtrack.emplace(p, n);
                }
                break;
            case '?':
                // Any character matches unless we're at the end of the name
                if (*n != '\0') {
                    n++;
                } else {
                    matching = false;
                }
                break;
            default:
                // Non-wildcard characters match literally
                if (*n == *p) {
                    n++;
                } else if (caseInsensitive && tolower(*n) == tolower(*p)) {
                    n++;
                } else {
                    matching = false;
                }
                break;
            }
            p++;
        }

        // If we haven't failed matching and we've reached the end of the name, then success
        if (matching && *n == '\0') {
            return true;
        }

        // If there are no other paths to try, then fail
        if (backtrack.empty()) {
            return false;
        }

        // Restore pointers from backtrack stack
        p = backtrack.top().first;
        n = backtrack.top().second;
        backtrack.pop();

        // Advance name pointer by one because the current position didn't work
        n++;
    }
}

void strTolower(std::string& str)
{
    // This wrapper exists because Sun's CC does not allow a static_cast
    // from extern "C" int(*)(int) to int(*)(int).
    std::transform(str.cbegin(), str.cend(), str.begin(), [](int c) {
        return std::tolower(c);
    });
}

std::string trim(const std::string& s, const std::string& t)
{
    const std::string::size_type beg = s.find_first_not_of(t);
    if (beg == std::string::npos)
        return "";
    const std::string::size_type end = s.find_last_not_of(t);
    return s.substr(beg, end - beg + 1);
}

void findAndReplace(std::string &source, const std::string &searchFor, const std::string &replaceWith)
{
    std::string::size_type index = 0;
    while ((index = source.find(searchFor, index)) != std::string::npos) {
        source.replace(index, searchFor.length(), replaceWith);
        index += replaceWith.length();
    }
}

static int hexDigitValue(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

static void appendUtf8(std::string &result, unsigned int cp)
{
    if (cp < 0x80U) {
        result += static_cast<char>(cp);
    } else if (cp < 0x800U) {
        result += static_cast<char>(0xC0U | (cp >> 6U));
        result += static_cast<char>(0x80U | (cp & 0x3FU));
    } else if (cp < 0x10000U) {
        result += static_cast<char>(0xE0U | (cp >> 12U));
        result += static_cast<char>(0x80U | ((cp >> 6U) & 0x3FU));
        result += static_cast<char>(0x80U | (cp & 0x3FU));
    } else {
        result += static_cast<char>(0xF0U | (cp >> 18U));
        result += static_cast<char>(0x80U | ((cp >> 12U) & 0x3FU));
        result += static_cast<char>(0x80U | ((cp >> 6U) & 0x3FU));
        result += static_cast<char>(0x80U | (cp & 0x3FU));
    }
}

std::string replaceEscapeSequences(const std::string &source) {
    std::string result;
    result.reserve(source.size());
    for (std::size_t i = 0; i < source.size(); ++i) {
        if (source[i] != '\\' || i + 1 >= source.size()) {
            result += source[i];
            continue;
        }
        ++i;
        switch (source[i]) {
        case 'a':
            result += '\a';
            break;
        case 'b':
            result += '\b';
            break;
        case 'f':
            result += '\f';
            break;
        case 'n':
            result += '\n';
            break;
        case 'r':
            result += '\r';
            break;
        case 't':
            result += '\t';
            break;
        case 'v':
            result += '\v';
            break;
        case 'x': {
            // A hexadecimal escape sequence consumes all following hex
            // digits; the resulting value is converted to char.
            unsigned int value = 0;
            bool any = false;
            while (i + 1 < source.size() && hexDigitValue(source[i + 1]) >= 0) {
                value = (value << 4U) | static_cast<unsigned int>(hexDigitValue(source[++i]));
                any = true;
            }
            result += any ? static_cast<char>(value & 0xFFU) : '\0';
            break;
        }
        case 'u':
        case 'U': {
            const std::size_t digits = (source[i] == 'u') ? 4U : 8U;
            unsigned int cp = 0;
            bool valid = true;
            for (std::size_t d = 1; valid && d <= digits; ++d) {
                if (i + d >= source.size() || hexDigitValue(source[i + d]) < 0)
                    valid = false;
                else
                    cp = (cp << 4U) | static_cast<unsigned int>(hexDigitValue(source[i + d]));
            }
            if (valid && cp <= 0x10FFFFU && !(cp >= 0xD800U && cp <= 0xDFFFU)) {
                appendUtf8(result, cp);
                i += digits;
            } else {
                result += source[i];
            }
            break;
        }
        default:
            if (source[i] >= '0' && source[i] <= '7') {
                // An octal escape sequence is one to three octal digits.
                unsigned int value = static_cast<unsigned int>(source[i] - '0');
                for (int d = 0; d < 2 && i + 1 < source.size() && source[i + 1] >= '0' && source[i + 1] <= '7'; ++d)
                    value = (value << 3U) | static_cast<unsigned int>(source[++i] - '0');
                result += static_cast<char>(value & 0xFFU);
            } else {
                result += source[i];
            }
            break;
        }
    }
    return result;
}


std::vector<std::string> splitString(const std::string& str, char sep)
{
    std::vector<std::string> l;

    std::string::size_type pos1 = 0;
    std::string::size_type pos2;
    while (true) {
        pos2 = str.find(sep, pos1);
        l.push_back(str.substr(pos1, pos2 - pos1));
        if (pos2 == std::string::npos)
            break;
        pos1 = pos2 + 1;
    }
    return l;
}

std::string hashFileContent(const std::string& path)
{
    std::ifstream fin(path, std::ios::binary);
    if (!fin.is_open())
        return "";
    std::ostringstream ostr;
    ostr << fin.rdbuf();
    return std::to_string(std::hash<std::string> {}(ostr.str()));
}
