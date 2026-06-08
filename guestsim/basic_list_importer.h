#pragma once
#include <fstream>
#include <string>
#include <algorithm>
#include <cctype>
#include <locale>

template<typename CharT>
struct string_traits;

template<>
struct string_traits<char> {
    static bool is_space(char ch) { return std::isspace(static_cast<unsigned char>(ch)); }
};

template<>
struct string_traits<wchar_t> {
    static bool is_space(wchar_t ch) { return std::iswspace(ch); }
};

template<typename StringT>
StringT trim(const StringT& str) {
    using CharT = typename StringT::value_type;

    auto begin = std::find_if_not(str.begin(), str.end(), string_traits<CharT>::is_space);
    auto end = std::find_if_not(str.rbegin(), str.rend(), string_traits<CharT>::is_space).base();

    if (begin >= end) {
        return {};
    }

    return StringT{begin, end};
}


template<typename CharT>
class base_list_importer {
public:
    using string_type = std::basic_string<CharT>;
    using vector_type = std::vector<string_type>;
    using ifstream_type = std::basic_ifstream<CharT>;

    explicit base_list_importer(const string_type& filepath) {
        ifstream_type file{filepath};
        if (!file.is_open()) {
            throw std::runtime_error("Failed to open file.");
        }

        string_type line;
        while (std::getline(file, line)) {
            auto trimmed = trim(line);
            if (!trimmed.empty()) {
                _lines.emplace_back(std::move(trimmed));
            }
        }
    }

    base_list_importer(const base_list_importer&) = delete;
    base_list_importer& operator=(const base_list_importer&) = delete;

    base_list_importer(base_list_importer&&) noexcept = default;
    base_list_importer& operator=(base_list_importer&&) noexcept = default;

    const vector_type& lines() const noexcept {
        return _lines;
    }

private:
    vector_type _lines;
};

using list_importer = base_list_importer<char>;
using wlist_importer = base_list_importer<wchar_t>;
