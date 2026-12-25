#include "tabs.h"
#include "layout.h"
#include "window-layout.h"
#include "tab-color.h"
#include <windowsx.h>

namespace { constexpr UINT_PTR sidebarAnimationTimer=1; constexpr int sidebarEdgeDip=6; }

HRESULT Tabs::QueryInterface(REFIID i,void** p){
    if(!p)return E_POINTER;*p=nullptr;
    if(i==IID_IUnknown||i==IID_IDispatch)*p=static_cast<IDispatch*>(this);
    else if(i==IID_IOleObject)*p=static_cast<IOleObject*>(this);
    else if(i==IID_IOleWindow||i==IID_IOleInPlaceObject)*p=static_cast<IOleInPlaceObject*>(this);
    else if(i==IID_IOleInPlaceActiveObject)*p=static_cast<IOleInPlaceActiveObject*>(this);
    else if(i==IID_IOleControl)*p=static_cast<IOleControl*>(this);
    else if(i==IID_IViewObject||i==IID_IViewObject2)*p=static_cast<IViewObject2*>(this);
    else if(i==IID_IPersist||i==IID_IPersistStream||i==IID_IPersistStreamInit)*p=static_cast<IPersistStreamInit*>(this);
    else if(i==__uuidof(ITabBinding))*p=static_cast<ITabBinding*>(this);
    if(!*p)return E_NOINTERFACE;AddRef();return S_OK;
}
void Tabs::destroy(){
    session=nullptr;
    // Destruction can start at refcount zero. Detach window callbacks before
    // DestroyWindow dispatches WM_NCDESTROY; proc must not AddRef/Release an
    // already destructing control and delete it a second time.
    if(hwnd&&IsWindow(hwnd))SetWindowLongPtrW(hwnd,GWLP_USERDATA,0);
    if(oleHwnd&&IsWindow(oleHwnd))SetWindowLongPtrW(oleHwnd,GWLP_USERDATA,0);
    if(seamWindow&&IsWindow(seamWindow))SetWindowLongPtrW(seamWindow,GWLP_USERDATA,0);
    Unmount();if(oleHwnd&&IsWindow(oleHwnd))DestroyWindow(oleHwnd);oleHwnd=nullptr;tooltip=nullptr;
}
bool Tabs::Mount(HWND frame){
    if(!frame){compactFrame=nullptr;if(hwnd)ShowWindow(hwnd,SW_HIDE);if(seamWindow)ShowWindow(seamWindow,SW_HIDE);return true;}
    const bool side=session&&tablayout::sideDock(session->settings.position);
    if(!windowlayout::reserveFrame(frame,oleHwnd,hostWindow,frame==compactFrame,side))return false;
    RECT reserved{};if(!GetWindowRect(frame,&reserved)||reserved.right<=reserved.left||reserved.bottom<=reserved.top)return false;
    if(compactFrame==frame){layout();return true;}
    // Keep rendering independent of Office's replaceable OLE/pane containers.
    // The root child survives a pane rebuild; CTP continues to reserve space.
    if(!ensureDisplayWindow())return false;
    resetSidebarAnimation();
    compactFrame=frame;compactSide=side;sidebarFlyout=false;ShowWindow(oleHwnd,SW_HIDE);
    layout();ShowWindow(hwnd,session&&session->showTabs(hostWindow)?SW_SHOWNOACTIVATE:SW_HIDE);return true;
}
bool Tabs::ensureDisplayWindow(){
    if(!hwnd){
        auto context=SetThreadDpiAwarenessContext(GetWindowDpiAwarenessContext(hostWindow));
        hwnd=CreateWindowExW(0,L"openOfficetab.Tabs",i18n::text(session?session->language():0,L"文档标签"),WS_CHILD|WS_CLIPSIBLINGS|WS_CLIPCHILDREN|WS_TABSTOP,0,0,1,1,hostWindow,nullptr,module,this);
        if(context)SetThreadDpiAwarenessContext(context);
        if(!hwnd){log(L"chrome.displayCreate.failed",HRESULT_FROM_WIN32(GetLastError()));return false;}
        if(tooltip)DestroyWindow(tooltip);
        tooltip=CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,nullptr,WS_POPUP|TTS_ALWAYSTIP|TTS_NOPREFIX,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,hwnd,nullptr,module,nullptr);
        TOOLINFOW t{sizeof(t)};t.uFlags=TTF_IDISHWND|TTF_SUBCLASS;t.hwnd=hwnd;t.uId=(UINT_PTR)hwnd;t.lpszText=LPSTR_TEXTCALLBACKW;SendMessageW(tooltip,TTM_ADDTOOLW,0,(LPARAM)&t);SendMessageW(tooltip,TTM_SETMAXTIPWIDTH,0,700);
    }
    return true;
}
bool Tabs::MountSidebarOverlay(bool flyout,bool animate){
    if(!session||!hostWindow||!ensureDisplayWindow())return false;
    auto context=SetThreadDpiAwarenessContext(GetWindowDpiAwarenessContext(hostWindow));
    RECT area{};
    bool ready=windowlayout::sidebarWorkArea(hostWindow,sidebarTop,area);
    if(ready){
        const bool wasFlyout=sidebarFlyout&&(GetWindowLongPtrW(hwnd,GWL_STYLE)&WS_VISIBLE);
        compactFrame=nullptr;compactSide=true;sidebarFlyout=flyout;
        const int scale=dpi(hostWindow),margin=flyout?0:MulDiv(4,scale,96);
        const LONG size=MulDiv(tablayout::sidebarButtonSize,scale,96);
        const LONG width=std::min<LONG>(area.right-2*margin,flyout?MulDiv(session->currentSidebarWidth(),scale,96):size);
        const LONG height=std::min<LONG>(area.bottom-area.top-2*margin,flyout?area.bottom-area.top:size);
        ready=width>0&&height>0;
        if(ready){
            const LONG left=session->settings.position==0?margin:area.right-width-margin;
            RECT current{};GetWindowRect(hwnd,&current);MapWindowPoints(nullptr,hostWindow,(POINT*)&current,2);
            const RECT desired{left,area.top+margin,left+width,area.top+margin+height};
            if(!EqualRect(&current,&desired)||::GetWindow(hostWindow,GW_CHILD)!=hwnd)
                SetWindowPos(hwnd,HWND_TOP,left,desired.top,width,height,SWP_NOACTIVATE);
            layoutSidebarButton();
            if(flyout&&animate){
                if(!wasFlyout){sidebarClip=sidebarClipTarget=0;sidebarAnimationStart=0;}
                animateSidebar(1000);
            }else resetSidebarAnimation();
            ShowWindow(hwnd,SW_SHOWNOACTIVATE);
            InvalidateRect(hwnd,nullptr,FALSE);
        }
    }
    if(context)SetThreadDpiAwarenessContext(context);
    return ready;
}
bool Tabs::shadowTarget(int& top){
    if(!hwnd||!IsWindow(hwnd)||!IsWindowVisible(hwnd)||!session||session->settings.position!=1||!hostWindow||!IsWindow(hostWindow))return false;
    RECT bar{};if(!GetWindowRect(hwnd,&bar))return false;
    MapWindowPoints(nullptr,hostWindow,(POINT*)&bar,2);top=bar.top;return true;
}
void Tabs::HideSidebarOverlay(bool animate){
    if(!hwnd)return;
    if(animate&&sidebarFlyout&&(GetWindowLongPtrW(hwnd,GWL_STYLE)&WS_VISIBLE)){
        animateSidebar(0);
        return;
    }
    sidebarFlyout=false;
    ShowWindow(hwnd,SW_HIDE);
    resetSidebarAnimation();
}
void Tabs::resetSidebarAnimation(){
    if(!hwnd)return;
    KillTimer(hwnd,sidebarAnimationTimer);
    if(sidebarAnimationStart||sidebarClip!=1000)SetWindowRgn(hwnd,nullptr,TRUE);
    sidebarClip=sidebarClipStart=sidebarClipTarget=1000;sidebarAnimationStart=0;
}
void Tabs::animateSidebar(int target){
    if(target==sidebarClipTarget)return;
    BOOL enabled=TRUE;SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&enabled,0);
    sidebarClipStart=enabled?sidebarClip:target;
    sidebarClipTarget=target;
    sidebarAnimationStart=GetTickCount64();
    updateSidebarAnimation();
    if(sidebarAnimationStart&&!SetTimer(hwnd,sidebarAnimationTimer,15,nullptr)){
        sidebarClipStart=target;updateSidebarAnimation();
    }
}
void Tabs::updateSidebarAnimation(){
    if(!sidebarAnimationStart||!hwnd)return;
    const auto elapsed=GetTickCount64()-sidebarAnimationStart;
    const int duration=sidebarClipTarget?140:115;
    const double progress=std::min(1.0,static_cast<double>(elapsed)/duration);
    const double eased=1-(1-progress)*(1-progress);
    sidebarClip=sidebarClipStart+static_cast<int>((sidebarClipTarget-sidebarClipStart)*eased);
    if(progress>=1||sidebarClipStart==sidebarClipTarget){
        if(!sidebarClipTarget){ShowWindow(hwnd,SW_HIDE);sidebarFlyout=false;}
        resetSidebarAnimation();return;
    }
    RECT bounds{};
    GetClientRect(hwnd,&bounds);
    const int width=MulDiv(bounds.right,sidebarClip,1000);
    if(session&&session->settings.position==2)bounds.left=bounds.right-width;
    else bounds.right=width;
    HRGN clip=CreateRectRgnIndirect(&bounds);
    if(clip&&!SetWindowRgn(hwnd,clip,TRUE))DeleteObject(clip);
}
void Tabs::Unmount(){
    ribbonShadow.restore();
    if(windowlayout::reserveFrame(compactFrame,oleHwnd,hostWindow,true,compactSide))ShowWindow(compactFrame,SW_SHOWNOACTIVATE);
    compactFrame=nullptr;
    if(seamWindow&&IsWindow(seamWindow)){SetWindowLongPtrW(seamWindow,GWLP_USERDATA,0);DestroyWindow(seamWindow);}seamWindow=nullptr;
    if(tooltip)DestroyWindow(tooltip);tooltip=nullptr;if(hwnd&&IsWindow(hwnd))DestroyWindow(hwnd);hwnd=nullptr;sidebarButton=nullptr;
}
void Tabs::layout(){if(hwnd&&compactFrame&&IsWindow(compactFrame)&&!layingOut){
    if(!windowlayout::reserveFrame(compactFrame,oleHwnd,hostWindow,true,compactSide)){ribbonShadow.restore();if(seamWindow)ShowWindow(seamWindow,SW_HIDE);ShowWindow(hwnd,SW_HIDE);return;}
    layingOut=true;
    auto context=SetThreadDpiAwarenessContext(GetWindowDpiAwarenessContext(hostWindow));RECT r{},current{};GetWindowRect(compactFrame,&r);MapWindowPoints(nullptr,hostWindow,(POINT*)&r,2);GetWindowRect(hwnd,&current);MapWindowPoints(nullptr,hostWindow,(POINT*)&current,2);
    if(compactSide)sidebarTop=r.top;
    if(!EqualRect(&r,&current))SetWindowPos(hwnd,HWND_TOP,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOACTIVATE);
    else{ // the bar must stay above Office's dock; the ribbon shadow alone may sit above it
        HWND first=::GetWindow(hostWindow,GW_CHILD),top=first&&first==ribbonShadow.shadowWindow()?::GetWindow(first,GW_HWNDNEXT):first;
        if(top!=hwnd&&top!=seamWindow)SetWindowPos(hwnd,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
    }
    if(windowlayout::reserveFrame(compactFrame,oleHwnd,hostWindow,true,compactSide)&&(GetWindowLongPtrW(compactFrame,GWL_STYLE)&WS_VISIBLE))ShowWindow(compactFrame,SW_HIDE);
    layoutSidebarButton();
    layoutSeam();
    if(context)SetThreadDpiAwarenessContext(context);
    if(!ribbonShadow.target)ribbonShadow.target=[this](int& top){return shadowTarget(top);};
    ribbonShadow.apply(hostWindow,hwnd);
    layingOut=false;
}}
void Tabs::layoutSidebarButton(){
    if(!compactSide||!session)return;
    const auto label=i18n::text(session->language(),session->sidebarCollapsed?L"展开侧边标签栏":L"收起侧边标签栏");
    if(!sidebarButton){
        sidebarButton=CreateWindowExW(0,L"BUTTON",label,WS_CHILD|WS_TABSTOP|BS_OWNERDRAW,0,0,0,0,hwnd,nullptr,module,nullptr);
        if(sidebarButton)SetWindowSubclass(sidebarButton,sidebarButtonProc,1,reinterpret_cast<DWORD_PTR>(this));
    }
    if(!sidebarButton)return;
    wchar_t current[128]{};
    GetWindowTextW(sidebarButton,current,_countof(current));
    if(wcscmp(current,label))SetWindowTextW(sidebarButton,label);
    RECT bounds{};
    GetClientRect(hwnd,&bounds);
    const bool buttonOnly=session->sidebarCollapsed&&!sidebarFlyout;
    const int scale=dpi(hwnd),edge=buttonOnly?0:MulDiv(4,scale,96),size=MulDiv(tablayout::sidebarButtonSize,scale,96);
    const int buttonWidth=std::max(0,std::min<int>(size,bounds.right-2*edge));
    const int left=buttonOnly?(bounds.right-buttonWidth)/2
        :session->settings.position==0?edge:bounds.right-edge-buttonWidth;
    SetWindowPos(sidebarButton,nullptr,left,edge,buttonWidth,size,SWP_NOZORDER|SWP_NOACTIVATE|SWP_SHOWWINDOW);
}
LRESULT CALLBACK Tabs::sidebarButtonProc(HWND button,UINT message,WPARAM key,LPARAM value,UINT_PTR id,DWORD_PTR data){
    const auto self=reinterpret_cast<Tabs*>(data);
    if(message==WM_NCDESTROY){
        RemoveWindowSubclass(button,sidebarButtonProc,id);
        if(self->sidebarButton==button)self->sidebarButton=nullptr;
    }else if(message==WM_LBUTTONDOWN||message==WM_LBUTTONDBLCLK){
        if(self->session&&self->session->excelEditing())return 0;
        // The compact arrow can stay under the pointer when the pane closes.
        return DefSubclassProc(button,WM_LBUTTONDOWN,key,value);
    }else if(message==WM_KEYDOWN&&key==VK_TAB){
        SetFocus(self->hwnd);
        return 0;
    }
    return DefSubclassProc(button,message,key,value);
}
void Tabs::drawSidebarButton(const DRAWITEMSTRUCT& item)const{
    if(!session)return;
    HIGHCONTRASTW contrast{sizeof(contrast)};
    const bool system=SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(contrast),&contrast,0)&&(contrast.dwFlags&HCF_HIGHCONTRASTON);
    const bool dark=session->darkMode(),buttonPressed=(item.itemState&ODS_SELECTED)!=0;
    const auto background=system?GetSysColor(COLOR_BTNFACE):buttonPressed?(dark?RGB(75,75,75):RGB(210,210,210)):session->barBackground(hostWindow);
    const auto foreground=system?GetSysColor(COLOR_BTNTEXT):tabcolor::foreground(background);
    HBRUSH brush=CreateSolidBrush(background);
    FillRect(item.hDC,&item.rcItem,brush);
    DeleteObject(brush);
    const int scale=dpi(hwnd),half=std::max(1,MulDiv(4,scale,96));
    const int x=(item.rcItem.left+item.rcItem.right)/2,y=(item.rcItem.top+item.rcItem.bottom)/2;
    const int direction=((session->settings.position==0)!=session->sidebarCollapsed)?-1:1;
    HPEN pen=CreatePen(PS_SOLID,std::max(1,MulDiv(2,scale,96)),foreground);
    const auto old=SelectObject(item.hDC,pen);
    MoveToEx(item.hDC,x-direction*half/2,y-half,nullptr);
    LineTo(item.hDC,x+direction*half/2,y);
    LineTo(item.hDC,x-direction*half/2,y+half);
    SelectObject(item.hDC,old);
    DeleteObject(pen);
    if((item.itemState&ODS_FOCUS)&&!(item.itemState&ODS_NOFOCUSRECT))DrawFocusRect(item.hDC,&item.rcItem);
}
void Tabs::layoutSeam(){
    RECT r{};HIGHCONTRASTW contrast{sizeof(contrast)};SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(contrast),&contrast,0);
    bool show=session&&session->settings.barStyle==1&&session->settings.position==1&&session->showTabs(hostWindow)&&!(contrast.dwFlags&HCF_HIGHCONTRASTON)&&windowlayout::seamRect(compactFrame,oleHwnd,hostWindow,r);
    if(!show){if(seamWindow)ShowWindow(seamWindow,SW_HIDE);return;}
    if(!seamWindow){WNDCLASSEXW c{sizeof(c)};c.hInstance=module;c.lpszClassName=L"openOfficetab.Seam";c.lpfnWndProc=seamProc;RegisterClassExW(&c);
        seamWindow=CreateWindowExW(WS_EX_TRANSPARENT|WS_EX_NOACTIVATE,c.lpszClassName,L"",WS_CHILD|WS_CLIPSIBLINGS,r.left,r.top,r.right-r.left,r.bottom-r.top,hostWindow,nullptr,module,this);}
    if(seamWindow){RECT current{};GetWindowRect(seamWindow,&current);MapWindowPoints(nullptr,hostWindow,(POINT*)&current,2);
        if(!EqualRect(&r,&current))SetWindowPos(seamWindow,HWND_TOP,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOACTIVATE);
        else{HWND first=::GetWindow(hostWindow,GW_CHILD);if(first!=seamWindow&&!(first==hwnd&&::GetWindow(hwnd,GW_HWNDNEXT)==seamWindow))SetWindowPos(seamWindow,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);}
        ShowWindow(seamWindow,SW_SHOWNOACTIVATE);InvalidateRect(seamWindow,nullptr,FALSE);}
}
LRESULT CALLBACK Tabs::seamProc(HWND w,UINT message,WPARAM wp,LPARAM lp){
    auto self=(Tabs*)GetWindowLongPtrW(w,GWLP_USERDATA);if(message==WM_NCCREATE){self=(Tabs*)((CREATESTRUCTW*)lp)->lpCreateParams;SetWindowLongPtrW(w,GWLP_USERDATA,(LONG_PTR)self);}
    if(message==WM_NCHITTEST)return HTTRANSPARENT;if(message==WM_MOUSEACTIVATE)return MA_NOACTIVATE;if(message==WM_ERASEBKGND)return 1;
    if(message==WM_PAINT){PAINTSTRUCT ps;HDC dc=BeginPaint(w,&ps);RECT rect{};GetClientRect(w,&rect);COLORREF background=self&&self->session?self->session->surroundColor(self->hostWindow):tabcolor::surround(false);HBRUSH brush=CreateSolidBrush(background);FillRect(dc,&rect,brush);DeleteObject(brush);EndPaint(w,&ps);return 0;}
    if(message==WM_NCDESTROY){if(self&&self->seamWindow==w)self->seamWindow=nullptr;SetWindowLongPtrW(w,GWLP_USERDATA,0);}
    return DefWindowProcW(w,message,wp,lp);
}
HRESULT Tabs::activate(HWND parent,LPCRECT supplied,bool focus){
    if(!site)return E_FAIL;
    if(!inPlace)inPlace=site.as<IOleInPlaceSite>();
    if(!inPlace)return E_NOINTERFACE;
    RECT pos=supplied?*supplied:RECT{0,0,700,40},clip=pos;
    if(!activated){HRESULT hr=inPlace->CanInPlaceActivate();if(FAILED(hr))return hr;inPlace->OnInPlaceActivate();activated=true;}
    Ptr<IOleInPlaceFrame> frame;Ptr<IOleInPlaceUIWindow> doc;
    OLEINPLACEFRAMEINFO fi{sizeof(fi)};
    inPlace->GetWindowContext(frame.out(),doc.out(),&pos,&clip,&fi);
    if(!parent)inPlace->GetWindow(&parent);
    if(!oleHwnd){
        WNDCLASSEXW c{sizeof(c)};c.lpfnWndProc=proc;c.hInstance=module;c.hCursor=LoadCursorW(nullptr,IDC_ARROW);c.lpszClassName=L"openOfficetab.Tabs";c.style=CS_DBLCLKS;RegisterClassExW(&c);
        oleHwnd=CreateWindowExW(0,c.lpszClassName,i18n::text(session?session->language():0,L"文档标签"),WS_CHILD|WS_VISIBLE|WS_CLIPSIBLINGS|WS_TABSTOP,pos.left,pos.top,pos.right-pos.left,pos.bottom-pos.top,parent,nullptr,module,this);
        if(!oleHwnd)return HRESULT_FROM_WIN32(GetLastError());
    }else{if(!compactFrame)SetParent(oleHwnd,parent);SetObjectRects(&pos,&clip);if(!hwnd)ShowWindow(oleHwnd,SW_SHOW);}
    site->ShowObject();
    // The OLE window only reserves space. Requesting UI activation asks Office
    // to remove its document menus/tools, although this control has none to
    // replace them with. Keyboard focus belongs to our separate native child.
    // Office may deliver UIACTIVATE to an inactive pane after native layout
    // has settled. SetFocus on that child also activates its SDI document,
    // silently undoing the user's selection. An OLE callback is not a request
    // to switch documents or interrupt a native move/formula input session.
    if(focus&&hwnd){
        HWND root=GetAncestor(hwnd,GA_ROOT);
        if(root&&GetAncestor(GetActiveWindow(),GA_ROOT)==root&&GetAncestor(GetForegroundWindow(),GA_ROOT)==root&&
            IsWindowVisible(hwnd)&&IsWindowEnabled(hwnd)&&(!session||(!session->windowFrameBusy()&&!session->excelEditing())))SetFocus(hwnd);
    }
    // Office may activate the OLE window after Visible/Add has returned. Do not
    // leave the first layout waiting for the 750 ms recovery timer.
    if(session)session->defer();
    return S_OK;
}
HRESULT Tabs::DoVerb(LONG v,LPMSG,IOleClientSite* s,LONG,HWND p,LPCRECT r){
    if(s)SetClientSite(s);
    if(v==OLEIVERB_HIDE){if(oleHwnd)ShowWindow(oleHwnd,SW_HIDE);UIDeactivate();return S_OK;}
    if(v==OLEIVERB_SHOW||v==OLEIVERB_INPLACEACTIVATE||v==OLEIVERB_PRIMARY||v==OLEIVERB_UIACTIVATE)return activate(p,r,v==OLEIVERB_UIACTIVATE);
    return OLEOBJ_E_NOVERBS;
}
HRESULT Tabs::InPlaceDeactivate(){UIDeactivate();if(oleHwnd)ShowWindow(oleHwnd,SW_HIDE);if(activated&&inPlace)inPlace->OnInPlaceDeactivate();activated=false;inPlace.reset();return S_OK;}
HRESULT Tabs::TranslateAccelerator(LPMSG m){
    if(!m||!session||m->message!=WM_KEYDOWN)return S_FALSE;
    const bool side=tablayout::sideDock(session->settings.position);
    if(side&&m->wParam==VK_TAB&&sidebarButton&&IsWindowVisible(sidebarButton)){SetFocus(sidebarButton);return S_OK;}
    const WPARAM nextKey=side?VK_DOWN:VK_RIGHT,previousKey=side?VK_UP:VK_LEFT;
    const bool next=m->wParam==nextKey;
    if(next||m->wParam==previousKey){auto v=session->tabViews(hostWindow);if(v.empty())return S_FALSE;size_t idx=0;for(size_t i=0;i<v.size();i++)if(v[i]->id==session->displayedTabId(hostWindow))idx=i;idx=next?(idx+1)%v.size():(idx+v.size()-1)%v.size();session->activate(v[idx]->id,hostWindow);return S_OK;}
    if(m->wParam==VK_DELETE){session->close(session->displayedTabId(hostWindow));return S_OK;}
    if(m->wParam==VK_ESCAPE){finishResize(true);pressed=0;dragging=false;if(GetCapture()==hwnd)ReleaseCapture();auto v=session->find(session->activeId);if(v)SetFocus(v->hwnd);return S_OK;}
    return S_FALSE;
}
unsigned long long Tabs::at(POINT p)const{for(auto& x:hit)if(PtInRect(&x.second,p))return x.first;return 0;}
std::wstring Tabs::hintAt(POINT p)const{
    if(session&&session->tabSearchWindow())return {};
    if(sidebarEdgeAt(p))return i18n::text(session->language(),L"拖动调整侧栏宽度");
    auto view=session?session->find(at(p)):nullptr;if(view)return view->path.empty()?view->title:view->path;
    int language=session?session->language():0;
    if(PtInRect(&listRect,p))return i18n::text(language,session&&!session->settings.wrapTabs&&hasOverflow?L"文档列表\n在标签栏滚动鼠标滚轮，可查看其他文档标签。":L"文档列表");
    return i18n::text(language,L"openOfficeTab · + 新建 · ▾ 文档列表 · ⋯ 设置\n拖动排序，中键关闭，右键更多操作");
}
static bool showsClose(const RECT& r,int scale){return r.right-r.left>=MulDiv(tablayout::closeMinWidth,scale,96);}
bool Tabs::closeAt(POINT p)const{
    int scale=dpi(hwnd);for(auto& x:hit)if(PtInRect(&x.second,p))return showsClose(x.second,scale)&&p.x>=x.second.right-MulDiv(32,scale,96);return false;
}
unsigned long long Tabs::edgeAt(POINT p)const{
    if(session&&tablayout::sideDock(session->settings.position))return 0;
    int grip=std::max(3,MulDiv(4,dpi(hwnd),96));
    for(auto& x:hit){RECT r{x.second.right-grip,x.second.top,x.second.right+grip,x.second.bottom};if(PtInRect(&r,p))return x.first;}
    return 0;
}
bool Tabs::sidebarEdgeAt(POINT p)const{
    if(!hwnd||!session||!tablayout::sideDock(session->settings.position)||
       (session->sidebarCollapsed&&!sidebarFlyout)||sidebarAnimationStart)return false;
    RECT bounds{};
    GetClientRect(hwnd,&bounds);
    const int grip=MulDiv(sidebarEdgeDip,dpi(hwnd),96);
    return PtInRect(&bounds,p)&&(session->settings.position==0?p.x>=bounds.right-grip:p.x<bounds.left+grip);
}
void Tabs::finishResize(bool cancel){
    auto id=resizing;resizing=0;
    const bool sidebar=resizingSidebar;resizingSidebar=false;
    if(sidebar&&session){
        const int previewWidth=session->sidebarResizeWidth;
        session->sidebarResizeWidth=0;
        if(!cancel&&previewWidth&&previewWidth!=session->settings.sidebarWidth){
            session->settings.sidebarWidth=previewWidth;
            session->settings.save();
        }
        session->requestSidebarLayout();
    }
    if(cancel&&session){auto v=session->find(id);if(v){if(v->mixedGroup&&session->mixed)session->mixed->setWidth(*session,id,resizeOriginalWidth);else v->manualTabWidth=resizeOriginalWidth;session->redraw();}}
    if(id&&!cancel&&session){auto view=session->find(id);if(view)session->persistView(*view);}
    if((id||sidebar)&&hwnd&&GetCapture()==hwnd)ReleaseCapture();
    if((id||sidebar)&&hwnd&&GetFocus()==hwnd&&IsWindow(resizePreviousFocus))SetFocus(resizePreviousFocus);
    if(id||sidebar)resizePreviousFocus=nullptr;
}
static void fill(HDC d,RECT r,COLORREF c){HBRUSH b=CreateSolidBrush(c);FillRect(d,&r,b);DeleteObject(b);}
static COLORREF underlineColor(Host host,bool dark){
    switch(host){
        case Host::Excel:return dark?RGB(96,189,130):RGB(15,112,59);
        case Host::PowerPoint:return dark?RGB(225,150,109):RGB(177,55,25);
        default:return dark?RGB(130,171,241):RGB(22,81,170);
    }
}
static void drawUnderline(HDC dc,RECT tab,int inset,int scale,bool top,COLORREF color){
    int left=tab.left+inset,right=tab.right-inset;
    if(right<=left)return;
    int thickness=MulDiv(2,scale,96),edge=MulDiv(1,scale,96);
    int y=top?tab.top+edge:tab.bottom-edge-thickness;
    HBRUSH brush=CreateSolidBrush(color);
    if(!brush)return;
    auto previousBrush=SelectObject(dc,brush);
    auto previousPen=SelectObject(dc,GetStockObject(NULL_PEN));
    // GDI's penless RoundRect omits the final row and column.
    RoundRect(dc,left,y,right+1,y+thickness+1,thickness,thickness);
    SelectObject(dc,previousPen);
    SelectObject(dc,previousBrush);
    DeleteObject(brush);
}
static void text(HDC d,std::wstring s,RECT r,COLORREF c,UINT flags=DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX){SetTextColor(d,c);DrawTextW(d,s.c_str(),(int)s.size(),&r,flags);}
static Gdiplus::Color color(COLORREF c){return Gdiplus::Color(255,GetRValue(c),GetGValue(c),GetBValue(c));}
static void rounded(HDC d,RECT r,int diameter,COLORREF bg,COLORREF border,bool outline=false){
    using namespace Gdiplus;
    if(r.right<=r.left||r.bottom<=r.top)return;
    Graphics g(d);g.SetSmoothingMode(SmoothingModeAntiAlias);GraphicsPath path;
    REAL x=(REAL)r.left+.5f,y=(REAL)r.top+.5f,w=(REAL)(r.right-r.left)-1.f,h=(REAL)(r.bottom-r.top)-1.f,a=(REAL)std::min<LONG>(diameter,std::min(r.right-r.left-1,r.bottom-r.top-1));
    if(a<=0){fill(d,r,bg);return;}
    path.AddArc(x,y,a,a,180,90);path.AddArc(x+w-a,y,a,a,270,90);path.AddArc(x+w-a,y+h-a,a,a,0,90);path.AddArc(x,y+h-a,a,a,90,90);path.CloseFigure();
    SolidBrush brush(color(bg));g.FillPath(&brush,&path);if(outline){Pen pen(color(border),1.f);g.DrawPath(&pen,&path);}
}
static void openTab(HDC d,RECT r,int radius,COLORREF bg,COLORREF border,bool towardTop){
    using namespace Gdiplus;
    Graphics g(d);g.SetSmoothingMode(SmoothingModeAntiAlias);
    if(towardTop){g.TranslateTransform(0.f,(REAL)(r.top+r.bottom));g.ScaleTransform(1.f,-1.f);}
    REAL x=(REAL)r.left+.5f,y=(REAL)r.top+.5f,w=(REAL)(r.right-r.left)-1.f,h=(REAL)(r.bottom-r.top),a=(REAL)std::max(1,std::min(radius,(int)(r.bottom-r.top)/2));
    GraphicsPath path;
    path.AddBezier(x-a,y+h,x,y+h,x,y+h,x,y+h-a);
    path.AddLine(x,y+h-a,x,y+a);path.AddArc(x,y,a*2,a*2,180,90);
    path.AddLine(x+a,y,x+w-a,y);path.AddArc(x+w-a*2,y,a*2,a*2,270,90);
    path.AddLine(x+w,y+a,x+w,y+h-a);path.AddBezier(x+w,y+h-a,x+w,y+h,x+w,y+h,x+w+a,y+h);
    SolidBrush brush(color(bg));g.FillPath(&brush,&path);
    // Fill closes the outline; DrawPath intentionally leaves the content edge open.
    Pen pen(color(border),1.f);g.DrawPath(&pen,&path);
}
static HFONT tabFont(int scale,bool bold=false){LOGFONTW lf{};lf.lfHeight=-MulDiv(12,scale,96);lf.lfWeight=bold?FW_BOLD:FW_NORMAL;wcscpy_s(lf.lfFaceName,L"Microsoft YaHei UI");return CreateFontIndirectW(&lf);}
static std::vector<int> preferredWidths(const Session& session,HWND root,HDC dc,int scale,int available){
    auto views=session.tabViews(root);std::vector<int> widths;
    for(auto& view:views){SIZE size{};GetTextExtentPoint32W(dc,view->title.c_str(),(int)view->title.size(),&size);
        int preferred=view->manualTabWidth?view->manualTabWidth:tablayout::preferred(session.settings.tabWidth,session.settings.widthMode==2?0:session.settings.widthMode,MulDiv(size.cx,96,scale),MulDiv(available,96,scale),(int)views.size());
        widths.push_back(MulDiv(preferred,scale,96));}
    return widths;
}
int Session::tabRows(HWND root,int width)const{
    if(!settings.wrapTabs||width<=0)return 1;
    int scale=dpi(root),inset=darkMode()&&settings.barStyle==1?0:MulDiv(8,scale,96);
    int available=std::max(0,width-2*inset-2*MulDiv(8,scale,96)-3*MulDiv(30,scale,96));
    HDC dc=GetDC(nullptr);HFONT font=tabFont(scale,settings.boldActiveTab);auto old=SelectObject(dc,font);
    auto widths=preferredWidths(*this,root,dc,scale,available);SelectObject(dc,old);DeleteObject(font);ReleaseDC(nullptr,dc);
    std::vector<bool> manual;for(auto& view:tabViews(root))manual.push_back(view->manualTabWidth!=0);
    bool shrink=settings.widthMode==2;return tablayout::rowCount(widths,available,MulDiv(shrink?tablayout::compactMinWidth:tablayout::minWidth,scale,96),shrink,true,manual,settings.maxTabRows,3*MulDiv(30,scale,96));
}
void Tabs::paint(HDC target,RECT rc){
    if(hwnd&&compactFrame&&!layingOut)layoutSeam();
    if(seamWindow)InvalidateRect(seamWindow,nullptr,FALSE);
    int width=rc.right-rc.left,height=rc.bottom-rc.top;if(width<=0||height<=0)return;
    HDC d=CreateCompatibleDC(target);HBITMAP bmp=CreateCompatibleBitmap(target,width,height);auto oldBmp=SelectObject(d,bmp);
    bool dark=session&&session->darkMode();bool contrast=false;HIGHCONTRASTW hc{sizeof(hc)};if(SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(hc),&hc,0))contrast=(hc.dwFlags&HCF_HIGHCONTRASTON)!=0;
    bool blended=session&&session->settings.barStyle==1,towardTop=session&&session->settings.position==3;
    const bool side=session&&tablayout::sideDock(session->settings.position);
    bool grayPanel=session&&!blended&&session->settings.grayPanel;
    COLORREF bg=session?session->barBackground(hostWindow):RGB(255,255,255);
    COLORREF fg=dark?RGB(235,235,235):RGB(50,50,50),selected=blended?(dark?RGB(50,50,50):RGB(255,255,255)):(dark?RGB(58,58,58):RGB(237,237,237)),accent=dark?RGB(112,166,242):RGB(35,91,180);
    if(grayPanel)selected=dark?RGB(82,82,82):RGB(255,255,255);
    COLORREF border=dark?RGB(80,80,80):RGB(213,213,213);
    if(session&&session->host==Host::Excel)accent=dark?RGB(91,190,137):RGB(16,124,65);
    if(session&&session->host==Host::PowerPoint)accent=dark?RGB(240,141,107):RGB(196,59,28);
    if(!dark)fg=tabcolor::foreground(bg);
    COLORREF underline=underlineColor(session?session->host:Host::Word,dark);
    if(contrast){bg=GetSysColor(COLOR_WINDOW);fg=GetSysColor(COLOR_WINDOWTEXT);selected=GetSysColor(COLOR_HIGHLIGHT);underline=accent=GetSysColor(COLOR_HIGHLIGHTTEXT);border=fg;}
    int scale=dpi(hwnd),pad=MulDiv(8,scale,96),button=MulDiv(30,scale,96),tabH=height;
    RECT local{0,0,width,height};fill(d,local,contrast?bg:(session?session->surroundColor(hostWindow):tabcolor::surround(dark)));SetBkMode(d,TRANSPARENT);
    if(side&&session->sidebarCollapsed&&!sidebarFlyout){
        hit.clear();hasOverflow=false;addRect={};listRect={};settingsRect={};lastSelected=0;
        BitBlt(target,rc.left,rc.top,width,height,d,0,0,SRCCOPY);
        SelectObject(d,oldBmp);DeleteObject(bmp);DeleteDC(d);
        return;
    }
    int panelInset=dark&&blended?0:MulDiv(side?4:8,scale,96),panelRadius=dark&&blended?0:MulDiv(16,scale,96);
    int outerY=dark&&blended?0:MulDiv(1,scale,96);RECT panel{panelInset,outerY,width-panelInset,height-outerY};
    if(side&&!contrast){
        const bool atLeft=session->settings.position==0;
        const int shadowWidth=std::min(width/4,MulDiv(sidebarEdgeDip,scale,96));
        if(atLeft)panel.right=width-shadowWidth;
        else panel.left=shadowWidth;
        if(shadowWidth>0){
            using namespace Gdiplus;
            const Rect shade(atLeft?width-shadowWidth:0,0,shadowWidth,height);
            const Color edge(dark?80:48,0,0,0),clear(0,0,0,0);
            LinearGradientBrush gradient(shade,atLeft?edge:clear,atLeft?clear:edge,LinearGradientModeHorizontal);
            Graphics graphics(d);
            graphics.FillRectangle(&gradient,shade);
        }
    }
    if(!blended&&!grayPanel){
        RECT shadow=panel;shadow.top+=MulDiv(1,scale,96);shadow.bottom+=MulDiv(1,scale,96);
        rounded(d,shadow,panelRadius,dark?RGB(24,24,24):RGB(218,216,214),bg);
        rounded(d,panel,panelRadius,bg,bg);
    }else rounded(d,panel,panelRadius,bg,bg);
    // Keep the separator continuous across the strip and clip only the tab feet.
    if(blended&&!side){
        tabH=panel.bottom;
        RECT baseline{0,towardTop?panel.top:panel.bottom-1,width,towardTop?panel.top+1:panel.bottom};
        fill(d,baseline,border);
    }
    // Both styles share Office's 8 DIP side insets and rounded outer card.
    // Clip open-tab feet to that card so they cannot flatten its corners.
    int savedClip=SaveDC(d);
    if(!contrast&&panelRadius){HRGN clip=CreateRoundRectRgn(panel.left,panel.top,panel.right+1,panel.bottom+1,panelRadius,panelRadius);ExtSelectClipRgn(d,clip,RGN_AND);DeleteObject(clip);}
    HFONT font=tabFont(scale);auto oldFont=SelectObject(d,font);
    HFONT boldFont=session&&session->settings.boldActiveTab?tabFont(scale,true):nullptr;
    int rows=1,rowH=tabH;
    hit.clear();hasOverflow=false;int nextButton=panelInset+pad;
    int contentLeft=panelInset+pad,contentRight=std::max<int>(contentLeft,panel.right-pad-(side?0:3*button));
    int available=contentRight-contentLeft;
    const int contentTop=side?MulDiv(tablayout::rowHeight,scale,96)+pad:0;
    if(session){
        auto views=session->tabViews(hostWindow);auto selectedId=session->displayedTabId(hostWindow);
        int paintedActive=0,paintedHover=0;
        bool shrink=session->settings.widthMode==2;
        std::vector<tablayout::Slot> slots;
        if(side){
            rowH=std::max(1,MulDiv(tablayout::sidebarRowHeight,scale,96));
            const int footerHeight=MulDiv(tablayout::rowHeight,scale,96);
            const int capacity=std::max(0,(height-contentTop-footerHeight)/rowH);
            const int count=(int)views.size();
            hasOverflow=count>capacity;
            offset=std::clamp(offset,0,std::max(0,count-capacity));
            if(lastSelected!=selectedId){
                lastSelected=selectedId;
                for(int i=0;i<count;i++)if(views[i]->id==selectedId){
                    if(i<offset)offset=i;
                    else if(capacity&&i>=offset+capacity)offset=i-capacity+1;
                    break;
                }
            }
            for(int row=0;row<capacity&&offset+row<count;row++)slots.push_back({available,row});
        }else{
            // Reserve enough space for the bold title before selection, keeping tab widths stable.
            if(boldFont)SelectObject(d,boldFont);
            auto widths=preferredWidths(*session,hostWindow,d,scale,available);
            if(boldFont)SelectObject(d,font);
            std::vector<bool> manual;for(auto& view:views)manual.push_back(view->manualTabWidth!=0);
            int minimum=MulDiv(shrink?tablayout::compactMinWidth:tablayout::minWidth,scale,96);
            int wantedRows=tablayout::rowCount(widths,available,minimum,shrink,session->settings.wrapTabs,manual,session->settings.maxTabRows,3*button);
            rows=std::min(wantedRows,std::max(1,height/MulDiv(tablayout::rowHeight,scale,96)));rowH=height/rows;
            auto all=tablayout::arrange(widths,available,minimum,shrink,rows,0,3*button,manual);hasOverflow=all.size()<views.size();if(!hasOverflow)offset=0;
            offset=std::clamp(offset,0,std::max(0,(int)views.size()-1));
            if(lastSelected!=selectedId){lastSelected=selectedId;for(int i=0;i<(int)views.size();i++)if(views[i]->id==selectedId){if(i<offset)offset=i;while(offset<i&&offset+(int)tablayout::arrange(widths,available,minimum,shrink,rows,offset,3*button,manual).size()<=i)offset++;break;}}
            slots=tablayout::arrange(widths,available,minimum,shrink,rows,offset,3*button,manual);
            for(int row=1;row<rows;row++){RECT divider{panel.left,row*rowH,panel.right,row*rowH+1};fill(d,divider,border);}
        }
        int x=contentLeft,previousRow=0;
        for(int slot=0;slot<(int)slots.size();slot++){
            auto placement=slots[slot];if(placement.row!=previousRow){x=contentLeft;previousRow=placement.row;}
            int tabW=placement.width,rowTop=placement.row*rowH+contentTop;
            int rowBottom=!side&&placement.row==rows-1?tabH:rowTop+rowH;
            int rowRight=contentRight+(!side&&placement.row<rows-1?3*button:0);
            auto& v=views[offset+slot];RECT r{x,rowTop+MulDiv(3,scale,96),side?rowRight:std::min(rowRight,x+tabW-MulDiv(3,scale,96)),rowBottom-MulDiv(3,scale,96)};
            bool active=v->id==selectedId;
            if(active)++paintedActive;else if(v->id==hover)++paintedHover;
            if(blended&&active&&!side){if(towardTop)r.top=std::max<int>(panel.top,rowTop);else r.bottom=rowBottom;}
            COLORREF hoverColor=grayPanel?(dark?RGB(73,73,73):RGB(246,246,246)):(dark?RGB(49,49,49):RGB(238,238,238));
            COLORREF tabColor=active?selected:(v->id==hover&&!contrast?hoverColor:bg);
            if(blended&&active&&!side)openTab(d,r,MulDiv(8,scale,96),tabColor,border,towardTop);
            else rounded(d,r,MulDiv(16,scale,96),tabColor,border,active);
            bool emphasizeHover=session->settings.accentHover&&!contrast&&!dragging&&!resizing&&v->id==hover;
            if((active||emphasizeHover)&&session->settings.accentPosition!=2){
                int inset=active&&emphasizeHover?MulDiv(5,scale,96):pad;
                COLORREF line=active?underline:(dark?RGB(102,102,102):RGB(209,209,209));
                drawUnderline(d,r,inset,scale,session->settings.accentPosition==1,line);
            }
            bool showClose=showsClose(r,scale),iconOnly=v->mixedGroup&&r.right-r.left<MulDiv(56,scale,96);
            RECT label{r.left+pad,r.top,r.right-(showClose?button:pad),r.bottom-MulDiv(2,scale,96)};std::wstring title=std::wstring(v->locked?L"● ":L"")+(v->saved?L"":L"* ")+v->title;
            if(v->mixedGroup){int box=MulDiv(22,scale,96),edge=MulDiv(16,scale,96),cy=(label.top+label.bottom)/2,left=iconOnly?(r.left+r.right-box)/2:label.left;RECT app{left,cy-box/2,left+box,cy-box/2+box};
                COLORREF brand=v->tabHost==0?RGB(24,90,189):v->tabHost==1?RGB(16,124,65):RGB(196,62,28);
                rounded(d,app,MulDiv(6,scale,96),contrast?bg:dark?RGB(56,56,56):RGB(232,236,241),contrast?fg:tabColor,false);
                HICON image=session->mixed?session->mixed->icon((unsigned)v->tabHost):nullptr;
                if(image)DrawIconEx(d,app.left+(box-edge)/2,app.top+(box-edge)/2,image,edge,edge,0,nullptr,DI_NORMAL);
                else text(d,v->tabHost==0?L"W":v->tabHost==1?L"X":L"P",app,contrast?fg:brand,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
                label.left=app.right+MulDiv(6,scale,96);}
            COLORREF tabForeground=contrast?(active?GetSysColor(COLOR_HIGHLIGHTTEXT):fg):tabcolor::foreground(tabColor);
            if(!iconOnly){
                if(active&&boldFont)SelectObject(d,boldFont);
                text(d,title,label,tabForeground,DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX|((showClose||side)?DT_END_ELLIPSIS:0));
                if(active&&boldFont)SelectObject(d,font);
            }
            else if(v->locked||!v->saved){RECT mark{r.right-pad,r.top,r.right,r.top+MulDiv(12,scale,96)};text(d,v->locked?L"●":L"*",mark,tabForeground,DT_CENTER|DT_SINGLELINE|DT_NOPREFIX);}
            if(showClose){RECT closer{r.right-button,r.top,r.right-MulDiv(4,scale,96),r.bottom};text(d,v->locked?L"●":L"×",closer,tabForeground,DT_CENTER|DT_VCENTER|DT_SINGLELINE);}
            POINT cursor{};GetCursorPos(&cursor);ScreenToClient(hwnd,&cursor);
            if(!side&&(v->id==resizing||(cursor.x>=r.right-MulDiv(4,scale,96)&&cursor.x<=r.right+MulDiv(4,scale,96)&&cursor.y>=r.top&&cursor.y<r.bottom))){RECT grip{r.right-std::max(1,MulDiv(1,scale,96)),r.top+pad,r.right+std::max(1,MulDiv(1,scale,96)),r.bottom-pad};fill(d,grip,accent);}
            hit.push_back({v->id,r});x=std::min(rowRight,x+tabW);
        }
        auto grouped=session->activeTabId(hostWindow);
        bool selectionChanged=diagnosticSelected!=selectedId||diagnosticGroup!=grouped||diagnosticHover!=hover;
        if((selectionChanged||session->windowFrameBusy()||paintedActive>1)&&paintDiagnosticGate.take(GetTickCount64(),250)){
            diagnostic::Scope cause(diagnostic::Paint);
            logEvent(L"tabs.paint.sample",{{"hwnd",diagnostic::window(hostWindow)},{"barHwnd",diagnostic::window(hwnd)},{"selectedId",(long long)selectedId},{"groupSelectedId",(long long)grouped},{"hoverId",(long long)hover},{"activePainted",paintedActive},{"hoverPainted",paintedHover},{"foregroundHwnd",diagnostic::window(GetForegroundWindow())},{"viewCount",(long long)views.size()},{"dpi",scale},{"width",width},{"height",rc.bottom-rc.top},{"suppressed",paintDiagnosticGate.drain()}});
            diagnosticSelected=selectedId;diagnosticGroup=grouped;diagnosticHover=hover;
            if(paintedActive>1||(diagnostic::window(GetForegroundWindow())==diagnostic::window(hostWindow)&&selectedId!=grouped))session->diagnosticSnapshot(3);
        }
        nextButton=x;
    }
    if(side){button=std::min(button,available/3);nextButton=contentLeft+(available-3*button)/2;}
    else nextButton=std::min(nextButton,std::max(0,width-3*button));
    int buttonHeight=side?MulDiv(tablayout::rowHeight,scale,96):rowH;
    int buttonTop=side?std::max(0,height-buttonHeight):(rows-1)*rowH;
    int buttonBottom=buttonTop+buttonHeight-MulDiv(2,scale,96);
    addRect={nextButton,buttonTop,nextButton+button,buttonBottom};listRect={nextButton+button,buttonTop,nextButton+2*button,buttonBottom};settingsRect={nextButton+2*button,buttonTop,nextButton+3*button,buttonBottom};
    auto icon=[&](RECT r,int kind){
        POINT cursor{};GetCursorPos(&cursor);ScreenToClient(hwnd,&cursor);
        if(PtInRect(&r,cursor)){RECT hoverRect{r.left+2,r.top+MulDiv(3,scale,96),r.right-2,r.bottom-MulDiv(3,scale,96)};rounded(d,hoverRect,MulDiv(10,scale,96),dark?RGB(65,65,65):RGB(240,240,240),bg);}
        using namespace Gdiplus;Graphics g(d);g.SetSmoothingMode(SmoothingModeAntiAlias);
        REAL cx=(REAL)(r.left+r.right)/2,cy=(REAL)(r.top+r.bottom)/2,arm=(REAL)MulDiv(5,scale,96),stroke=(REAL)scale/96*1.5f;
        Pen pen(color(fg),stroke);pen.SetStartCap(LineCapRound);pen.SetEndCap(LineCapRound);pen.SetLineJoin(LineJoinRound);
        if(kind==0){g.DrawLine(&pen,cx-arm,cy,cx+arm,cy);g.DrawLine(&pen,cx,cy-arm,cx,cy+arm);}
        else if(kind==1){PointF points[]{{cx-arm,cy-arm/2},{cx,cy+arm/2},{cx+arm,cy-arm/2}};g.DrawLines(&pen,points,3);}
        else{SolidBrush brush(color(fg));REAL dot=(REAL)scale/96*2.5f;for(int i=-1;i<=1;i++)g.FillEllipse(&brush,cx+i*MulDiv(5,scale,96)-dot/2,cy-dot/2,dot,dot);}
    };icon(addRect,0);icon(listRect,1);icon(settingsRect,2);
    if(dragging){
        if(side){
            for(const auto& destination:hit)if(PtInRect(&destination.second,down)){
                const auto& bounds=destination.second;
                RECT marker{bounds.left,bounds.top-2,bounds.right,bounds.top};
                fill(d,marker,accent);break;
            }
        }else{int top=std::clamp<int>(down.y/rowH,0,rows-1)*rowH;RECT marker{down.x-1,top+3,down.x+2,top+rowH-3};fill(d,marker,accent);}
    }
    SelectObject(d,oldFont);if(boldFont)DeleteObject(boldFont);DeleteObject(font);RestoreDC(d,savedClip);BitBlt(target,rc.left,rc.top,width,height,d,0,0,SRCCOPY);SelectObject(d,oldBmp);DeleteObject(bmp);DeleteDC(d);
}
bool Tabs::DocumentListAnchor(RECT& button, RECT& bar){
    const auto display=NativeWindow();
    if(!display||!IsWindowVisible(display)||IsRectEmpty(&listRect))return false;
    windowlayout::PhysicalCoordinates coordinates;
    RECT displayBounds{};
    if(!GetWindowRect(display,&displayBounds))return false;
    RECT listBounds=listRect;
    MapWindowPoints(display,nullptr,reinterpret_cast<POINT*>(&listBounds),2);
    if(!IntersectRect(&button,&listBounds,&displayBounds))return false;
    if(tooltip)SendMessageW(tooltip,TTM_POP,0,0);
    bar=displayBounds;
    return true;
}
void Tabs::click(UINT msg,WPARAM,LPARAM lp){
    if(msg==WM_MOUSELEAVE){
        trackingMouse=false;
        if(hover||hoverButton){hover=0;hoverButton=0;if(hwnd)InvalidateRect(hwnd,nullptr,FALSE);}
        return;
    }
    if(!session)return;
    auto s=session->shared_from_this();HWND display=hwnd;
    POINT p{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};auto id=at(p);
    if(s->excelEditing()){
        // Capturing/focusing the tab control or ordinary Window.Activate can
        // interrupt Excel's in-progress cross-workbook reference selection.
        if(msg==WM_LBUTTONDOWN){pressed=closeAt(p)?0:id;pressedClose=false;dragging=false;return;}
        if(msg==WM_LBUTTONUP){auto was=pressed;pressed=0;if(id&&id==was)s->activate(id,hostWindow);return;}
        return;
    }
    if(msg==WM_LBUTTONDOWN&&sidebarEdgeAt(p)){
        windowlayout::PhysicalCoordinates coords;
        RECT bounds{};POINT cursor{};
        if(!GetWindowRect(hwnd,&bounds)||!GetCursorPos(&cursor))return;
        resizingSidebar=true;resizeScreenX=cursor.x;
        resizeStartWidth=MulDiv(bounds.right-bounds.left,96,dpi(hwnd));
        pressed=0;dragging=false;resizePreviousFocus=GetFocus();
        SetFocus(hwnd);SetCapture(hwnd);SetCursor(LoadCursorW(nullptr,IDC_SIZEWE));
        return;
    }
    if(msg==WM_MOUSEMOVE&&resizingSidebar){
        windowlayout::PhysicalCoordinates coords;
        POINT cursor{};
        if(GetCursorPos(&cursor)){
            const int delta=(cursor.x-resizeScreenX)*(s->settings.position==0?1:-1);
            const int width=tablayout::resized(resizeStartWidth,delta,dpi(hwnd));
            if(width!=s->currentSidebarWidth()){s->sidebarResizeWidth=width;s->requestSidebarLayout();}
        }
        return;
    }
    if(msg==WM_MOUSEMOVE&&resizing){
        auto v=s->find(resizing);if(v){int width=tablayout::resized(resizeStartWidth,p.x-down.x,dpi(hwnd));if(v->mixedGroup&&s->mixed)s->mixed->setWidth(*s,resizing,width);else v->manualTabWidth=width;s->redraw();}else finishResize(false);
        SetCursor(LoadCursorW(nullptr,IDC_SIZEWE));return;
    }
    if(msg==WM_LBUTTONDOWN){auto edge=edgeAt(p);if(edge){auto v=s->find(edge);if(v){resizing=edge;resizeOriginalWidth=v->manualTabWidth;for(auto& x:hit)if(x.first==edge)resizeStartWidth=std::max(1,MulDiv(x.second.right-x.second.left+MulDiv(3,dpi(hwnd),96),96,dpi(hwnd)));down=p;pressed=0;dragging=false;resizePreviousFocus=GetFocus();if(hwnd)SetFocus(hwnd);SetCapture(hwnd);SetCursor(LoadCursorW(nullptr,IDC_SIZEWE));}return;}}
    if(msg==WM_LBUTTONUP&&(resizing||resizingSidebar)){finishResize(false);if(IsWindow(display))InvalidateRect(display,nullptr,FALSE);return;}
    if(msg==WM_MOUSEMOVE){
        if(hwnd&&!trackingMouse){TRACKMOUSEEVENT event{sizeof(event),TME_LEAVE,hwnd,0};trackingMouse=TrackMouseEvent(&event)!=FALSE;}
        int button=PtInRect(&listRect,p)?2:PtInRect(&addRect,p)?1:PtInRect(&settingsRect,p)?3:0;if(hover!=id||hoverButton!=button){hover=id;hoverButton=button;if(tooltip)SendMessageW(tooltip,TTM_UPDATE,0,0);if(hwnd)InvalidateRect(hwnd,nullptr,FALSE);}
        if(pressed&&GetCapture()==hwnd&&(abs(p.x-down.x)>GetSystemMetrics(SM_CXDRAG)||abs(p.y-down.y)>GetSystemMetrics(SM_CYDRAG))&&!pressedClose){dragging=true;down=p;InvalidateRect(hwnd,nullptr,FALSE);}return;}
    if(msg==WM_LBUTTONDOWN){pressed=id;down=p;pressedClose=closeAt(p);if(id)SetCapture(hwnd);return;}
    if(msg==WM_LBUTTONUP){auto was=pressed;bool moved=dragging,closeHit=pressedClose;pressed=0;dragging=false;if(GetCapture()==hwnd)ReleaseCapture();
        if(moved&&was){if(id){if(id!=was)s->reorder(was,id);}else{RECT client{};GetClientRect(display,&client);if(!PtInRect(&client,p)){POINT screen=p;ClientToScreen(display,&screen);s->drop(was,screen);}}}
        else if(id&&id==was){if(closeHit)s->close(id);else s->activate(id,hostWindow);}
        else if(!was&&PtInRect(&addRect,p))s->create(false,hostWindow);
        else if(!was&&PtInRect(&settingsRect,p)){if(tooltip)SendMessageW(tooltip,TTM_POP,0,0);ClientToScreen(display,&p);s->options(display,p);}
        else if(!was&&PtInRect(&listRect,p)){
            // Keep the native menu in Excel formula mode, where a search field would take focus from the formula.
            if(!s->searchTabs(hostWindow)){
                auto list=CreatePopupMenu();
                if(list){
                    std::vector<unsigned long long> ids;
                    for(const auto& view:s->tabViews(hostWindow)){
                        auto label=view->title+(view->saved?L"":L" *");
                        ids.push_back(view->id);
                        AppendMenuW(list,MF_STRING|(view->id==s->displayedTabId(hostWindow)?MF_CHECKED:0),
                            static_cast<UINT>(ids.size()),label.c_str());
                    }
                    ClientToScreen(display,&p);
                    auto choice=TrackPopupMenu(list,TPM_RETURNCMD|TPM_NONOTIFY,p.x,p.y,0,display,nullptr);
                    DestroyMenu(list);
                    if(choice>0&&static_cast<size_t>(choice)<=ids.size())s->activate(ids[choice-1],hostWindow);
                }
            }
        }
        if(IsWindow(display))InvalidateRect(display,nullptr,FALSE);
        return;
    }
    if(msg==WM_MBUTTONUP&&id){s->close(id);return;}
    if(msg==WM_LBUTTONDBLCLK){if(edgeAt(p)||sidebarEdgeAt(p))return;if(id&&s->settings.doubleClose)s->close(id);else if(!id&&!PtInRect(&addRect,p)&&!PtInRect(&listRect,p)&&!PtInRect(&settingsRect,p))s->create(false,hostWindow);return;}
    if(msg==WM_RBUTTONUP){if(tooltip)SendMessageW(tooltip,TTM_POP,0,0);ClientToScreen(display,&p);if(id)s->menu(display,id,p);else s->options(display,p);}
}
LRESULT CALLBACK Tabs::proc(HWND w,UINT m,WPARAM a,LPARAM b){
    auto self=(Tabs*)GetWindowLongPtrW(w,GWLP_USERDATA);
    if(m==WM_NCCREATE){self=(Tabs*)((CREATESTRUCTW*)b)->lpCreateParams;SetWindowLongPtrW(w,GWLP_USERDATA,(LONG_PTR)self);}
    if(!self)return DefWindowProcW(w,m,a,b);
    Ptr<Tabs> alive(self);
    try{
        if(m==WM_PAINT){PAINTSTRUCT ps;HDC d=BeginPaint(w,&ps);if(!self->hwnd||w==self->hwnd){RECT rc;GetClientRect(w,&rc);self->paint(d,rc);}EndPaint(w,&ps);return 0;}
        if(m==WM_DRAWITEM&&b){
            const auto& item=*reinterpret_cast<const DRAWITEMSTRUCT*>(b);
            if(item.hwndItem==self->sidebarButton){self->drawSidebarButton(item);return TRUE;}
        }
        if(m==WM_COMMAND&&b&&reinterpret_cast<HWND>(b)==self->sidebarButton&&HIWORD(a)==BN_CLICKED){
            if(self->session&&!self->session->excelEditing())self->session->toggleSidebar();
            return 0;
        }
        if(m==WM_ERASEBKGND)return 1;
        if(m==WM_MOUSEACTIVATE&&self->session&&self->session->excelEditing())return MA_NOACTIVATE;
        if(m==WM_SIZE||m==WM_DPICHANGED_AFTERPARENT){
            self->lastSelected=0;
            if(self->session&&(m==WM_DPICHANGED_AFTERPARENT||!self->compactSide||self->compactFrame))self->session->defer();
            InvalidateRect(w,nullptr,FALSE);return 0;
        }
        if(m==WM_TIMER&&a==sidebarAnimationTimer&&w==self->hwnd){self->updateSidebarAnimation();return 0;}
        if(m==WM_MOUSEWHEEL){self->offset=std::max(0,self->offset+(GET_WHEEL_DELTA_WPARAM(a)>0?-1:1));InvalidateRect(w,nullptr,FALSE);return 0;}
        if(m==WM_MOUSEMOVE||m==WM_MOUSELEAVE||m==WM_LBUTTONDOWN||m==WM_LBUTTONUP||m==WM_MBUTTONUP||m==WM_RBUTTONUP||m==WM_LBUTTONDBLCLK){self->click(m,a,b);return 0;}
        if(m==WM_SHOWWINDOW&&!a&&w==self->hwnd){self->click(WM_MOUSELEAVE,0,0);self->ribbonShadow.restore();}
        if(m==WM_KEYDOWN){MSG msg{w,m,a,b};if(self->TranslateAccelerator(&msg)==S_OK)return 0;}
        if(m==WM_SETCURSOR&&LOWORD(b)==HTCLIENT){POINT p{};GetCursorPos(&p);ScreenToClient(w,&p);if(self->resizing||self->resizingSidebar||self->edgeAt(p)||self->sidebarEdgeAt(p)){SetCursor(LoadCursorW(nullptr,IDC_SIZEWE));return TRUE;}}
        if(m==WM_CAPTURECHANGED){self->finishResize(true);self->pressed=0;self->dragging=false;}
        if(m==WM_CANCELMODE){self->finishResize(true);self->pressed=0;self->dragging=false;if(GetCapture()==w)ReleaseCapture();return 0;}
        if(m==WM_NOTIFY&&((NMHDR*)b)->code==TTN_GETDISPINFOW){auto info=(NMTTDISPINFOW*)b;POINT p;GetCursorPos(&p);ScreenToClient(w,&p);self->hint=self->hintAt(p);info->lpszText=self->hint.data();return 0;}
        if(m==WM_NCDESTROY){if(self->hwnd==w){self->hwnd=nullptr;self->click(WM_MOUSELEAVE,0,0);}if(self->oleHwnd==w)self->oleHwnd=nullptr;SetWindowLongPtrW(w,GWLP_USERDATA,0);}
    }catch(const ComError& e){if(self->session)self->session->report(e);}catch(...){log(L"control.exception",E_FAIL);}
    return DefWindowProcW(w,m,a,b);
}
