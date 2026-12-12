#pragma once

#ifndef NOMINMAX
#  define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#  define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <stdexcept>
#include <string>
#include <string_view>

namespace cachescope::detail {

inline std::string utf16_to_utf8(std::wstring_view text) {
    if (text.empty()) return {};
    const int length = static_cast<int>(text.size());
    const int size = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(), length, nullptr, 0,
                                         nullptr, nullptr);
    if (size <= 0) throw std::runtime_error("Windows returned an invalid UTF-16 string");
    std::string utf8(static_cast<std::size_t>(size), '\0');
    if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(), length, utf8.data(), size,
                            nullptr, nullptr) != size) {
        throw std::runtime_error("could not convert a Windows string to UTF-8");
    }
    return utf8;
}

} // namespace cachescope::detail
