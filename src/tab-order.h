#pragma once
#include <windows.h>
#include <string_view>

namespace taborder {
inline std::wstring_view fileName(std::wstring_view title) {
    // Office appends a view number to the caption of an additional window.
    const auto colon = title.rfind(L':');
    if (colon != std::wstring_view::npos && colon + 1 < title.size() &&
        title.find_first_not_of(L"0123456789", colon + 1) == std::wstring_view::npos)
        title.remove_suffix(title.size() - colon);
    return title;
}

inline bool fileNameLess(std::wstring_view left, std::wstring_view right) {
    left = fileName(left);
    right = fileName(right);
    if (left.empty() || right.empty()) return left.empty() && !right.empty();
    return CompareStringEx(LOCALE_NAME_USER_DEFAULT, NORM_IGNORECASE | SORT_DIGITSASNUMBERS,
        left.data(), static_cast<int>(left.size()), right.data(), static_cast<int>(right.size()),
        nullptr, nullptr, 0) == CSTR_LESS_THAN;
}
}
