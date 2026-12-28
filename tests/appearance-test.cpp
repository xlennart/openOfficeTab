#include "../src/tabs.h"
#include "../src/layout.h"
#include "../src/tab-color.h"
#include "../src/tab-search.h"
#include <cassert>
#include <iostream>
#include <set>

// No Office automation or visible windows: exercise the production GDI renderer
// and pointer handling against synthetic views, including a crowded 30-tab row.
class FakeApplication final:public IDispatch {
    ULONG refs=1;
public:
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** out)override{if(!out)return E_POINTER;*out=nullptr;if(id!=IID_IUnknown&&id!=IID_IDispatch)return E_NOINTERFACE;*out=this;AddRef();return S_OK;}
    ULONG STDMETHODCALLTYPE AddRef()override{return ++refs;}
    ULONG STDMETHODCALLTYPE Release()override{auto n=--refs;if(!n)delete this;return n;}
    DISPATCH_STUBS
    HRESULT STDMETHODCALLTYPE GetIDsOfNames(REFIID,LPOLESTR*,UINT,LCID,DISPID* ids)override{*ids=1;return S_OK;}
    HRESULT STDMETHODCALLTYPE Invoke(DISPID,REFIID,LCID,WORD,DISPPARAMS*,VARIANT* result,EXCEPINFO*,UINT*)override{if(result){VariantInit(result);result->vt=VT_BSTR;result->bstrVal=SysAllocString(L"Excel");}return S_OK;}
};

void checkSearchScrolling(Session& session) {
    INITCOMMONCONTROLSEX controls{sizeof(controls), ICC_LISTVIEW_CLASSES};
    assert(InitCommonControlsEx(&controls) && tabsearch::registerWindowClass());
    const RECT anchor{100, 100, 120, 122};
    for (const int count : {2, 8, 15}) {
        tabsearch::Popup state(session, nullptr, anchor, anchor, 1);
        for (int index = 1; index <= count; ++index) {
            const auto name = L"Test document " + std::to_wstring(index) + L".xlsx";
            state.entries.push_back({static_cast<unsigned long long>(index), name, name, L"", true});
        }
        tabsearch::Template data;
        const auto dialog = CreateDialogIndirectParamW(module, &data.dialog, nullptr,
            tabsearch::dialogProc, reinterpret_cast<LPARAM>(&state));
        assert(dialog);
        const auto list = GetDlgItem(dialog, tabsearch::resultsId);
        assert(ListView_GetItemCount(list) == count);
        assert(!(GetWindowLongPtrW(list, GWL_STYLE) & WS_HSCROLL));
        if (count <= 8 && !state.theme.contrast) {
            assert(ListView_GetCountPerPage(list) >= count);
            assert(!(GetWindowLongPtrW(list, GWL_STYLE) & WS_VSCROLL));
        }
        RECT clip{}, window{};
        const auto region = CreateRectRgn(0, 0, 0, 0);
        assert(region && GetWindowRgn(list, region) != ERROR && GetRgnBox(region, &clip) == SIMPLEREGION);
        DeleteObject(region);
        assert(GetWindowRect(list, &window) && clip.right < window.right - window.left);
        assert(clip.right == ListView_GetColumnWidth(list, 0));
        if (count > 8) {
            tabsearch::selectRow(list, count - 1);
            assert(ListView_GetNextItem(list, -1, LVNI_SELECTED) == count - 1);
            if (ListView_GetCountPerPage(list) < count) {
                assert(GetWindowLongPtrW(list, GWL_STYLE) & WS_VSCROLL);
                assert(ListView_GetTopIndex(list) > 0);
            }
            SetDlgItemTextW(dialog, tabsearch::queryId, L"document 1.xlsx");
            assert(ListView_GetItemCount(list) == 1 && ListView_GetTopIndex(list) == 0);
            assert(!(GetWindowLongPtrW(list, GWL_STYLE) & (WS_HSCROLL | WS_VSCROLL)));
        }
        DestroyWindow(dialog);
    }
}

int main(){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    assert(tabsearch::matches(L"Quarterly Results.xlsx", L"results"));
    assert(tabsearch::matches(L"月报第十期.xlsx", L"第十期"));
    assert(!tabsearch::matches(L"Quarterly Results.xlsx", L"annual"));
    std::vector<tabsearch::Entry> searchEntries{
        {1,L"Report.xlsx",L"Report.xlsx",L"C:\\Team\\",true},
        {2,L"report.xlsx",L"report.xlsx",L"D:\\Client\\",false},
        {3,L"notes.docx",L"notes.docx",L"C:\\Team\\",true}
    };
    tabsearch::markDuplicates(searchEntries);
    assert(searchEntries[0].label().find(L"C:\\Team\\")!=std::wstring::npos);
    assert(searchEntries[1].label().find(L" *")!=std::wstring::npos);
    assert(searchEntries[2].label()==L"notes.docx");
    const RECT work{0,0,900,700}, arrow{160,116,190,144}, leftBar{0,100,198,600};
    auto popup=tabsearch::popupBounds(arrow,leftBar,work,1,300,190);
    assert(popup.left==arrow.left&&popup.top==arrow.bottom);
    popup=tabsearch::popupBounds(arrow,leftBar,work,0,300,190);
    assert(popup.left==leftBar.right&&popup.top==work.top);
    const RECT rightArrow{762,590,792,620}, rightBar{748,100,900,622};
    popup=tabsearch::popupBounds(rightArrow,rightBar,work,2,300,190);
    assert(popup.right==rightBar.left&&popup.bottom==rightArrow.bottom);
    popup=tabsearch::popupBounds(rightArrow,rightBar,work,3,300,190);
    assert(popup.right==work.right&&popup.bottom==rightArrow.top);
    Ptr<IDispatch> app(new FakeApplication(),false);
    auto session=std::make_shared<Session>(app.get());
    module=GetModuleHandleW(nullptr);
    checkSearchScrolling(*session);
    session->settings=Settings{};session->settings.widthMode=0;
    for(unsigned long long id=1;id<=2;id++){auto v=std::make_shared<View>();v->id=id;v->title=L"Example";session->views.push_back(v);}
    session->activeId=1;session->groupActives[1]=1;
    Ptr<Tabs> tabs(new Tabs(),false);tabs->Bind(session.get(),nullptr);
    HDC dc=CreateCompatibleDC(nullptr);BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=1440;info.bmiHeader.biHeight=-320;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
    void* bits=nullptr;HBITMAP image=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);auto old=SelectObject(dc,image);
    RECT bounds{0,0,720,40};auto paint=[&]{tabs->paint(dc,bounds);GdiFlush();};
    auto countAccent=[&](int top,int bottom,COLORREF expected=RGB(15,112,59)){int count=0;for(int y=top;y<bottom;y++)for(int x=24;x<100;x++)if(GetPixel(dc,x,y)==expected)count++;return count;};
    for(int style=0;style<=1;style++)for(int accent=0;accent<=2;accent++){
        session->settings.barStyle=style;session->settings.accentPosition=accent;paint();
        assert(GetPixel(dc,500,20)==(style?RGB(240,240,240):RGB(255,255,255)));
        assert(accent==2 ? countAccent(0,40)==0 : countAccent(accent==1?0:30,accent==1?10:40)>50);
        if(accent!=2){
            int rows=0;
            for(int y=0;y<40;y++)if(GetPixel(dc,80,y)==RGB(15,112,59))rows++;
            assert(rows==2);
        }
        if(style){
            assert(GetPixel(dc,60,35)==RGB(255,255,255));
            for(int x:{0,500,719})assert(GetPixel(dc,x,38)==RGB(213,213,213));
        }
        assert(GetPixel(dc,0,20)==RGB(237,235,233));
        assert(GetPixel(dc,8,1)==RGB(237,235,233));
        assert(GetPixel(dc,711,1)==RGB(237,235,233));
        assert(GetPixel(dc,500,3)==(style?RGB(240,240,240):RGB(255,255,255)));
    }
    auto countLine=[&](int left,int right,int top,int bottom,COLORREF expected){
        int pixels=0;
        for(int y=top;y<bottom;y++)for(int x=left;x<right;x++)if(GetPixel(dc,x,y)==expected)++pixels;
        return pixels;
    };
    session->settings.accentPosition=1;paint();
    int normalLength=countLine(8,136,0,10,RGB(15,112,59));
    tabs->click(WM_MOUSEMOVE,0,MAKELPARAM(70,20));paint();
    assert(countLine(8,136,0,10,RGB(15,112,59))==normalLength); // Off by default.
    session->settings.accentHover=true;paint();
    assert(countLine(8,136,0,10,RGB(15,112,59))>normalLength);
    tabs->click(WM_MOUSEMOVE,0,MAKELPARAM(180,20));paint();
    assert(countLine(8,136,0,10,RGB(15,112,59))==normalLength);
    assert(countLine(140,255,0,10,RGB(209,209,209))>50);
    session->settings.accentPosition=0;paint();
    assert(countLine(140,255,0,10,RGB(209,209,209))==0);
    assert(countLine(140,255,30,40,RGB(209,209,209))>50);
    session->settings.accentPosition=2;paint();
    assert(countLine(140,255,0,40,RGB(209,209,209))==0);
    session->settings.accentPosition=1;paint();
    tabs->click(WM_MOUSELEAVE,0,0);paint();
    assert(countLine(140,255,0,10,RGB(209,209,209))==0);
    session->settings.accentHover=false;
    session->settings.barStyle=0;session->settings.grayPanel=true;session->settings.accentPosition=1;
    session->settings.themeMode=1;paint();
    assert(GetPixel(dc,500,20)==GetPixel(dc,0,20));
    assert(GetPixel(dc,500,20)==RGB(237,235,233)&&GetPixel(dc,80,25)==RGB(255,255,255));
    assert(countAccent(0,10)>50);
    session->settings.themeMode=2;paint();
    assert(GetPixel(dc,500,20)==GetPixel(dc,0,20));
    assert(GetPixel(dc,500,20)==RGB(38,38,38)&&GetPixel(dc,80,25)==RGB(82,82,82));
    session->settings.themeMode=1;session->settings.grayPanel=false;
    COLORREF custom=0;assert(tabcolor::parse(L"#F0F0F0",custom)&&custom==RGB(240,240,240));
    assert(tabcolor::parse(L"12aBcD",custom)&&custom==RGB(18,171,205)&&tabcolor::format(custom)==L"#12ABCD");
    for(auto invalid:{L"",L"#FFF",L"#0000000",L"FFGG00",L"#FFFFFF ",L"0x123456"})assert(!tabcolor::parse(invalid,custom));
    assert(tabcolor::foreground(RGB(0,0,0))==RGB(245,245,245)&&tabcolor::foreground(RGB(255,255,255))==RGB(50,50,50));
    assert(tabcolor::workspaceColor({RGB(237,238,237),RGB(237,238,238),RGB(239,238,237),RGB(238,238,238)},false)==RGB(237,238,237));
    assert(tabcolor::workspaceColor({RGB(11,12,19),RGB(12,12,19),RGB(11,12,18),RGB(12,12,18)},true)==RGB(11,12,18));
    for(const auto color:{RGB(240,240,240),RGB(229,229,234)})
        assert(tabcolor::workspaceColor({color,color,color,color},false)==color);
    for(const auto color:{RGB(10,10,10),RGB(11,12,19)})
        assert(tabcolor::workspaceColor({color,color,color,color},true)==color);
    const auto savedOfficeTheme=session->officeTheme;
    session->host=Host::Word;
    session->settings.themeMode=0;
    session->settings.grayPanel=true;
    const auto monitor=reinterpret_cast<HMONITOR>(1);
    session->activeWorkspaceMonitor=monitor;
    for(bool dark:{false,true}){
        const auto expected=dark?RGB(10,10,10):RGB(240,240,240);
        session->officeTheme=dark?4:0;
        session->wordWorkspacePalettes[monitor]={expected,session->officeTheme,dark,false,0};
        paint();
        assert(GetPixel(dc,500,20)==expected&&GetPixel(dc,0,20)==expected);
        assert(GetPixel(dc,80,25)==(dark?RGB(82,82,82):RGB(255,255,255)));
        session->activeId=2;
        paint();
        assert(GetPixel(dc,500,20)==expected&&GetPixel(dc,0,20)==expected);
        session->activeId=1;
        session->activeWorkspaceMonitor=nullptr;
        assert(session->sampledWorkspaceColor(nullptr)==CLR_INVALID);
        session->activeWorkspaceMonitor=monitor;
        session->officeTheme=dark?0:4;
        assert(session->sampledWorkspaceColor(nullptr)==CLR_INVALID);
    }
    session->settings.grayPanel=false;
    assert(session->sampledWorkspaceColor(nullptr)==CLR_INVALID);
    session->settings.themeMode=1;
    session->officeTheme=savedOfficeTheme;
    session->host=Host::Excel;
    session->wordWorkspacePalettes.clear();
    session->activeWorkspaceMonitor=nullptr;
    assert(tabcolor::workspaceColor({RGB(237,238,237),RGB(237,238,237),RGB(255,255,255),RGB(237,238,237)},false)==CLR_INVALID);
    assert(tabcolor::workspaceColor({RGB(40,42,40),RGB(40,42,40),RGB(47,42,40),RGB(40,42,40)},true)==CLR_INVALID);
    assert(tabcolor::workspaceColor({CLR_INVALID,RGB(11,12,19),RGB(11,12,19),RGB(11,12,19)},true)==CLR_INVALID);
    session->settings.barColor=RGB(18,171,205);session->settings.customBarColor=true;
    for(int style=0;style<=1;style++){session->settings.barStyle=style;paint();assert(GetPixel(dc,500,20)==RGB(18,171,205));}
    session->settings.barColor=tabcolor::defaultBackground();session->settings.customBarColor=false;session->settings.barStyle=1;
    for(auto host:{Host::Word,Host::Excel,Host::PowerPoint}){
        session->host=host;session->settings.accentPosition=1;paint();
        COLORREF expected=host==Host::Word?RGB(22,81,170):host==Host::Excel?RGB(15,112,59):RGB(177,55,25);
        assert(countAccent(0,10,expected)>50);
    }
    session->host=Host::Excel;session->settings.dark=true;session->settings.themeMode=2;
    for(auto host:{Host::Word,Host::Excel,Host::PowerPoint})for(int position:{1,3}){
        session->host=host;session->settings.position=position;paint();
        COLORREF expected=host==Host::Word?RGB(130,171,241):host==Host::Excel?RGB(96,189,130):RGB(225,150,109);
        assert(countAccent(0,10,expected)>50);
        assert(GetPixel(dc,500,20)==RGB(38,38,38));
        assert(GetPixel(dc,0,20)==GetPixel(dc,500,20)); // rounded gutters share the surface
        assert(GetPixel(dc,500,position==3?2:0)==GetPixel(dc,500,20)); // no contrasting top strip
        assert(GetPixel(dc,80,25)==RGB(50,50,50)); // selected tab remains distinguishable
    }
    session->settings.dark=false;session->settings.themeMode=1;
    session->settings.position=3;session->settings.barStyle=1;session->settings.accentPosition=2;paint();
    assert(GetPixel(dc,60,2)==RGB(255,255,255));
    for(int x:{0,500,719})assert(GetPixel(dc,x,1)==RGB(213,213,213));
    session->settings.position=1;paint();
    POINT edge{132,20};assert(tabs->edgeAt(edge)==1);assert(tabs->edgeAt(POINT{110,20})==0);
    auto mouse=[](int x,int y){return MAKELPARAM(x,y);};
    tabs->click(WM_LBUTTONDOWN,0,mouse(132,20));tabs->click(WM_MOUSEMOVE,0,mouse(192,20));tabs->click(WM_LBUTTONUP,0,mouse(192,20));
    assert(session->views[0]->manualTabWidth==180&&session->views[1]->manualTabWidth==0);
    paint();assert(tabs->edgeAt(POINT{192,20})==1);
    tabs->click(WM_LBUTTONDOWN,0,mouse(192,20));tabs->click(WM_MOUSEMOVE,0,mouse(222,20));tabs->finishResize(true);
    assert(session->views[0]->manualTabWidth==180);
    paint();tabs->click(WM_LBUTTONDOWN,0,mouse(192,20));tabs->click(WM_MOUSEMOVE,0,mouse(3000,20));tabs->click(WM_LBUTTONUP,0,mouse(3000,20));
    assert(session->views[0]->manualTabWidth==360&&session->views[1]->manualTabWidth==0);
    assert(!session->setViewWidth(1,79)&&!session->setViewWidth(1,361)&&!session->setViewWidth(99,120));
    assert(session->setViewWidth(1,0));
    session->views.clear();session->settings.widthMode=2;session->settings.tabWidth=120;
    for(unsigned long long id=1;id<=30;id++){auto v=std::make_shared<View>();v->id=id;v->title=L"Document "+std::to_wstring(id);session->views.push_back(v);}
    session->views[0]->manualTabWidth=320;session->views[1]->manualTabWidth=80;
    session->activeId=30;session->groupActives[1]=30;
    bounds.right=400;paint(); // Establish a scrolled row before making room.
    bounds.right=1440;paint();
    std::set<unsigned long long> visible;
    int narrowEdge=0;
    for(int x=0;x<1440;x++){auto id=tabs->at(POINT{x,20});if(id){visible.insert(id);if(id>2)assert(!tabs->closeAt(POINT{x,20}));if(id==3)narrowEdge=x;}}
    assert(visible.size()==30&&*visible.begin()==1&&*visible.rbegin()==30);
    assert(session->views[0]->manualTabWidth==320&&session->views[1]->manualTabWidth==80);
    assert(tabs->edgeAt(POINT{narrowEdge,20})==3); // A compact tab keeps its resize edge.
    tabs->click(WM_LBUTTONDOWN,0,mouse(narrowEdge,20));tabs->click(WM_MOUSEMOVE,0,mouse(narrowEdge+100,20));tabs->click(WM_LBUTTONUP,0,mouse(narrowEdge+100,20));
    assert(session->views[2]->manualTabWidth>=130&&session->activeId==30);paint();
    int resizedPixels=0;for(int x=0;x<1440;x++)if(tabs->at(POINT{x,20})==3)resizedPixels++;
    assert(resizedPixels>=127); // The drag changes the rendered width, not only a preference.
    assert(session->setViewWidth(3,0));
    for(auto& view:session->views){view->mixedGroup=1;view->tabHost=(int)((view->id-1)%3);}
    session->views[0]->locked=true;session->views[1]->saved=false;
    for(int style:{0,1})for(int theme:{1,2}){
        session->settings.barStyle=style;session->settings.themeMode=theme;session->settings.dark=theme==2;
        bounds.right=1200;paint();visible.clear();
        for(int x=0;x<1200;x++){auto id=tabs->at(POINT{x,20});if(id){visible.insert(id);if(id>2)assert(!tabs->closeAt(POINT{x,20}));}}
        assert(visible.size()==30);
    }
    session->settings.themeMode=1;session->settings.dark=false;bounds.right=1440;
    assert(session->setViewWidth(1,0)&&session->setViewWidth(2,0));
    for(int style:{0,1})for(int theme:{1,2})for(int position:{1,3}){
        session->settings.barStyle=style;session->settings.themeMode=theme;session->settings.dark=theme==2;session->settings.position=position;
        bounds={0,0,800,64};paint();visible.clear();std::set<unsigned long long> upper,lower;
        for(int x=0;x<800;x++){auto a=tabs->at(POINT{x,16}),b=tabs->at(POINT{x,48});if(a)upper.insert(a);if(b)lower.insert(b);}
        visible.insert(upper.begin(),upper.end());visible.insert(lower.begin(),lower.end());
        assert(upper.size()==16&&lower.size()==14&&visible.size()==30);
        assert(*upper.rbegin()<*lower.begin()); // Stable order across rows.
        int bottomInk=0;COLORREF ink=theme==2?RGB(235,235,235):RGB(50,50,50);
        for(int x=700;x<780;x++)for(int y=40;y<57;y++)if(GetPixel(dc,x,y)==ink)bottomInk++;
        assert(tabs->at(POINT{760,16})!=0&&tabs->at(POINT{760,48})==0&&bottomInk>0); // Only the final row reserves controls.
        assert(session->tabRows(nullptr,800)==2&&session->tabRows(nullptr,1440)==1);
        // Before Office shrinks the pane, one row still owns the old full height.
        session->settings.wrapTabs=false;paint();visible.clear();for(int x=0;x<800;x++){auto id=tabs->at(POINT{x,16});if(id)visible.insert(id);assert(tabs->at(POINT{x,48})==id);}
        assert(visible.size()<30);
        session->settings.language=1;assert(tabs->hintAt(POINT{740,20}).find(L"滚动")!=std::wstring::npos);
        session->settings.language=2;assert(tabs->hintAt(POINT{740,20}).find(L"mouse wheel")!=std::wstring::npos);
        session->settings.language=0;session->settings.wrapTabs=true;paint();
        assert(tabs->hintAt(POINT{740,48}).find(L"mouse wheel")==std::wstring::npos);
    }
    session->settings.maxTabRows=4;
    for(int count:{30,40,100}){
        session->views.resize(30);for(int id=31;id<=count;id++){auto v=std::make_shared<View>();v->id=id;v->title=L"Overflow";v->groupId=1;v->saved=true;session->views.push_back(v);}
        session->activeId=1;session->groupActives[1]=1;bounds.right=400;int rows=session->tabRows(nullptr,400);assert(rows>=3&&rows<=4);bounds.bottom=rows*32;paint();
        visible.clear();int last=0;for(int row=0;row<rows;row++)for(int x=0;x<400;x++){auto id=tabs->at(POINT{x,row*32+16});if(id){assert((int)id>=last);last=(int)id;visible.insert(id);}}
        if(count<=40)assert(visible.size()==(size_t)count);else assert(visible.size()<100);
        for(int row=0;row+1<rows;row++)assert(tabs->at(POINT{360,row*32+16})!=0);
        assert(tabs->at(POINT{360,(rows-1)*32+16})==0);
    }
    session->views.resize(30);
    session->settings.themeMode=1;session->settings.dark=false;session->settings.barStyle=1;
    for(int side:{0,2}){
        session->settings.position=side;
        session->activeId=1;session->groupActives[1]=1;
        bounds={0,0,160,192};paint();
        assert(tabs->at(POINT{52,24})==0&&tabs->at(POINT{52,56})==1&&tabs->at(POINT{52,88})==2);
        assert(tabs->at(POINT{52,174})==0&&tabs->edgeAt(POINT{148,56})==0);
        session->toggleSidebar();paint();
        assert(session->sidebarCollapsed&&tabs->at(POINT{52,56})==0);
        session->toggleSidebar();paint();
        assert(!session->sidebarCollapsed&&tabs->at(POINT{52,56})==1);
        session->activeId=30;session->groupActives[1]=30;
        paint();
        assert(tabs->at(POINT{52,120})==30); // Activation scrolls the selected tab into view.
    }
    wchar_t tempPath[MAX_PATH]{},visualRoot[MAX_PATH]{};
    assert(GetTempPathW(MAX_PATH,tempPath)&&GetTempFileNameW(tempPath,L"oot",0,visualRoot));
    assert(DeleteFileW(visualRoot)&&CreateDirectoryW(visualRoot,nullptr));
    const storage::Store visualStore(visualRoot);
    auto first=session->views[0],second=session->views[1];
    first->visualKey=visualgroups::newTemporaryKey();
    second->visualKey=visualgroups::newTemporaryKey();
    assert(session->visualGroups.commit(visualStore,[&](auto& workspace){
        return workspace.create(first->visualKey,L"Demo group")&&
            workspace.assign(second->visualKey,workspace.group(first->visualKey));
    }));
    const auto group=session->visualGroups.group(first->visualKey);
    session->views.resize(3);
    session->groupActives[1]=session->activeId=2;
    session->settings.accentPosition=2;
    bounds={0,0,160,300};
    const int headCenter=tablayout::rowHeight+8+tablayout::sidebarRowHeight/2;
    const int activeCenter=headCenter+2*tablayout::sidebarRowHeight;
    for(int style:{0,1})for(int theme:{1,2})for(int side:{0,2}){
        session->settings.barStyle=style;
        session->settings.themeMode=theme;
        session->settings.position=side;
        paint();
        const auto railColor=visualgroups::groupColor(0,theme==2);
        int rail=-1;
        for(int x=0;x<160;x++)if(GetPixel(dc,x,activeCenter+9)==railColor){rail=x;break;}
        assert(rail>=0&&(side==0?rail<40:rail>120));
        assert(GetPixel(dc,rail,headCenter)==railColor);
        assert(tabs->groupAt(POINT{rail,headCenter})==0&&tabs->at(POINT{rail,activeCenter})==0);
        assert(tabs->groupAt(POINT{80,headCenter})==group&&tabs->at(POINT{80,activeCenter})==2);
        const int activeShade=theme==1?(style==1?255:237):(style==1?50:58);
        assert(GetPixel(dc,80,activeCenter+9)==RGB(activeShade,activeShade,activeShade));
        assert(tabs->hintAt(POINT{80,235}).empty());
        assert(!tabs->hintAt(POINT{80,headCenter}).empty());
    }
    assert(session->visualGroups.commit(visualStore,[&](auto& workspace){return workspace.dissolve(group);}));
    first->visualKey={};second->visualKey={};
    assert(DeleteFileW(visualStore.path(L"visual-groups.ini").c_str())&&RemoveDirectoryW(visualRoot));
    session->activeId=1;session->groupActives[1]=1;
    session->settings.themeMode=1;session->settings.dark=false;session->settings.position=1;session->settings.barStyle=1;bounds={0,0,1440,40};
    assert(session->setViewWidth(1,320)&&session->setViewWidth(2,80));
    // Returning to a wide row restores the stored manual preference.
    session->views.resize(2);paint();assert(tabs->at(POINT{300,20})==1&&tabs->closeAt(POINT{320,20}));
    tabs->Bind(nullptr,nullptr);tabs.reset();session.reset();app.reset();SelectObject(dc,old);DeleteObject(image);DeleteDC(dc);CoUninitialize();
    std::cout<<"Appearance, resizing, dense and multi-row mixed-tab hit targets passed.\n";
}
