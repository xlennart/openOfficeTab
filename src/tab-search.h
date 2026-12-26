#pragma once
#include "dialog-theme.h"
#include "layout.h"
#include "tab-menu.h"
#include "window-layout.h"
#include <oleacc.h>

namespace tabsearch {
constexpr int queryId = 101, resultsId = 102, emptyId = 103;
constexpr int resultRowHeight = 29;
constexpr UINT acceptKeyMessage = WM_APP + 1;
inline constexpr wchar_t windowClass[] = L"openOfficeTab.TabSearch";
// The SDK declares PROPID_ACC_NAME but does not provide it in uuid.lib.
inline constexpr GUID accessibleNameProperty{0x608d3df8,0x8128,0x4aa7,{0xa4,0x28,0xf5,0x5e,0x49,0x26,0x72,0x91}};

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

struct Popup {
    Session& session;
    HWND owner;
    RECT button, bar;
    int dock;
    HWND window = nullptr;
    std::vector<Entry> entries{};
    dialogui::Theme theme{};
    tabmenu::Surface surface;
    Ptr<IAccPropServices> accessibility{};
    unsigned long long initial = 0;
    bool composing = false;
    int hovered = -1;
    RECT searchField{};
    int resultsWidth = 0;
    ULONG_PTR graphicsToken = 0;

    Popup(Session& session, HWND owner, RECT button, RECT bar, int dock)
        : session(session), owner(owner), button(button), bar(bar), dock(dock) {
        Gdiplus::GdiplusStartupInput input;
        Gdiplus::GdiplusStartup(&graphicsToken, &input, nullptr);
    }
    ~Popup() { if (graphicsToken) Gdiplus::GdiplusShutdown(graphicsToken); }
};

struct alignas(DWORD) Template {
    DLGTEMPLATE dialog{};
    WORD menu = 0;
    wchar_t cls[ARRAYSIZE(windowClass)]{};
    WORD title = 0;
    WORD padding = 0;
    Template() {
        dialog.style = WS_POPUP | WS_CLIPCHILDREN;
        dialog.dwExtendedStyle = WS_EX_TOOLWINDOW;
        dialog.cx = 210;
        dialog.cy = 106;
        wcscpy_s(cls, windowClass);
    }
};

inline bool registerWindowClass() {
    WNDCLASSEXW window{sizeof(window)};
    window.lpfnWndProc = DefDlgProcW;
    window.cbWndExtra = DLGWINDOWEXTRA;
    window.hInstance = module;
    window.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    window.lpszClassName = windowClass;
    return RegisterClassExW(&window) || GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
}

inline RECT popupBounds(RECT button, RECT bar, RECT work, int dock, LONG width, LONG height) {
    LONG x = button.left;
    LONG y = button.bottom;
    if (tablayout::sideDock(dock)) {
        x = dock == 0 ? bar.right : bar.left - width;
        if (dock == 0 && x + width > work.right) x = bar.left - width;
        if (dock == 2 && x < work.left) x = bar.right;
        y = button.bottom - height;
    } else if ((dock == 3 && button.top - height >= work.top) || button.bottom + height > work.bottom) {
        y = button.top - height;
    }
    x = std::clamp(x, work.left, std::max(work.left, work.right - width));
    y = std::clamp(y, work.top, std::max(work.top, work.bottom - height));
    return {x, y, x + width, y + height};
}

inline void selectRow(HWND list, int row) {
    if (row < 0 || row >= ListView_GetItemCount(list)) return;
    ListView_SetItemState(list, row, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    ListView_EnsureVisible(list, row, FALSE);
}

inline void refreshResults(HWND window, Popup& state) {
    auto list = GetDlgItem(window, resultsId);
    wchar_t text[256]{};
    GetDlgItemTextW(window, queryId, text, ARRAYSIZE(text));
    std::wstring query = text;
    const auto first = query.find_first_not_of(L" \t\u3000");
    query = first == std::wstring::npos ? L"" : query.substr(first, query.find_last_not_of(L" \t\u3000") - first + 1);
    SendMessageW(list, WM_SETREDRAW, FALSE, 0);
    state.hovered = -1;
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

inline void accept(HWND window, Popup& state, int row) {
    LVITEMW item{};
    item.mask = LVIF_PARAM;
    item.iItem = row;
    if (row < 0 || !ListView_GetItem(GetDlgItem(window, resultsId), &item)) return;
    const auto index = static_cast<size_t>(item.lParam);
    if (index >= state.entries.size()) return;
    const auto id = state.entries[index].id;
    const auto owner = state.owner;
    auto session = state.session.shared_from_this();
    DestroyWindow(window);
    if (IsWindow(owner)) session->activate(id, owner);
}

inline LRESULT CALLBACK keyProc(HWND child, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR data) {
    auto& state = *reinterpret_cast<Popup*>(data);
    if (msg == WM_IME_STARTCOMPOSITION) state.composing = true;
    if (msg == WM_IME_ENDCOMPOSITION || msg == WM_KILLFOCUS) state.composing = false;
    if (msg == WM_NCDESTROY) RemoveWindowSubclass(child, keyProc, 1);
    if (msg == WM_SETFOCUS || msg == WM_KILLFOCUS) InvalidateRect(GetParent(child), &state.searchField, FALSE);
    if (GetDlgCtrlID(child) == resultsId && (msg == WM_MOUSEMOVE || msg == WM_MOUSELEAVE || msg == WM_KEYDOWN)) {
        int row = -1;
        if (msg == WM_MOUSEMOVE) {
            LVHITTESTINFO hit{};
            hit.pt = {static_cast<short>(LOWORD(lp)), static_cast<short>(HIWORD(lp))};
            row = ListView_HitTest(child, &hit);
            TRACKMOUSEEVENT track{sizeof(track), TME_LEAVE, child, 0};
            TrackMouseEvent(&track);
        }
        if (row != state.hovered) {
            state.hovered = row;
            InvalidateRect(child, nullptr, FALSE);
        }
    }
    if (msg == WM_CHAR && !state.composing && (wp == VK_ESCAPE || wp == VK_RETURN || wp == VK_TAB)) return 0;
    if (msg != WM_KEYDOWN || state.composing) return DefSubclassProc(child, msg, wp, lp);
    const auto window = GetParent(child);
    const auto edit = GetDlgItem(window, queryId);
    const auto list = GetDlgItem(window, resultsId);
    if (wp == VK_ESCAPE) {
        PostMessageW(window, WM_CLOSE, 0, 0);
        return 0;
    }
    if (wp == VK_TAB && IsWindowVisible(list)) {
        SetFocus(child == edit ? list : edit);
        return 0;
    }
    const int row = ListView_GetNextItem(list, -1, LVNI_SELECTED);
    if (wp == VK_RETURN) {
        accept(window, state, row);
        return 0;
    }
    if (child == edit && (wp == VK_UP || wp == VK_DOWN)) {
        state.hovered = -1;
        const int count = ListView_GetItemCount(list);
        if (count > 0) selectRow(list, std::clamp(row + (wp == VK_UP ? -1 : 1), 0, count - 1));
        return 0;
    }
    return DefSubclassProc(child, msg, wp, lp);
}

inline void prepareTheme(HWND window, Popup& state) {
    auto& theme = state.theme;
    theme.initialize(window, state.session.host, state.session.darkMode(), state.session.language(), 13);
    if (theme.contrast) return;
    theme.field = theme.footer;
    if (theme.fieldBrush) DeleteObject(theme.fieldBrush);
    theme.fieldBrush = CreateSolidBrush(theme.field);
    theme.border = tabmenu::surfaceBorder(theme);
}

inline void shapePopup(HWND window, Popup& state) {
    if (state.theme.contrast) return;
    RECT bounds{};
    if (!GetWindowRect(window, &bounds)) return;
    const auto& theme = state.theme;
    const bool ready = state.surface.show(window, bounds, theme);
    auto shape = tabmenu::panelRegion(bounds.right - bounds.left, bounds.bottom - bounds.top,
        theme.px(tabmenu::panelCorner), ready ? theme.px(2) : 0);
    if (!shape || !SetWindowRgn(window, shape, TRUE)) {
        if (shape) DeleteObject(shape);
        state.surface.hide();
    }
}

inline void placeResults(HWND list, const dialogui::Theme& theme, size_t entryCount, int width, int height) {
    const int scrollbar = GetSystemMetricsForDpi(SM_CXVSCROLL, theme.scale);
    bool clipped = false;
    // Leave native scrolling intact but clip its gutter out of the popup.
    if (const auto region = CreateRectRgn(0, 0, width, height)) {
        clipped = SetWindowRgn(list, region, FALSE) != 0;
        if (!clipped) DeleteObject(region);
    }
    if (!clipped) SetWindowRgn(list, nullptr, FALSE);
    MoveWindow(list, theme.px(4), theme.px(42), width + (clipped ? scrollbar : 0), height, TRUE);
    const bool needsGutter = !clipped && entryCount > static_cast<size_t>(ListView_GetCountPerPage(list));
    ListView_SetColumnWidth(list, 0, std::max(1, width - (needsGutter ? scrollbar : 0)));
}

inline void layout(HWND window, Popup& state) {
    windowlayout::PhysicalCoordinates coordinates;
    auto& theme = state.theme;
    MONITORINFO monitor{sizeof(monitor)};
    if (!GetMonitorInfoW(MonitorFromRect(&state.button, MONITOR_DEFAULTTONEAREST), &monitor)) return;
    auto list = GetDlgItem(window, resultsId);
    theme.applyFonts(window, -1);
    int longest = 0;
    if (auto dc = GetDC(window)) {
        const auto oldFont = SelectObject(dc, theme.body);
        for (const auto& entry : state.entries) {
            const auto text = entry.label();
            SIZE extent{};
            GetTextExtentPoint32W(dc, text.c_str(), static_cast<int>(text.size()), &extent);
            longest = std::max(longest, MulDiv(extent.cx, 96, theme.scale));
        }
        SelectObject(dc, oldFont);
        ReleaseDC(window, dc);
    }
    const int width = std::max(1, std::min(std::clamp(longest + 57, 248, 370),
        MulDiv(monitor.rcWork.right - monitor.rcWork.left, 96, theme.scale) - 4));
    const int rows = static_cast<int>(std::min<size_t>(8, std::max<size_t>(1, state.entries.size())));
    // The native list leaves a one-DIP inset above its first row even with a hidden header.
    const int availableHeight = monitor.rcWork.bottom - monitor.rcWork.top - theme.px(4);
    const int height = std::max(1, std::min(theme.px(48) + theme.px(1) + rows * theme.px(resultRowHeight) + 1, availableHeight));
    state.searchField = theme.rect(8, 8, width - 16, 30);
    theme.place(window, queryId, 35, 15, std::max(1, width - 51), 17);
    state.resultsWidth = std::max(1, theme.px(width - 8));
    placeResults(list, theme, state.entries.size(), state.resultsWidth, std::max(1, height - theme.px(48)));
    MoveWindow(GetDlgItem(window, emptyId), theme.px(20), theme.px(49),
        std::max(1, theme.px(width - 36)), std::max(1, height - theme.px(55)), TRUE);
    ListView_SetBkColor(list, theme.background);
    ListView_SetTextBkColor(list, CLR_NONE);
    ListView_SetTextColor(list, theme.foreground);
    const auto bounds = popupBounds(state.button, state.bar, monitor.rcWork, state.dock, theme.px(width), height);
    SetWindowPos(window, HWND_TOP, bounds.left, bounds.top, bounds.right - bounds.left, bounds.bottom - bounds.top, SWP_NOACTIVATE);
    if (IsWindowVisible(window)) shapePopup(window, state);
}

inline INT_PTR CALLBACK dialogProc(HWND window, UINT msg, WPARAM wp, LPARAM lp) {
    auto state = reinterpret_cast<Popup*>(GetWindowLongPtrW(window, DWLP_USER));
    if (msg == WM_INITDIALOG) {
        state = reinterpret_cast<Popup*>(lp);
        state->window = window;
        SetWindowLongPtrW(window, DWLP_USER, lp);
        auto& session = state->session;
        prepareTheme(window, *state);
        SetWindowTextW(window, session.tr(L"搜索标签"));
        auto control = [&](const wchar_t* cls, const wchar_t* name, DWORD style, DWORD exStyle, int id) {
            return CreateWindowExW(exStyle, cls, name, WS_CHILD | style, 0, 0, 0, 0, window,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), module, nullptr);
        };
        auto edit = control(L"EDIT", L"", WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, 0, queryId);
        const DWORD ownerDraw = state->theme.contrast ? 0 : LVS_OWNERDRAWFIXED;
        auto list = control(WC_LISTVIEWW, session.tr(L"文档列表"),
            WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_NOCOLUMNHEADER | LVS_SINGLESEL | LVS_SHOWSELALWAYS | ownerDraw, 0, resultsId);
        auto empty = control(L"STATIC", session.tr(L"没有匹配的标签"), SS_NOPREFIX, 0, emptyId);
        if (!edit || !list || !empty) {
            DestroyWindow(window);
            return TRUE;
        }
        ListView_SetExtendedListViewStyle(list, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_INFOTIP);
        LVCOLUMNW column{};
        column.mask = LVCF_WIDTH;
        ListView_InsertColumn(list, 0, &column);
        SendMessageW(edit, EM_SETLIMITTEXT, 255, 0);
        const auto searchLabel = session.tr(L"按文件名搜索");
        SendMessageW(edit, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(searchLabel));
        if (SUCCEEDED(CoCreateInstance(__uuidof(CAccPropServices), nullptr, CLSCTX_INPROC_SERVER,
            __uuidof(IAccPropServices), reinterpret_cast<void**>(state->accessibility.out()))))
            state->accessibility->SetHwndPropStr(edit, static_cast<DWORD>(OBJID_CLIENT), CHILDID_SELF, accessibleNameProperty, searchLabel);
        SetWindowSubclass(edit, keyProc, 1, reinterpret_cast<DWORD_PTR>(state));
        SetWindowSubclass(list, keyProc, 1, reinterpret_cast<DWORD_PTR>(state));
        layout(window, *state);
        refreshResults(window, *state);
        return FALSE;
    }
    if (!state) return FALSE;
    switch (msg) {
    case acceptKeyMessage:
        if (!state->composing && GetForegroundWindow() == window && GetFocus() == reinterpret_cast<HWND>(wp))
            accept(window, *state, ListView_GetNextItem(GetDlgItem(window, resultsId), -1, LVNI_SELECTED));
        return TRUE;
    case WM_ACTIVATE:
        if (LOWORD(wp) == WA_INACTIVE) {
            windowlayout::PhysicalCoordinates coordinates;
            POINT point{};
            // A second click on the same chevron is handled by its normal click action.
            if (reinterpret_cast<HWND>(lp) != state->owner || GetKeyState(VK_LBUTTON) >= 0 ||
                !GetCursorPos(&point) || !PtInRect(&state->button, point)) PostMessageW(window, WM_CLOSE, 0, 0);
        }
        return FALSE;
    case WM_DPICHANGED:
        prepareTheme(window, *state);
        layout(window, *state);
        return TRUE;
    case WM_MEASUREITEM:
        if (wp != resultsId) return FALSE;
        reinterpret_cast<MEASUREITEMSTRUCT*>(lp)->itemHeight = state->theme.px(resultRowHeight);
        return TRUE;
    case WM_DRAWITEM: {
        const auto& row = *reinterpret_cast<const DRAWITEMSTRUCT*>(lp);
        if (row.CtlID != resultsId || row.itemData >= state->entries.size()) return FALSE;
        auto draw = row;
        draw.rcItem.right = std::min(draw.rcItem.right, static_cast<LONG>(state->resultsWidth));
        if (state->hovered >= 0) {
            draw.itemState &= ~ODS_SELECTED;
            if (draw.itemID == static_cast<UINT>(state->hovered)) draw.itemState |= ODS_SELECTED;
        }
        const auto& entry = state->entries[row.itemData];
        if (entry.id == state->initial) draw.itemState |= ODS_CHECKED;
        tabmenu::drawItem(draw, {entry.label(), tabmenu::Glyph::file}, state->theme, nullptr);
        return TRUE;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        auto dc = BeginPaint(window, &ps);
        auto& theme = state->theme;
        RECT bounds{};
        GetClientRect(window, &bounds);
        dialogui::fill(dc, bounds, theme.background);
        const bool focused = GetFocus() == GetDlgItem(window, queryId);
        const auto line = focused && !theme.contrast ? dialogui::blend(theme.background, theme.accent, 48) : theme.border;
        tabmenu::drawSurface(dc, state->searchField, theme.contrast ? 0 : theme.px(tabmenu::controlCorner), theme.field, line);
        tabmenu::drawGlyph(dc, tabmenu::Glyph::search, theme.px(16), theme.px(15), theme, theme.muted);
        EndPaint(window, &ps);
        return TRUE;
    }
    case WM_SHOWWINDOW:
        if (wp) shapePopup(window, *state);
        else state->surface.hide();
        return FALSE;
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
        DestroyWindow(window);
        return TRUE;
    case WM_DESTROY:
        if (state->accessibility)
            state->accessibility->ClearHwndProps(GetDlgItem(window, queryId), static_cast<DWORD>(OBJID_CLIENT), CHILDID_SELF, &accessibleNameProperty, 1);
        return FALSE;
    case WM_NCDESTROY:
        SetWindowLongPtrW(window, DWLP_USER, 0);
        state->window = nullptr;
        if (state->session.tabSearch.get() == state) state->session.tabSearch.reset();
        return FALSE;
    }
    return FALSE;
}
}
