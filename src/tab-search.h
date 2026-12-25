#pragma once
#include "dialog-theme.h"

namespace tabsearch {
constexpr int queryId = 101, resultsId = 102, emptyId = 103, queryLabelId = 104;

struct Entry {
    unsigned long long id;
    std::wstring title, fileName, folder;
    bool saved;
    bool duplicate = false;

    std::wstring label() const {
        std::wstring result = title + (saved ? L"" : L" *");
        if (duplicate && !folder.empty()) result += L"  —  " + folder;
        return result;
    }
};

inline bool matches(const std::wstring& value, const std::wstring& query) {
    return !value.empty() && FindNLSStringEx(LOCALE_NAME_USER_DEFAULT, FIND_FROMSTART | NORM_IGNORECASE,
        value.c_str(), -1, query.c_str(), -1, nullptr, nullptr, nullptr, 0) >= 0;
}

inline void markDuplicates(std::vector<Entry>& entries) {
    auto less = [](const std::wstring& left, const std::wstring& right) {
        return CompareStringOrdinal(left.c_str(), -1, right.c_str(), -1, TRUE) == CSTR_LESS_THAN;
    };
    std::map<std::wstring, size_t, decltype(less)> counts(less);
    for (const auto& entry : entries) ++counts[entry.fileName];
    for (auto& entry : entries) entry.duplicate = counts[entry.fileName] > 1;
}

struct Dialog {
    Session& session;
    std::vector<Entry> entries{};
    dialogui::Theme theme{};
    unsigned long long initial = 0, selected = 0;
    bool composing = false;
};

inline void selectRow(HWND list, int row) {
    if (row < 0 || row >= ListView_GetItemCount(list)) return;
    ListView_SetItemState(list, row, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    ListView_EnsureVisible(list, row, FALSE);
}

inline void refreshResults(HWND window, Dialog& state) {
    auto list = GetDlgItem(window, resultsId);
    wchar_t text[256]{};
    GetDlgItemTextW(window, queryId, text, ARRAYSIZE(text));
    std::wstring query = text;
    const auto first = query.find_first_not_of(L" \t\u3000");
    query = first == std::wstring::npos ? L"" : query.substr(first, query.find_last_not_of(L" \t\u3000") - first + 1);
    SendMessageW(list, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(list);
    int initialRow = 0;
    for (size_t i = 0; i < state.entries.size(); ++i) {
        const auto& entry = state.entries[i];
        if (!query.empty() && !matches(entry.title, query) && !matches(entry.fileName, query)) continue;
        auto title = entry.label();
        LVITEMW item{};
        item.mask = LVIF_TEXT | LVIF_PARAM;
        item.iItem = ListView_GetItemCount(list);
        item.pszText = title.data();
        item.lParam = static_cast<LPARAM>(i);
        const int inserted = ListView_InsertItem(list, &item);
        if (inserted >= 0 && query.empty() && entry.id == state.initial) initialRow = inserted;
    }
    selectRow(list, initialRow);
    SendMessageW(list, WM_SETREDRAW, TRUE, 0);
    const bool hasResults = ListView_GetItemCount(list) > 0;
    ShowWindow(list, hasResults ? SW_SHOW : SW_HIDE);
    ShowWindow(GetDlgItem(window, emptyId), hasResults ? SW_HIDE : SW_SHOW);
    InvalidateRect(list, nullptr, TRUE);
}

inline void accept(HWND window, Dialog& state, int row) {
    LVITEMW item{};
    item.mask = LVIF_PARAM;
    item.iItem = row;
    if (row < 0 || !ListView_GetItem(GetDlgItem(window, resultsId), &item)) return;
    const auto index = static_cast<size_t>(item.lParam);
    if (index >= state.entries.size()) return;
    state.selected = state.entries[index].id;
    EndDialog(window, IDOK);
}

inline LRESULT CALLBACK queryProc(HWND edit, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR data) {
    auto& state = *reinterpret_cast<Dialog*>(data);
    if (msg == WM_IME_STARTCOMPOSITION) state.composing = true;
    if (msg == WM_IME_ENDCOMPOSITION || msg == WM_KILLFOCUS) state.composing = false;
    if (msg == WM_NCDESTROY) RemoveWindowSubclass(edit, queryProc, 1);
    const bool navigation = wp == VK_UP || wp == VK_DOWN;
    if (msg == WM_GETDLGCODE && lp) {
        const auto key = reinterpret_cast<const MSG*>(lp)->wParam;
        if (key == VK_RETURN || (state.composing && key == VK_ESCAPE) || key == VK_UP || key == VK_DOWN)
            return DefSubclassProc(edit, msg, wp, lp) | DLGC_WANTMESSAGE;
    }
    if (msg == WM_KEYDOWN && wp == VK_RETURN && !state.composing) {
        auto window = GetParent(edit);
        auto list = GetDlgItem(window, resultsId);
        accept(window, state, ListView_GetNextItem(list, -1, LVNI_SELECTED));
        return 0;
    }
    if (msg == WM_KEYDOWN && navigation && !state.composing) {
        auto list = GetDlgItem(GetParent(edit), resultsId);
        const int count = ListView_GetItemCount(list);
        if (count > 0) {
            const int row = ListView_GetNextItem(list, -1, LVNI_SELECTED);
            selectRow(list, std::clamp(row + (wp == VK_UP ? -1 : 1), 0, count - 1));
        }
        return 0;
    }
    return DefSubclassProc(edit, msg, wp, lp);
}

inline void layout(HWND window, Dialog& state) {
    auto& theme = state.theme;
    theme.initialize(window, state.session.host, state.session.darkMode(), state.session.language());
    MONITORINFO monitor{sizeof(monitor)};
    GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &monitor);
    const int width = std::clamp(MulDiv(monitor.rcWork.right - monitor.rcWork.left, 96, theme.scale) - 28, 240, 550);
    const int height = std::clamp(MulDiv(monitor.rcWork.bottom - monitor.rcWork.top, 96, theme.scale) - 64, 150, 310);
    theme.place(window, queryLabelId, 12, 10, width - 24, 20);
    theme.place(window, queryId, 12, 32, width - 24, 28);
    theme.place(window, resultsId, 12, 68, width - 24, height - 80);
    theme.place(window, emptyId, 14, 73, width - 28, height - 85);
    auto list = GetDlgItem(window, resultsId);
    ListView_SetColumnWidth(list, 0, theme.px(width - 48));
    ListView_SetBkColor(list, theme.field);
    ListView_SetTextBkColor(list, CLR_NONE);
    ListView_SetTextColor(list, theme.foreground);
    theme.applyFonts(window, -1);
    theme.center(window, width, height);
    theme.caption(window);
}

inline INT_PTR CALLBACK dialogProc(HWND window, UINT msg, WPARAM wp, LPARAM lp) {
    auto state = reinterpret_cast<Dialog*>(GetWindowLongPtrW(window, DWLP_USER));
    if (msg == WM_INITDIALOG) {
        state = reinterpret_cast<Dialog*>(lp);
        SetWindowLongPtrW(window, DWLP_USER, lp);
        auto& session = state->session;
        SetWindowTextW(window, session.tr(L"搜索标签"));
        auto control = [&](const wchar_t* cls, const wchar_t* name, DWORD style, DWORD exStyle, int id) {
            return CreateWindowExW(exStyle, cls, name, WS_CHILD | style, 0, 0, 0, 0, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), module, nullptr);
        };
        control(L"STATIC", session.tr(L"按文件名搜索"), WS_VISIBLE | SS_NOPREFIX, 0, queryLabelId);
        auto edit = control(L"EDIT", L"", WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, queryId);
        auto list = control(WC_LISTVIEWW, session.tr(L"文档列表"),
            WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_NOCOLUMNHEADER | LVS_SINGLESEL | LVS_SHOWSELALWAYS, WS_EX_CLIENTEDGE, resultsId);
        auto empty = control(L"STATIC", session.tr(L"没有匹配的标签"), SS_NOPREFIX, 0, emptyId);
        if (!edit || !list || !empty) {
            EndDialog(window, IDCANCEL);
            return TRUE;
        }
        ListView_SetExtendedListViewStyle(list, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_INFOTIP);
        LVCOLUMNW column{};
        column.mask = LVCF_WIDTH;
        ListView_InsertColumn(list, 0, &column);
        SendMessageW(edit, EM_SETLIMITTEXT, 255, 0);
        SetWindowSubclass(edit, queryProc, 1, reinterpret_cast<DWORD_PTR>(state));
        layout(window, *state);
        refreshResults(window, *state);
        SetFocus(edit);
        return FALSE;
    }
    if (!state) return FALSE;
    switch (msg) {
    case WM_DPICHANGED:
        layout(window, *state);
        return TRUE;
    case WM_ERASEBKGND: {
        RECT bounds{};
        GetClientRect(window, &bounds);
        FillRect(reinterpret_cast<HDC>(wp), &bounds, state->theme.backgroundBrush);
        return TRUE;
    }
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORSTATIC:
        return state->theme.textColors(reinterpret_cast<HDC>(wp), false, msg == WM_CTLCOLOREDIT);
    case WM_NOTIFY: {
        auto header = reinterpret_cast<const NMHDR*>(lp);
        if (header->idFrom == resultsId && header->code == NM_CLICK) {
            accept(window, *state, reinterpret_cast<const NMITEMACTIVATE*>(lp)->iItem);
            return TRUE;
        }
        if (header->idFrom == resultsId && header->code == NM_RETURN) {
            accept(window, *state, ListView_GetNextItem(header->hwndFrom, -1, LVNI_SELECTED));
            return TRUE;
        }
        if (header->idFrom == resultsId && header->code == LVN_GETINFOTIPW) {
            auto tip = reinterpret_cast<NMLVGETINFOTIPW*>(lp);
            const auto index = static_cast<size_t>(tip->lParam);
            if (index < state->entries.size())
                lstrcpynW(tip->pszText, state->entries[index].label().c_str(), tip->cchTextMax);
            return TRUE;
        }
        break;
    }
    case WM_COMMAND:
        if (LOWORD(wp) == queryId && HIWORD(wp) == EN_CHANGE) {
            refreshResults(window, *state);
            return TRUE;
        }
        if (LOWORD(wp) == IDOK) {
            accept(window, *state, ListView_GetNextItem(GetDlgItem(window, resultsId), -1, LVNI_SELECTED));
            return TRUE;
        }
        if (LOWORD(wp) != IDCANCEL) break;
        [[fallthrough]];
    case WM_CLOSE:
        EndDialog(window, IDCANCEL);
        return TRUE;
    }
    return FALSE;
}
}
