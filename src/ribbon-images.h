#pragma once
#include "com.h"
#include <olectl.h>
#include <gdiplus.h>

namespace ribbonimages {
// These commands have no dependable shared imageMso in older Office builds.
// Supply the picture ourselves, independently of Office's control catalogue.
inline HRESULT create(const std::wstring& id, IPictureDisp** result) {
    if (!result) return E_POINTER;
    *result = nullptr;
    if (id != L"ootGroup" && id != L"ootMixed" && id != L"ootRestore" && id != L"ootRecover" && id != L"ootPinnedGroups") return E_INVALIDARG;
    Gdiplus::GdiplusStartupInput startup;
    ULONG_PTR token = 0;
    if (Gdiplus::GdiplusStartup(&token, &startup, nullptr) != Gdiplus::Ok) return E_FAIL;
    HRESULT hr = E_FAIL;
    {
        Gdiplus::Bitmap bitmap(32, 32, PixelFormat32bppARGB);
        Gdiplus::Graphics g(&bitmap);
        g.Clear(Gdiplus::Color(0, 0, 0, 0));
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        Gdiplus::Pen pen(Gdiplus::Color(255, 74, 102, 143), 2.0f);
        pen.SetLineJoin(Gdiplus::LineJoinRound);
        pen.SetStartCap(Gdiplus::LineCapRound);
        pen.SetEndCap(Gdiplus::LineCapRound);
        auto window = [&](float x, float y, float w, float h) {
            g.DrawRectangle(&pen, x, y, w, h);
            g.DrawLine(&pen, x, y + 4, x + w, y + 4);
        };
        if (id == L"ootGroup") {
            window(4, 4, 17, 17);
            window(11, 11, 17, 17);
        } else if (id == L"ootMixed") {
            pen.SetColor(Gdiplus::Color(255, 40, 97, 179)); window(3, 4, 14, 14);
            pen.SetColor(Gdiplus::Color(255, 34, 124, 79)); window(15, 9, 14, 14);
            pen.SetColor(Gdiplus::Color(255, 192, 76, 49)); window(8, 16, 14, 13);
        } else if (id == L"ootRestore") {
            window(3, 4, 12, 13); window(17, 15, 12, 13);
            g.DrawLine(&pen, 20, 4, 28, 4); g.DrawLine(&pen, 28, 4, 28, 11);
            g.DrawLine(&pen, 28, 4, 20, 12);
        } else if (id == L"ootPinnedGroups") {
            window(3, 6, 26, 20);
            g.DrawLine(&pen, 14, 15, 21, 15);
            g.DrawLine(&pen, 15, 19, 20, 19);
            g.DrawLine(&pen, 17.5f, 19.f, 17.5f, 24.f);
            g.DrawLine(&pen, 15, 15, 15, 19);
            g.DrawLine(&pen, 20, 15, 20, 19);
        } else {
            window(10, 10, 15, 16);
            g.DrawArc(&pen, 3, 3, 24, 24, 180, 110);
            g.DrawLine(&pen, 3, 9, 3, 15); g.DrawLine(&pen, 3, 15, 9, 15);
        }
        HBITMAP handle = nullptr;
        if (bitmap.GetHBITMAP(Gdiplus::Color(0, 0, 0, 0), &handle) == Gdiplus::Ok) {
            PICTDESC description{};
            description.cbSizeofstruct = sizeof(description);
            description.picType = PICTYPE_BITMAP;
            description.bmp.hbitmap = handle;
            hr = OleCreatePictureIndirect(&description, IID_IPictureDisp, TRUE, reinterpret_cast<void**>(result));
            if (FAILED(hr)) DeleteObject(handle);
        }
    }
    Gdiplus::GdiplusShutdown(token);
    return hr;
}
}
