#pragma once
#include "dialog-theme.h"
#include "tab-color.h"
#include <dwmapi.h>
#include <gdiplus.h>

namespace tabmenu {
constexpr int panelCorner = 14;
constexpr int controlCorner = 8;

inline void continuousShape(Gdiplus::GraphicsPath& path, float l, float t, float r, float b, float radius) {
    const float c = std::min(radius, std::min(r - l, b - t) / 2.0f);
    // Two mirrored cubics keep the curvature continuous at the midpoint.
    // Their outer control points lie on the straight edges, where curvature reaches zero.
    const auto corner = [&](float x, float y, float fromX, float fromY, float toX, float toY) {
        const auto point = [&](float from, float to) {
            return Gdiplus::PointF(x + c * (from * fromX + to * toX), y + c * (from * fromY + to * toY));
        };
        path.AddBezier(point(1, 0), point(0.65f, 0), point(0.44f, 0), point(0.22f, 0.22f));
        path.AddBezier(point(0.22f, 0.22f), point(0, 0.44f), point(0, 0.65f), point(0, 1));
    };
    path.StartFigure();
    corner(r, t, -1, 0, 0, 1);
    corner(r, b, 0, -1, -1, 0);
    corner(l, b, 1, 0, 0, -1);
    corner(l, t, 0, 1, 1, 0);
    path.CloseFigure();
}

inline HRGN panelRegion(int width, int height, int radius, int inset = 0) {
    Gdiplus::GraphicsPath path;
    continuousShape(path, static_cast<float>(inset), static_cast<float>(inset), static_cast<float>(width - inset),
        static_cast<float>(height - inset), static_cast<float>(std::max(0, radius - inset)));
    auto dc = CreateCompatibleDC(nullptr);
    if (!dc) return nullptr;
    HRGN result = nullptr;
    {
        Gdiplus::Graphics graphics(dc);
        Gdiplus::Region region(&path);
        result = region.GetHRGN(&graphics);
    }
    DeleteDC(dc);
    return result;
}

inline void drawSurface(HDC dc, const RECT& bounds, int corner, COLORREF fill, COLORREF border) {
    if (IsRectEmpty(&bounds)) return;
    if (!corner) {
        dialogui::rounded(dc, bounds, fill, border, 0);
        return;
    }
    Gdiplus::Graphics graphics(dc);
    graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    Gdiplus::GraphicsPath path;
    continuousShape(path, bounds.left + 0.5f, bounds.top + 0.5f, bounds.right - 0.5f, bounds.bottom - 0.5f,
        static_cast<float>(corner));
    Gdiplus::SolidBrush brush(Gdiplus::Color(255, GetRValue(fill), GetGValue(fill), GetBValue(fill)));
    graphics.FillPath(&brush, &path);
    if (border != fill) {
        Gdiplus::Pen pen(Gdiplus::Color(255, GetRValue(border), GetGValue(border), GetBValue(border)));
        graphics.DrawPath(&pen, &path);
    }
}

inline COLORREF surfaceBorder(const dialogui::Theme& theme) {
    return theme.contrast ? theme.border : dialogui::blend(theme.background, theme.foreground, theme.dark ? 28 : 16);
}

inline void nativeShadow(HWND window, bool enabled) {
    auto library = LoadLibraryW(L"dwmapi.dll");
    if (!library) return;
    using SetAttribute = HRESULT (WINAPI*)(HWND, DWORD, LPCVOID, DWORD);
    auto set = reinterpret_cast<SetAttribute>(GetProcAddress(library, "DwmSetWindowAttribute"));
    const auto policy = enabled ? DWMNCRP_USEWINDOWSTYLE : DWMNCRP_DISABLED;
    if (set) set(window, DWMWA_NCRENDERING_POLICY, &policy, sizeof(policy));
    FreeLibrary(library);
}

// Keep the native window for interaction. A transparent, non-activating
// surface beneath it supplies the alpha-blended corners and the matching shadow.
class Surface {
    HWND layer = nullptr;
    int padding = 0;

public:
    Surface() = default;
    ~Surface() { reset(); }
    Surface(const Surface&) = delete;
    Surface& operator=(const Surface&) = delete;

    void reset() {
        if (layer) DestroyWindow(layer);
        layer = nullptr;
    }

    bool visible() const { return layer && IsWindowVisible(layer); }

    void hide() {
        if (layer) ShowWindow(layer, SW_HIDE);
    }

    void place(HWND popup, const RECT& bounds) {
        if (layer) SetWindowPos(layer, popup, bounds.left - padding, bounds.top - padding, 0, 0,
            SWP_NOSIZE | SWP_NOACTIVATE | SWP_NOOWNERZORDER | SWP_SHOWWINDOW);
    }

    bool show(HWND popup, const RECT& bounds, const dialogui::Theme& theme) {
        using namespace Gdiplus;
        hide();
        const auto scale = dpi(popup);
        const auto px = [scale](int value) { return MulDiv(value, scale, 96); };
        padding = px(14);
        const int width = bounds.right - bounds.left + 2 * padding;
        const int height = bounds.bottom - bounds.top + 2 * padding;
        if (width <= 0 || height <= 0 || width > 8192 || height > 8192) return false;
        if (!layer) {
            DWORD style = WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE;
            if (GetWindowLongPtrW(popup, GWL_EXSTYLE) & WS_EX_TOPMOST) style |= WS_EX_TOPMOST;
            layer = CreateWindowExW(style, L"STATIC", L"", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, module, nullptr);
            if (!layer) return false;
        }
        auto dc = CreateCompatibleDC(nullptr);
        if (!dc) return false;
        BITMAPINFO info{};
        info.bmiHeader = {sizeof(BITMAPINFOHEADER), width, -height, 1, 32, BI_RGB};
        void* pixels = nullptr;
        auto dib = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
        if (!dib) { DeleteDC(dc); return false; }
        auto old = SelectObject(dc, dib);
        {
            Bitmap image(width, height, width * 4, PixelFormat32bppPARGB, static_cast<BYTE*>(pixels));
            Graphics graphics(&image);
            graphics.SetSmoothingMode(SmoothingModeAntiAlias);
            graphics.Clear(Color(0, 0, 0, 0));
            const float l = static_cast<float>(padding), t = l;
            const float r = static_cast<float>(width - padding), b = static_cast<float>(height - padding);
            const float radius = static_cast<float>(px(panelCorner)), offset = static_cast<float>(px(2));
            const BYTE density = theme.dark ? 12 : 8;
            for (int dip = 9; dip > 0; --dip) {
                const float spread = static_cast<float>(px(dip));
                GraphicsPath shadow;
                continuousShape(shadow, l - spread, t - spread + offset, r + spread, b + spread + offset, radius + spread);
                SolidBrush shade(Color(static_cast<BYTE>(2 + (9 - dip) * density / 9), 0, 0, 0));
                graphics.FillPath(&shade, &shadow);
            }
            GraphicsPath panel;
            continuousShape(panel, l, t, r, b, radius);
            SolidBrush fill(Color(255, GetRValue(theme.background), GetGValue(theme.background), GetBValue(theme.background)));
            graphics.FillPath(&fill, &panel);
        }
        SIZE size{width, height};
        POINT source{}, position{bounds.left - padding, bounds.top - padding};
        BLENDFUNCTION alpha{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
        const bool ready = UpdateLayeredWindow(layer, nullptr, &position, &size, dc, &source, 0, &alpha, ULW_ALPHA) != FALSE;
        SelectObject(dc, old);
        DeleteObject(dib);
        DeleteDC(dc);
        if (ready) place(popup, bounds);
        return ready;
    }
};

enum class Glyph { none, save, saveAs, rename, folder, external, move, lock, close, stack, more, check, file, history,
    trash, sliders, info, search, dashboard, restore, sort };

inline void drawGlyph(HDC dc, Glyph glyph, int x, int y, const dialogui::Theme& theme, COLORREF color) {
    if (glyph == Glyph::none) return;
    Gdiplus::Graphics graphics(dc);graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    Gdiplus::Pen pen(Gdiplus::Color(255,GetRValue(color),GetGValue(color),GetBValue(color)),std::max(1.0f,(float)theme.px(1)*1.1f));
    pen.SetStartCap(Gdiplus::LineCapRound);pen.SetEndCap(Gdiplus::LineCapRound);pen.SetLineJoin(Gdiplus::LineJoinRound);
    auto line = [&](std::initializer_list<POINT> points) {
        std::vector<Gdiplus::PointF> path;for(auto p:points)path.emplace_back((Gdiplus::REAL)(x+theme.px(p.x)),(Gdiplus::REAL)(y+theme.px(p.y)));
        if(path.size()>1)graphics.DrawLines(&pen,path.data(),(INT)path.size());
    };
    switch (glyph) {
    case Glyph::save:
        line({{2,2},{11,2},{14,5},{14,14},{2,14},{2,2}});
        line({{5,2},{5,6},{11,6},{11,2}});
        line({{5,14},{5,9},{11,9},{11,14}});
        break;
    case Glyph::saveAs:
        line({{3,2},{9,2},{13,6},{13,14},{3,14},{3,2}});
        line({{9,2},{9,6},{13,6}});
        line({{8,8},{8,12}}); line({{6,10},{11,10}});
        break;
    case Glyph::rename:
        line({{3,10},{11,2},{14,5},{6,13},{2,14},{3,10}});
        line({{9,4},{12,7}});
        break;
    case Glyph::folder:
        line({{2,13},{2,4},{6,4},{8,6},{14,6},{14,7}});
        line({{2,13},{5,8},{15,8},{13,13},{2,13}});
        break;
    case Glyph::external:
        line({{7,4},{3,4},{3,14},{13,14},{13,9}});
        line({{9,2},{15,2},{15,8}}); line({{15,2},{7,10}});
        break;
    case Glyph::move:
        line({{2,3},{14,3},{14,13},{2,13},{2,3}});
        line({{2,6},{14,6}}); line({{7,6},{7,13}});
        break;
    case Glyph::lock:
        line({{3,7},{13,7},{13,14},{3,14},{3,7}});
        line({{5,7},{5,4},{7,2},{9,2},{11,4},{11,7}}); line({{8,10},{8,12}});
        break;
    case Glyph::close:
        line({{4,4},{13,13}}); line({{12,4},{3,13}});
        break;
    case Glyph::stack:
        line({{2,5},{8,2},{14,5},{8,8},{2,5}});
        line({{2,9},{8,12},{14,9}});
        break;
    case Glyph::more:
        line({{3,8},{5,8}}); line({{7,8},{9,8}}); line({{11,8},{13,8}});
        break;
    case Glyph::check:
        line({{3,8},{7,12},{14,4}});
        break;
    case Glyph::file:
        line({{3,2},{9,2},{13,6},{13,14},{3,14},{3,2}});
        line({{9,2},{9,6},{13,6}});
        line({{5,8},{11,8}}); line({{5,11},{11,11}});
        break;
    case Glyph::history:
        graphics.DrawArc(&pen,(Gdiplus::REAL)(x+theme.px(2)),(Gdiplus::REAL)(y+theme.px(2)),
            (Gdiplus::REAL)theme.px(12),(Gdiplus::REAL)theme.px(12),210.0f,290.0f);
        line({{1,3},{1,7},{5,7}});
        line({{8,5},{8,8},{11,10}});
        break;
    case Glyph::trash:
        line({{2,4},{14,4}}); line({{6,4},{6,2},{10,2},{10,4}});
        line({{4,4},{5,14},{11,14},{12,4}});
        line({{7,6},{7,12}}); line({{9,6},{9,12}});
        break;
    case Glyph::sliders:
        line({{2,5},{5,5}}); line({{8,5},{14,5}});
        line({{2,11},{9,11}}); line({{12,11},{14,11}});
        line({{6,3},{6,7}}); line({{10,9},{10,13}});
        break;
    case Glyph::info:
        line({{6,2},{10,2},{14,6},{14,10},{10,14},{6,14},{2,10},{2,6},{6,2}});
        line({{8,4},{8,6}}); line({{8,7},{8,12}});
        break;
    case Glyph::search:
        graphics.DrawEllipse(&pen,(Gdiplus::REAL)(x+theme.px(2)),(Gdiplus::REAL)(y+theme.px(2)),
            (Gdiplus::REAL)theme.px(9),(Gdiplus::REAL)theme.px(9));
        line({{10,10},{14,14}});
        break;
    case Glyph::dashboard:
        line({{3,2},{13,2},{14,3},{14,13},{13,14},{3,14},{2,13},{2,3},{3,2}});
        line({{2,6},{14,6}});
        line({{7,6},{7,14}});
        break;
    case Glyph::restore:
        line({{7,3},{13,3},{14,4},{14,12},{13,13},{3,13},{2,12},{2,9}});
        line({{5,2},{2,5},{5,8}});
        line({{2,5},{9,5}});
        break;
    case Glyph::sort:
        line({{2,4},{8,4}}); line({{2,8},{7,8}}); line({{2,12},{5,12}});
        line({{12,3},{12,13}}); line({{9,10},{12,13},{15,10}});
        break;
    case Glyph::none:
        break;
    }

}

struct Item {
    std::wstring label;
    Glyph glyph;
    bool dangerIcon = false;
    bool dangerText = false;
    std::wstring detail;
    bool groupStart = false;
    bool submenu = false;
    COLORREF swatch = CLR_INVALID;
};

constexpr int groupSpacing = 7;

inline void drawItem(const DRAWITEMSTRUCT& draw, const Item& item, const dialogui::Theme& theme, HFONT detailFont) {
    HDC dc = draw.hDC;
    int saved = SaveDC(dc);
    if (!saved) return;
    RECT row = draw.rcItem;
    IntersectClipRect(dc, row.left, row.top, row.right, row.bottom);
    dialogui::fill(dc, row, theme.background);
    if (item.groupStart) {
        const int padding = theme.px(groupSpacing);
        row.top += padding / 2;
        row.bottom -= padding - padding / 2;
    }
    // The native cascade glyph sits about 1.5 DIP above the item midpoint.
    if (item.submenu) OffsetRect(&row, 0, -MulDiv(3, theme.scale, 192));
    bool disabled = (draw.itemState & (ODS_DISABLED | ODS_GRAYED)) != 0;
    bool highlighted = (draw.itemState & ODS_SELECTED) && !disabled;
    if (highlighted) {
        COLORREF highlight = dialogui::blend(theme.background, theme.accent, 14);
        RECT inset = row;
        InflateRect(&inset, -theme.px(4), -theme.px(item.submenu ? 2 : 1));
        drawSurface(dc, inset, theme.px(controlCorner), highlight, highlight);
    }
    COLORREF danger = theme.dark ? RGB(244,151,156) : RGB(173,60,68);
    COLORREF icon = disabled ? theme.muted : item.dangerIcon ? danger : highlighted ? theme.accent : theme.muted;
    Glyph glyph = (draw.itemState & ODS_CHECKED) ? Glyph::check : item.glyph;
    if(item.swatch!=CLR_INVALID){
        const int left=row.left+theme.px(12),top=(row.top+row.bottom-theme.px(14))/2;
        RECT bounds{left,top,left+theme.px(14),top+theme.px(14)};
        const bool checked=(draw.itemState&ODS_CHECKED)!=0;
        drawSurface(dc,bounds,theme.px(7),item.swatch,checked?theme.foreground:item.swatch);
        if(checked)drawGlyph(dc,Glyph::check,left-theme.px(1),top-theme.px(1),theme,
            tabcolor::foreground(item.swatch));
    }else drawGlyph(dc, glyph, row.left + theme.px(11), row.top + (row.bottom - row.top - theme.px(16)) / 2, theme, icon);

    SelectObject(dc, theme.body);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, disabled ? theme.muted : item.dangerText ? danger : highlighted ? theme.accent : theme.foreground);
    RECT text = row;
    text.left += theme.px(34);
    text.right -= theme.px(16);
    if (!item.detail.empty()) {
        text.top += theme.px(4);
        text.bottom = row.top + theme.px(24);
    }
    DrawTextW(dc, item.label.c_str(), -1, &text, DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
    if (!item.detail.empty()) {
        if (detailFont) SelectObject(dc, detailFont);
        SetTextColor(dc, theme.muted);
        text.top = text.bottom;
        text.bottom = row.bottom - theme.px(4);
        DrawTextW(dc, item.detail.c_str(), -1, &text, DT_VCENTER | DT_SINGLELINE | DT_PATH_ELLIPSIS | DT_NOPREFIX);
    }
    RestoreDC(dc, saved);
}

// USER32 still owns menus, tracking, commands and cascades. Style only the
// popup frames created on this thread while our menu is being tracked.
class MenuFrames {
    inline static thread_local MenuFrames* current = nullptr;
    struct Frame { RECT bounds{}; HRGN original = nullptr; Surface surface; bool shadowDisabled = false; };
    MenuFrames* previous = nullptr;
    const dialogui::Theme& theme;
    HHOOK hook = nullptr;
    UINT_PTR timer = 0;
    bool updating = false;
    std::map<HWND,Frame> windows;

    void paintFrame(HWND window) const {
        const auto frame = windows.find(window);
        if (frame == windows.end() || IsRectEmpty(&frame->second.bounds)) return;
        RECT bounds{}, client{};
        if (!GetWindowRect(window, &bounds) || !GetClientRect(window, &client)) return;
        MapWindowPoints(window, nullptr, reinterpret_cast<POINT*>(&client), 2);
        OffsetRect(&client, -bounds.left, -bounds.top);
        const SIZE size{bounds.right - bounds.left, bounds.bottom - bounds.top};
        if (auto dc = GetWindowDC(window)) {
            auto shape = panelRegion(size.cx, size.cy, MulDiv(panelCorner, dpi(window), 96));
            if (shape) {
                ExtSelectClipRgn(dc, shape, RGN_AND);
                ExcludeClipRect(dc, client.left, client.top, client.right, client.bottom);
                dialogui::fill(dc, {0, 0, size.cx, size.cy}, theme.background);
                DeleteObject(shape);
            }
            ReleaseDC(window, dc);
        }
    }

    static LRESULT CALLBACK frameProc(HWND window, UINT message, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR data) {
        auto& menu = *reinterpret_cast<MenuFrames*>(data);
        if (message == WM_NCPAINT) {
            const auto frame = menu.windows.find(window);
            if (frame != menu.windows.end() && !IsRectEmpty(&frame->second.bounds)) {
                menu.paintFrame(window);
                return 0;
            }
        }
        const auto result = DefSubclassProc(window, message, wp, lp);
        if (message == WM_NCACTIVATE || message == WM_ERASEBKGND) menu.paintFrame(window);
        if (message == WM_SHOWWINDOW && !wp) {
            if (auto frame = menu.windows.find(window); frame != menu.windows.end()) frame->second.surface.hide();
        }
        if (message == WM_NCDESTROY) {
            RemoveWindowSubclass(window, frameProc, id);
            const auto frame = menu.windows.find(window);
            if (frame != menu.windows.end()) {
                if (frame->second.original) DeleteObject(frame->second.original);
                menu.windows.erase(frame);
            }
        }
        return result;
    }

    void shape(HWND window) {
        if (updating || !IsWindowVisible(window)) return;
        wchar_t name[12]{};
        if (!GetClassNameW(window, name, ARRAYSIZE(name)) || wcscmp(name, L"#32768")) return;
        RECT bounds{};
        if (!GetWindowRect(window, &bounds) || IsRectEmpty(&bounds)) return;
        const SIZE size{bounds.right-bounds.left, bounds.bottom-bounds.top};
        auto known = windows.find(window);
        if (known == windows.end()) {
            SetWindowSubclass(window, frameProc, reinterpret_cast<UINT_PTR>(this), reinterpret_cast<DWORD_PTR>(this));
            auto region = CreateRectRgn(0, 0, 0, 0);
            if (region && GetWindowRgn(window, region) == ERROR) { DeleteObject(region); region = nullptr; }
            known = windows.try_emplace(window).first;
            known->second.original = region;
        }
        auto& frame = known->second;
        if (EqualRect(&bounds, &frame.bounds) && frame.surface.visible()) return;
        const auto scale = dpi(window);
        updating = true;
        const bool surfaceReady = frame.surface.show(window, bounds, theme);
        auto rounded = panelRegion(size.cx, size.cy, MulDiv(panelCorner, scale, 96), surfaceReady ? MulDiv(2, scale, 96) : 0);
        if (rounded) {
            frame.bounds = bounds;
            if (SetWindowRgn(window, rounded, TRUE)) {
                if (surfaceReady && !frame.shadowDisabled) {
                    nativeShadow(window, false);
                    frame.shadowDisabled = true;
                }
                paintFrame(window);
            } else {
                frame.bounds = {};
                frame.surface.hide();
                DeleteObject(rounded);
            }
        } else {
            frame.surface.hide();
        }
        updating = false;
    }

    static LRESULT CALLBACK callProc(int code, WPARAM wp, LPARAM lp) {
        if (code == HC_ACTION && current) {
            const auto message = reinterpret_cast<const CWPRETSTRUCT*>(lp);
            if (message->message == WM_WINDOWPOSCHANGED || message->message == WM_SHOWWINDOW) current->shape(message->hwnd);
            if (message->message == WM_ENTERIDLE && message->wParam == MSGF_MENU)
                current->shape(reinterpret_cast<HWND>(message->lParam));
        }
        return CallNextHookEx(nullptr, code, wp, lp);
    }
    static BOOL CALLBACK shapeVisibleFrame(HWND window, LPARAM state) {
        reinterpret_cast<MenuFrames*>(state)->shape(window);
        return TRUE;
    }
    static void CALLBACK onTimer(HWND, UINT, UINT_PTR id, DWORD) {
        if (current && current->timer == id)
            EnumThreadWindows(GetCurrentThreadId(), shapeVisibleFrame, reinterpret_cast<LPARAM>(current));
    }
public:
    explicit MenuFrames(const dialogui::Theme& palette) : theme(palette) {
        previous = current;
        current = this;
        hook = SetWindowsHookExW(WH_CALLWNDPROCRET, callProc, nullptr, GetCurrentThreadId());
        // Native menus can finish their first layout after the show notification.
        timer = SetTimer(nullptr, 0, 20, onTimer);
    }
    ~MenuFrames() {
        if (timer) KillTimer(nullptr, timer);
        if (hook) UnhookWindowsHookEx(hook);
        current = previous;
        for (const auto& [window, frame] : windows) {
            RemoveWindowSubclass(window, frameProc, reinterpret_cast<UINT_PTR>(this));
            if (frame.shadowDisabled) nativeShadow(window, true);
            if (!SetWindowRgn(window, frame.original, FALSE) && frame.original) DeleteObject(frame.original);
        }
    }
    MenuFrames(const MenuFrames&) = delete;
    MenuFrames& operator=(const MenuFrames&) = delete;
};

class Menu {
    HWND owner;
    HMENU root;
    dialogui::Theme theme;
    const int rowHeight;
    HFONT detailFont = nullptr;
    bool themed = false;
    ULONG_PTR graphicsToken=0;
    std::vector<std::unique_ptr<Item>> items;
    std::set<HMENU> groupBreaks;

    Item* findItem(ULONG_PTR data) const {
        for (const auto& item : items) {
            if ((ULONG_PTR)item.get() == data) return item.get();
        }
        return nullptr;
    }

    static LRESULT CALLBACK ownerProc(HWND window, UINT message, WPARAM wp, LPARAM lp, UINT_PTR, DWORD_PTR data) {
        auto& menu = *(Menu*)data;
        if (message == WM_MEASUREITEM && wp == 0) {
            auto& measure = *(MEASUREITEMSTRUCT*)lp;
            if (measure.CtlType == ODT_MENU) {
                if (auto item = menu.findItem(measure.itemData)) {
                    auto dc = GetDC(window);
                    auto previousFont = SelectObject(dc, menu.theme.body);
                    SIZE label{};
                    GetTextExtentPoint32W(dc, item->label.c_str(), (int)item->label.size(), &label);
                    if (!item->detail.empty()) {
                        if (menu.detailFont) SelectObject(dc, menu.detailFont);
                        SIZE detail{};
                        GetTextExtentPoint32W(dc, item->detail.c_str(), (int)item->detail.size(), &detail);
                        label.cx = std::max(label.cx, detail.cx);
                    }
                    SelectObject(dc, previousFont);
                    ReleaseDC(window, dc);
                    int width = (int)label.cx + menu.theme.px(64);
                    measure.itemWidth = item->detail.empty() ? std::max(menu.theme.px(218), width)
                        : std::clamp(width, menu.theme.px(290), menu.theme.px(420));
                    measure.itemHeight = menu.theme.px(item->detail.empty() ? menu.rowHeight : 48);
                    if (item->groupStart) measure.itemHeight += menu.theme.px(groupSpacing);
                    return TRUE;
                }
            }
        }
        if (message == WM_DRAWITEM && wp == 0) {
            auto& draw = *(DRAWITEMSTRUCT*)lp;
            if (draw.CtlType == ODT_MENU) {
                if (auto item = menu.findItem(draw.itemData)) {
                    drawItem(draw, *item, menu.theme, menu.detailFont);
                    return TRUE;
                }
            }
        }
        return DefSubclassProc(window, message, wp, lp);
    }

    void setBackground(HMENU popup) const {
        if (!themed || !popup) return;
        MENUINFO info{sizeof(info)};
        info.fMask = MIM_BACKGROUND | MIM_STYLE;
        info.hbrBack = theme.backgroundBrush;
        info.dwStyle = MNS_NOCHECK;
        SetMenuInfo(popup, &info);
    }

    bool insert(HMENU popup, UINT id, const wchar_t* label, Glyph glyph, bool enabled, bool checked,
        bool dangerIcon, bool dangerText, HMENU branch = nullptr, const wchar_t* detail = L"", COLORREF swatch = CLR_INVALID) {
        if (!popup) return false;
        MENUITEMINFOW info{sizeof(info)};
        info.fMask = MIIM_ID | MIIM_FTYPE | MIIM_STRING | MIIM_STATE;
        info.wID = id;
        info.fType = themed ? MFT_OWNERDRAW : MFT_STRING;
        info.fState = (enabled ? MFS_ENABLED : MFS_DISABLED) | (checked ? MFS_CHECKED : 0);
        std::wstring caption = label;
        if (*detail) caption += std::wstring(L"  —  ") + detail;
        if (!themed && caption.size() > 220) caption = caption.substr(0, 217) + L"…";
        // Preserve literal ampersands in file names even in the system fallback.
        std::wstring escaped;
        for (auto ch : caption) {
            if (ch == L'&') escaped += L'&';
            escaped += ch;
        }
        info.dwTypeData = escaped.data();
        if (branch) {
            info.fMask |= MIIM_SUBMENU;
            info.hSubMenu = branch;
        }
        if (themed) {
            items.push_back(std::make_unique<Item>(Item{label, glyph, dangerIcon, dangerText, detail,
                groupBreaks.erase(popup) != 0, branch != nullptr, swatch}));
            info.fMask |= MIIM_DATA;
            info.dwItemData = (ULONG_PTR)items.back().get();
        }
        return InsertMenuItemW(popup, (UINT)GetMenuItemCount(popup), TRUE, &info) != FALSE;
    }

public:
    Menu(HWND ownerWindow, Host host, bool dark, int language, int itemHeight = 30)
        : owner(ownerWindow), root(CreatePopupMenu()), rowHeight(itemHeight) {
        Gdiplus::GdiplusStartupInput input;Gdiplus::GdiplusStartup(&graphicsToken,&input,nullptr);
        theme.initialize(owner, host, dark, language, 13);
        // High contrast and hosts that reject subclassing use system drawing.
        themed = root && !theme.contrast && SetWindowSubclass(owner, ownerProc, (UINT_PTR)this, (DWORD_PTR)this);
        setBackground(root);
    }
    Menu(const Menu&) = delete;
    Menu& operator=(const Menu&) = delete;
    ~Menu() {
        if (themed) RemoveWindowSubclass(owner, ownerProc, (UINT_PTR)this);
        if (root) DestroyMenu(root);
        if (detailFont) DeleteObject(detailFont);
        if(graphicsToken)Gdiplus::GdiplusShutdown(graphicsToken);
    }

    HMENU handle() const { return root; }
    void addSwatch(HMENU popup,UINT id,const wchar_t* label,COLORREF swatch,bool checked){
        insert(popup,id,label,Glyph::none,true,checked,false,false,nullptr,L"",swatch);
    }
    void add(HMENU popup, UINT id, const wchar_t* label, Glyph glyph = Glyph::none, bool enabled = true,
        bool checked = false, bool dangerIcon = false, bool dangerText = false) {
        insert(popup, id, label, glyph, enabled, checked, dangerIcon, dangerText);
    }
    void addFile(UINT id, const std::wstring& file) {
        if (themed && !detailFont) {
            LOGFONTW font{};
            if (GetObjectW(theme.body, sizeof(font), &font)) {
                font.lfHeight = -theme.px(12);
                detailFont = CreateFontIndirectW(&font);
            }
        }
        auto slash = file.find_last_of(L"\\/");
        auto name = slash == std::wstring::npos ? file : file.substr(slash + 1);
        auto folder = slash == std::wstring::npos ? L"" : file.substr(0, slash == 2 && file[1] == L':' ? 3 : slash);
        insert(root, id, name.c_str(), Glyph::file, true, false, false, false, nullptr, folder.c_str());
    }
    void separator(HMENU popup) {
        if (!popup) return;
        if (themed) groupBreaks.insert(popup);
        else AppendMenuW(popup, MF_SEPARATOR, 0, nullptr);
    }
    void separator() { separator(root); }
    HMENU submenu(HMENU parent, UINT id, const wchar_t* label, Glyph glyph, bool dangerIcon = false) {
        if (!parent) return nullptr;
        HMENU branch = CreatePopupMenu();
        if (!branch) return nullptr;
        if (!insert(parent, id, label, glyph, true, false, dangerIcon, false, branch)) {
            DestroyMenu(branch);
            return nullptr;
        }
        setBackground(branch);
        return branch;
    }
    UINT track(POINT screen) const {
        if (!root) return 0;
        if (!themed) return TrackPopupMenu(root, TPM_RETURNCMD | TPM_NONOTIFY, screen.x, screen.y, 0, owner, nullptr);
        MenuFrames frames(theme);
        return TrackPopupMenu(root, TPM_RETURNCMD, screen.x, screen.y, 0, owner, nullptr);
    }
};

constexpr UINT sortGroupByNameId = 21;

inline void populate(Menu& menu, const View& view, int language, bool canSortGroup = true) {
    auto tr = [=](const wchar_t* key) { return i18n::text(language, key); };
    HMENU root = menu.handle();
    menu.add(root, 2, tr(L"保存"), Glyph::save, !view.readOnly);
    menu.add(root, 3, tr(L"另存为…"), Glyph::saveAs, !view.readOnly);
    menu.add(root, 20, tr(L"重命名文件…"), Glyph::rename, !view.readOnly && storage::localFile(view.path));
    menu.add(root, 11, tr(L"打开所在文件夹"), Glyph::folder, !view.path.empty() && view.path.find(L"://") == std::wstring::npos);
    menu.separator();
    menu.add(root, 12, tr(L"在独立窗口中显示"), Glyph::external);
    HMENU move = menu.submenu(root, 100, tr(L"移动标签"), Glyph::move);
    menu.add(move, 13, tr(L"移到新标签组窗口"));
    menu.add(move, 14, tr(L"移动到标签组…"));
    menu.add(move, 15, tr(L"新建为独立窗口"));
    menu.add(root, 10, tr(L"锁定标签"), Glyph::lock, true, view.locked);
    menu.add(root, sortGroupByNameId, tr(L"本组按文件名排序"), Glyph::sort, canSortGroup);
    menu.separator();
    menu.add(root, 5, tr(L"关闭当前标签"), Glyph::close, !view.locked, false, true);
    HMENU close = menu.submenu(root, 101, tr(L"批量关闭"), Glyph::stack, true);
    menu.add(close, 6, tr(L"关闭其他标签"));
    menu.add(close, 7, tr(L"关闭左侧标签"));
    menu.add(close, 8, tr(L"关闭右侧标签"));
    menu.add(close, 9, tr(L"关闭全部标签"), Glyph::none, true, false, false, true);
    menu.separator();
    HMENU more = menu.submenu(root, 102, tr(L"更多操作"), Glyph::more);
    menu.add(more, 1, tr(L"切换到此文档"));
    menu.add(more, 4, tr(L"保存本组全部标签"));
    menu.add(more, 17, tr(L"最近关闭…"), Glyph::history);
    menu.add(more, 18, tr(L"重置此文件的标签设置"), Glyph::none, storage::localFile(view.path));
    menu.add(more, 19, tr(L"管理中心"), Glyph::dashboard);
}

constexpr int optionsRowHeight = 29;
constexpr UINT dockTopCommand = 6;
constexpr UINT dockBottomCommand = 7;
constexpr UINT managementCommand = 60;
constexpr UINT mixedGroupCommand = 61;
constexpr UINT dockLeftCommand = 63;
constexpr UINT dockRightCommand = 64;
constexpr UINT sidebarEdgeRevealCommand = 65;
constexpr UINT tabSettingsMenu = 104;
constexpr UINT tabPositionMenu = 105;
constexpr UINT languageCommand = 200;

constexpr int dockPositionForCommand(UINT command) {
    switch (command) {
        case dockLeftCommand: return 0;
        case dockTopCommand: return 1;
        case dockRightCommand: return 2;
        case dockBottomCommand: return 3;
        default: return -1;
    }
}

inline void populateOptions(Menu& menu, const Settings& settings, int language) {
    auto tr = [=](const wchar_t* key) { return i18n::text(language, key); };
    auto add = [&](HMENU popup, UINT id, const wchar_t* label, Glyph glyph = Glyph::none, bool checked = false) {
        menu.add(popup, id, tr(label), glyph, true, checked);
    };
    HMENU root = menu.handle();
    add(root, managementCommand, L"管理中心", Glyph::dashboard);
    add(root, mixedGroupCommand, L"混合 Office 标签组…", Glyph::stack);
    add(root, 17, L"最近关闭…", Glyph::history);
    menu.separator();
    HMENU settingsMenu=menu.submenu(root,tabSettingsMenu,tr(L"标签设置"),Glyph::sliders);
    add(settingsMenu, 1, L"显示标签栏", Glyph::move, settings.visible);
    add(settingsMenu, 2, L"单任务栏模式", Glyph::stack, settings.group);
    add(settingsMenu, 4, L"单标签时自动隐藏", Glyph::none, settings.autoHide);

    HMENU closing = menu.submenu(settingsMenu, 100, tr(L"点击窗口关闭按钮时"), Glyph::close);
    const wchar_t* actions[] = {L"每次询问", L"只关闭当前文档", L"关闭本组全部文档"};
    for (int i = 0; i < 3; ++i) add(closing, 40 + i, actions[i], Glyph::none, settings.frameCloseAction == i);

    HMENU appearance = menu.submenu(settingsMenu, 101, tr(L"标签外观"), Glyph::move);
    add(appearance, 23, L"融入应用背景（浅灰开口标签）", Glyph::none, settings.barStyle == 1);
    add(appearance, 24, L"独立标签栏（白色圆角面板）", Glyph::none, settings.barStyle == 0 && !settings.grayPanel);
    add(appearance, 27, L"独立标签栏（灰色背景）", Glyph::none, settings.barStyle == 0 && settings.grayPanel);
    menu.separator(appearance);
    add(appearance, 21, L"强调线：顶部", Glyph::none, settings.accentPosition == 1);
    add(appearance, 20, L"强调线：底部", Glyph::none, settings.accentPosition == 0);
    add(appearance, 22, L"强调线：无", Glyph::none, settings.accentPosition == 2);
    menu.separator(appearance);
    add(appearance, 25, L"标签栏颜色…");
    add(appearance, 26, L"恢复默认颜色");
    menu.separator(appearance);
    HMENU theme = menu.submenu(appearance, 103, tr(L"明暗主题"), Glyph::none);
    const wchar_t* themes[] = {L"跟随 Office / 系统（默认）", L"始终浅色", L"始终深色", L"仅跟随系统"};
    for (int i = 0; i < 4; ++i) add(theme, 30 + i, themes[i], Glyph::none, settings.themeMode == i);

    HMENU languages = menu.submenu(settingsMenu, 102, tr(L"语言 / Language"), Glyph::none);
    add(languages, languageCommand, L"跟随系统（默认）", Glyph::none, settings.language == 0);
    for (int mode = 1; mode <= i18n::languageCount; ++mode)
        menu.add(languages, languageCommand + mode, i18n::languages[mode - 1].name, Glyph::none, true, settings.language == mode);
    add(settingsMenu, 5, L"双击标签关闭", Glyph::none, settings.doubleClose);
    menu.separator();

    HMENU positions = menu.submenu(settingsMenu, tabPositionMenu, tr(L"标签位置"), Glyph::none);
    add(positions, dockTopCommand, L"标签置于顶部", Glyph::none, settings.position == 1);
    add(positions, dockBottomCommand, L"标签置于底部", Glyph::none, settings.position == 3);
    add(positions, dockLeftCommand, L"标签置于左侧", Glyph::none, settings.position == 0);
    add(positions, dockRightCommand, L"标签置于右侧", Glyph::none, settings.position == 2);
    add(settingsMenu, sidebarEdgeRevealCommand, L"在窗口边缘唤出已收起的侧栏", Glyph::none, settings.sidebarEdgeReveal);
    add(settingsMenu, 8, L"恢复窗口排列与任务栏", Glyph::stack);
    add(settingsMenu, 12, settings.position==0||settings.position==2?L"侧栏宽度…":L"默认标签宽度…", Glyph::sliders);
    menu.add(settingsMenu, 18, tr(L"清除本应用已记住的文件设置"), Glyph::trash, true, false, true);
    add(root, 15, L"恢复标签栏与窗口", Glyph::restore);
}
constexpr UINT clearRecentId = 100;

inline void populateRecent(Menu& menu, const std::vector<std::wstring>& files, int language) {
    auto tr = [=](const wchar_t* key) { return i18n::text(language, key); };
    for (size_t index = 0; index < files.size(); ++index) menu.addFile((UINT)index + 1, files[index]);
    if (files.empty()) menu.add(menu.handle(), 0, tr(L"暂无最近关闭的文件"), Glyph::history, false);
    menu.separator();
    menu.add(menu.handle(), clearRecentId, tr(L"清空最近关闭记录"), Glyph::trash, !files.empty(), false, true, true);
}
}
