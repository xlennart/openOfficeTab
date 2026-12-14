#include "../src/tabs.h"
#include "../src/window-layout.h"
#include "../src/excel-input.h"
#include <cassert>
#include <iostream>

// An OLE host records UI takeover calls. No Office or visible desktop UI.
class Site final:public IOleClientSite,public IOleInPlaceSite {
    ULONG refs=1;
public:
    HWND parent=nullptr;unsigned uiActivations=0,placeActivations=0;
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** out)override{if(!out)return E_POINTER;*out=nullptr;if(id==IID_IUnknown||id==IID_IOleClientSite)*out=static_cast<IOleClientSite*>(this);else if(id==IID_IOleInPlaceSite||id==IID_IOleWindow)*out=static_cast<IOleInPlaceSite*>(this);if(!*out)return E_NOINTERFACE;AddRef();return S_OK;}
    ULONG STDMETHODCALLTYPE AddRef()override{return ++refs;}
    ULONG STDMETHODCALLTYPE Release()override{auto n=--refs;if(!n)delete this;return n;}
    HRESULT STDMETHODCALLTYPE SaveObject()override{return S_OK;}
    HRESULT STDMETHODCALLTYPE GetMoniker(DWORD,DWORD,IMoniker**)override{return E_NOTIMPL;}
    HRESULT STDMETHODCALLTYPE GetContainer(IOleContainer** p)override{if(p)*p=nullptr;return E_NOINTERFACE;}
    HRESULT STDMETHODCALLTYPE ShowObject()override{return S_OK;}
    HRESULT STDMETHODCALLTYPE OnShowWindow(BOOL)override{return S_OK;}
    HRESULT STDMETHODCALLTYPE RequestNewObjectLayout()override{return E_NOTIMPL;}
    HRESULT STDMETHODCALLTYPE GetWindow(HWND* p)override{if(!p)return E_POINTER;*p=parent;return S_OK;}
    HRESULT STDMETHODCALLTYPE ContextSensitiveHelp(BOOL)override{return E_NOTIMPL;}
    HRESULT STDMETHODCALLTYPE CanInPlaceActivate()override{return S_OK;}
    HRESULT STDMETHODCALLTYPE OnInPlaceActivate()override{placeActivations++;return S_OK;}
    HRESULT STDMETHODCALLTYPE OnUIActivate()override{uiActivations++;return S_OK;}
    HRESULT STDMETHODCALLTYPE GetWindowContext(IOleInPlaceFrame** f,IOleInPlaceUIWindow** d,LPRECT pos,LPRECT clip,LPOLEINPLACEFRAMEINFO info)override{*f=nullptr;*d=nullptr;*pos=*clip=RECT{0,0,600,40};info->hwndFrame=parent;return S_OK;}
    HRESULT STDMETHODCALLTYPE Scroll(SIZE)override{return E_NOTIMPL;}
    HRESULT STDMETHODCALLTYPE OnUIDeactivate(BOOL)override{return S_OK;}
    HRESULT STDMETHODCALLTYPE OnInPlaceDeactivate()override{return S_OK;}
    HRESULT STDMETHODCALLTYPE DiscardUndoState()override{return S_OK;}
    HRESULT STDMETHODCALLTYPE DeactivateAndUndo()override{return E_NOTIMPL;}
    HRESULT STDMETHODCALLTYPE OnPosRectChange(LPCRECT)override{return S_OK;}
};
class Application final:public IDispatch {
    ULONG refs=1;
public:
    HWND activationWindow=nullptr;RECT activationBounds{};unsigned automationCalls=0;
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** out)override{if(!out)return E_POINTER;*out=nullptr;if(id!=IID_IUnknown&&id!=IID_IDispatch)return E_NOINTERFACE;*out=this;AddRef();return S_OK;}
    ULONG STDMETHODCALLTYPE AddRef()override{return ++refs;}
    ULONG STDMETHODCALLTYPE Release()override{auto n=--refs;if(!n)delete this;return n;}
    DISPATCH_STUBS
    HRESULT STDMETHODCALLTYPE GetIDsOfNames(REFIID,LPOLESTR* names,UINT,LCID,DISPID* ids)override{automationCalls++;if(!_wcsicmp(*names,L"Activate")){*ids=2;return S_OK;}if(_wcsicmp(*names,L"Name"))return DISP_E_UNKNOWNNAME;*ids=1;return S_OK;}
    HRESULT STDMETHODCALLTYPE Invoke(DISPID id,REFIID,LCID,WORD,DISPPARAMS*,VARIANT* result,EXCEPINFO*,UINT*)override{if(id==2){if(activationWindow)SetWindowPos(activationWindow,nullptr,activationBounds.left,activationBounds.top,activationBounds.right-activationBounds.left,activationBounds.bottom-activationBounds.top,SWP_NOACTIVATE|SWP_NOZORDER);return S_OK;}VariantInit(result);result->vt=VT_BSTR;result->bstrVal=SysAllocString(L"Word");return S_OK;}
};
HWND window(const wchar_t* cls,HWND parent,int x,int y,int width,int height){return CreateWindowExW(0,cls,L"",parent?WS_CHILD:WS_OVERLAPPEDWINDOW,x,y,width,height,parent,nullptr,module,nullptr);}
class Taskbar final:public ITaskbarList {
    ULONG refs=1;
public:
    std::set<HWND> entries;std::vector<std::pair<bool,HWND>> operations;HWND failAdd=nullptr;
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** out)override{if(!out)return E_POINTER;*out=nullptr;if(id!=IID_IUnknown&&id!=IID_ITaskbarList)return E_NOINTERFACE;*out=this;AddRef();return S_OK;}
    ULONG STDMETHODCALLTYPE AddRef()override{return ++refs;}ULONG STDMETHODCALLTYPE Release()override{auto n=--refs;if(!n)delete this;return n;}
    HRESULT STDMETHODCALLTYPE HrInit()override{return S_OK;}
    HRESULT STDMETHODCALLTYPE AddTab(HWND h)override{operations.push_back({true,h});if(h==failAdd)return E_FAIL;entries.insert(h);return S_OK;}
    HRESULT STDMETHODCALLTYPE DeleteTab(HWND h)override{operations.push_back({false,h});entries.erase(h);return S_OK;}
    HRESULT STDMETHODCALLTYPE ActivateTab(HWND)override{return S_OK;}
    HRESULT STDMETHODCALLTYPE SetActiveAlt(HWND)override{return S_OK;}
};
namespace {
int formulaMode=0;long formulaStatus=0;
long WINAPI formulaProbe(int operation,void* result){assert(operation==0x400e);((excelinput::FormulaInfo*)result)->mode=formulaMode;return formulaStatus;}
}
int main(){
    CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    RECT reserved{14,358,2866,438},ribbonBounds{14,0,2866,358},edge{};
    assert(windowlayout::seamBounds(reserved,ribbonBounds,192,edge)&&edge.top==352&&edge.bottom==358);
    assert(!windowlayout::seamBounds(reserved,RECT{14,0,2866,100},192,edge));
    assert(!windowlayout::seamBounds(reserved,RECT{14,0,100,358},192,edge));
    assert(!windowlayout::seamBounds(reserved,RECT{14,0,2866,340},192,edge));
    windowlayout::PhysicalCoordinates context;
    HWND root=window(L"STATIC",nullptr,100,100,900,700),other=window(L"STATIC",nullptr,900,100,500,600);
    assert(root&&other);
    for(int mode:{0,1,2,4}){formulaMode=mode;assert(excelinput::mode(root,formulaProbe)==mode);}
    formulaMode=3;assert(excelinput::mode(root,formulaProbe)==-1);
    formulaStatus=1;assert(excelinput::mode(root,formulaProbe)==-1);formulaStatus=0;
    assert(excelinput::mode(nullptr,formulaProbe)==-1&&excelinput::mode(root,nullptr)==-1);
    assert(excelinput::showReference(root,root)); // selected frame requires no reactivation
    assert(!excelinput::showReference(nullptr,other));
    EnableWindow(other,FALSE);assert(!excelinput::showReference(root,other));EnableWindow(other,TRUE);
    WNDCLASSW cls{};cls.hInstance=module;cls.lpfnWndProc=DefWindowProcW;cls.lpszClassName=L"MsoCommandBar";RegisterClassW(&cls);
    HWND strip=window(cls.lpszClassName,root,0,170,800,40),ribbon=window(cls.lpszClassName,root,0,0,800,MulDiv(180,dpi(root),96));
    // Reproduce the reported failure: the visible Ribbon frame still exists,
    // but its NetUI content (including caption controls) is parked elsewhere.
    HWND chromeRoot=window(L"STATIC",nullptr,100,100,900,700);
    HWND chromeBar=window(cls.lpszClassName,chromeRoot,0,0,900,220);
    WNDCLASSW netClass{};netClass.hInstance=module;netClass.lpfnWndProc=DefWindowProcW;netClass.lpszClassName=L"NetUIHWND";RegisterClassW(&netClass);
    HWND content=window(netClass.lpszClassName,chromeBar,0,0,900,220);
    HWND parking=window(L"STATIC",chromeRoot,0,0,100,100);
    ShowWindow(chromeRoot,SW_SHOWNOACTIVATE);ShowWindow(chromeBar,SW_SHOWNOACTIVATE);
    assert(windowlayout::ribbonInitializing(chromeRoot));
    ShowWindow(content,SW_SHOWNOACTIVATE);assert(!windowlayout::ribbonInitializing(chromeRoot));
    SetParent(content,parking);assert(windowlayout::ribbonInitializing(chromeRoot));
    SetParent(content,chromeBar);assert(!windowlayout::ribbonInitializing(chromeRoot));
    ShowWindow(chromeBar,SW_HIDE);assert(!windowlayout::ribbonInitializing(chromeRoot)); // intentionally hidden

    WNDCLASSW wordViewClass=cls;wordViewClass.lpszClassName=L"_WwG";RegisterClassW(&wordViewClass);
    HWND wordView=window(wordViewClass.lpszClassName,chromeRoot,210,220,560,160);
    HWND splitView=window(wordViewClass.lpszClassName,chromeRoot,210,380,560,150);
    assert(wordView&&splitView);
    RECT fullStrip{0,180,800,220},aligned=fullStrip;
    windowlayout::constrainWordTabBounds(chromeRoot,aligned);
    assert(EqualRect(&aligned,&fullStrip)); // Hidden views cannot claim the strip.
    ShowWindow(wordView,SW_SHOWNOACTIVATE);ShowWindow(splitView,SW_SHOWNOACTIVATE);
    windowlayout::constrainWordTabBounds(chromeRoot,aligned);
    assert(aligned.left==210&&aligned.right==770&&aligned.top==180&&aligned.bottom==220);
    SetWindowPos(splitView,nullptr,230,380,540,150,SWP_NOZORDER|SWP_NOACTIVATE);
    aligned=fullStrip;windowlayout::constrainWordTabBounds(chromeRoot,aligned);
    assert(EqualRect(&aligned,&fullStrip)); // Different visible spans are ambiguous.
    ShowWindow(splitView,SW_HIDE);
    SetWindowPos(wordView,nullptr,300,220,470,160,SWP_NOZORDER|SWP_NOACTIVATE);
    windowlayout::constrainWordTabBounds(chromeRoot,aligned);
    assert(aligned.left==300&&aligned.right==770);
    SetWindowPos(wordView,nullptr,700,220,95,160,SWP_NOZORDER|SWP_NOACTIVATE);
    aligned=fullStrip;windowlayout::constrainWordTabBounds(chromeRoot,aligned);
    assert(EqualRect(&aligned,&fullStrip)); // Leave room for OfficeTab's controls.
    DestroyWindow(chromeRoot);
    WNDCLASSW workClass=cls;workClass.lpszClassName=L"MsoWorkPane";RegisterClassW(&workClass);
    HWND work=window(L"MsoWorkPane",strip,0,0,800,40);
    HWND ole=window(L"STATIC",work,0,0,800,30),wrongOle=window(L"STATIC",ribbon,0,0,800,30);
    assert(windowlayout::reserveFrame(strip,ole,root));
    SetWindowPos(strip,nullptr,0,0,800,MulDiv(192,dpi(strip),96),SWP_NOMOVE|SWP_NOZORDER);assert(windowlayout::reserveFrame(strip,ole,root));
    HWND inner=window(L"MsoCommandBar",work,0,0,800,30),innerOle=window(L"STATIC",inner,0,0,800,30);
    assert(windowlayout::reserveFrame(strip,innerOle,root));assert(!windowlayout::reserveFrame(inner,innerOle,root));DestroyWindow(inner);
    HWND nested=window(L"MsoCommandBar",strip,0,0,800,30),nestedWork=window(L"MsoWorkPane",nested,0,0,800,30),nestedOle=window(L"STATIC",nestedWork,0,0,800,30);
    assert(!windowlayout::reserveFrame(strip,nestedOle,root));assert(windowlayout::reserveFrame(nested,nestedOle,root));DestroyWindow(nested);
    SetWindowPos(strip,nullptr,0,0,800,40,SWP_NOMOVE|SWP_NOZORDER);
    assert(!windowlayout::reserveFrame(ribbon,wrongOle,root));
    assert(!windowlayout::reserveFrame(strip,ole,other));
    assert(!windowlayout::reserveFrame(strip,wrongOle,root));
    Ptr<Site> site(new Site(),false);site->parent=work;
    Ptr<Tabs> tabs(new Tabs(),false);RECT pos{0,0,800,40};
    for(auto verb:{OLEIVERB_SHOW,OLEIVERB_INPLACEACTIVATE,OLEIVERB_UIACTIVATE,OLEIVERB_PRIMARY}){
        assert(SUCCEEDED(tabs->DoVerb(verb,nullptr,site.get(),0,work,&pos)));
        assert(site->placeActivations==1&&site->uiActivations==0);
    }
    DWORD status=0;assert(SUCCEEDED(tabs->GetMiscStatus(DVASPECT_CONTENT,&status))&&(status&OLEMISC_NOUIACTIVATE));
    tabs->Bind(nullptr,root);assert(tabs->Mount(strip));assert(!tabs->Mount(ribbon));
    // A delayed OLE UI activation of an inactive pane must not activate its
    // document root. Excel may issue this after a move has already completed.
    HWND input=window(L"EDIT",other,0,0,100,30);assert(input);
    SetActiveWindow(other);SetFocus(input);
    assert(GetActiveWindow()==other&&GetFocus()==input);
    assert(SUCCEEDED(tabs->DoVerb(OLEIVERB_UIACTIVATE,nullptr,site.get(),0,work,&pos)));
    assert(GetActiveWindow()==other&&GetFocus()==input);
    DestroyWindow(input);
    HWND parkingPane=window(L"MsoWorkPane",root,0,0,50,50);HWND originalParent=GetParent(tabs->OleWindow());
    SetParent(tabs->OleWindow(),parkingPane);
    assert(windowlayout::parkedOle(tabs->OleWindow(),root));
    assert(!windowlayout::reserveFrame(parkingPane,tabs->OleWindow(),root));
    assert(!windowlayout::reserveFrame(strip,tabs->OleWindow(),root));
    assert(windowlayout::reserveFrame(strip,tabs->OleWindow(),root,true));
    HWND originalDisplay=tabs->NativeWindow();assert(tabs->Mount(strip)&&tabs->NativeWindow()==originalDisplay);
    assert(!tabs->Mount(parkingPane)&&!tabs->Mount(ribbon));
    SetWindowPos(parkingPane,nullptr,0,0,800,128,SWP_NOMOVE|SWP_NOZORDER);
    assert(!windowlayout::parkedOle(tabs->OleWindow(),root)&&!windowlayout::reserveFrame(strip,tabs->OleWindow(),root,true));
    SetParent(tabs->OleWindow(),originalParent);DestroyWindow(parkingPane);
    assert(windowlayout::reserveFrame(strip,tabs->OleWindow(),root));
    assert(tabs->Mount(nullptr)&&!(GetWindowLongPtrW(originalDisplay,GWL_STYLE)&WS_VISIBLE));
    assert(tabs->Mount(strip)&&tabs->NativeWindow()==originalDisplay);
    tabs->Unmount();tabs->Close(0);tabs.reset();site.reset();
    Ptr<IDispatch> app(new Application(),false);auto session=std::make_shared<Session>(app.get());session->settings=Settings{};session->settings.group=false;
    // Activation notifications must not reenter Office to mount or size CTPs.
    auto fake=(Application*)app.get();auto calls=fake->automationCalls;
    VARIANT eventArgs[2]{};for(auto& arg:eventArgs){arg.vt=VT_DISPATCH;arg.pdispVal=app.get();}
    DISPPARAMS eventParams{eventArgs,nullptr,2,0};session->event(10,&eventParams);
    assert(fake->automationCalls==calls&&session->panes.empty());
    // The '+' request is queued without an Office call, captures the intended
    // group, coalesces double-clicks, and waits through nested layout callbacks.
    session->timer=CreateWindowExW(0,L"STATIC",L"",0,0,0,0,0,HWND_MESSAGE,nullptr,module,nullptr);
    session->create(true);assert(session->queuedNewDocument&&session->queuedNewGroup==0&&fake->automationCalls==calls);
    session->create(false);assert(session->queuedNewGroup==0);
    session->refreshing=true;session->processCreate();assert(session->queuedNewDocument&&fake->automationCalls==calls);session->refreshing=false;
    session->queuedNewDocument=false;DestroyWindow(session->timer);session->timer=nullptr;
    auto source=std::make_shared<View>(),target=std::make_shared<View>();source->id=1;source->hwnd=root;target->id=2;target->hwnd=other;
    session->views={source,target};session->activeId=1;
    WINDOWPLACEMENT old{sizeof(old)};RECT oldRect{};assert(windowlayout::capture(other,old,oldRect));
    session->align(target,source);RECT sourceRect{},actual{};GetWindowRect(root,&sourceRect);GetWindowRect(other,&actual);
    assert(EqualRect(&sourceRect,&actual)&&target->moved&&!session->settings.group);
    session->restoreView(*target);GetWindowRect(other,&actual);assert(EqualRect(&oldRect,&actual));
    session->align(target,source);SetWindowPos(other,nullptr,700,200,450,350,SWP_NOACTIVATE|SWP_NOZORDER);GetWindowRect(other,&oldRect);
    session->restoreView(*target);GetWindowRect(other,&actual);assert(EqualRect(&oldRect,&actual)); // keep manual changes
    target->independent=true;session->align(target,source);GetWindowRect(other,&actual);assert(EqualRect(&oldRect,&actual));
    target->independent=false;target->groupId=2;session->align(target,source);GetWindowRect(other,&actual);assert(EqualRect(&oldRect,&actual));
    target->groupId=1;EnableWindow(root,FALSE);session->align(target,source);GetWindowRect(other,&actual);assert(EqualRect(&oldRect,&actual));EnableWindow(root,TRUE);
    for(auto host:{Host::Word,Host::Excel,Host::PowerPoint}){session->host=host;SetWindowPos(other,nullptr,700,200,450,350,SWP_NOACTIVATE|SWP_NOZORDER);session->align(target,source);GetWindowRect(other,&actual);assert(EqualRect(&sourceRect,&actual)&&!session->settings.group);}
    WINDOWPLACEMENT stale{sizeof(stale)};RECT captured{};assert(windowlayout::capture(root,stale,captured));stale.rcNormalPosition={10,10,200,200};
    assert(windowlayout::apply(other,stale,captured));GetWindowRect(other,&actual);assert(EqualRect(&sourceRect,&actual));
    session->host=Host::Word;session->settings.group=false;session->activeId=target->id;
    Ptr<Application> targetWindow(new Application(),false);targetWindow->activationWindow=other;targetWindow->activationBounds={0,0,1400,900};target->window=Ptr<IDispatch>(targetWindow.get());
    session->activate(target->id,root);GetWindowRect(other,&actual);assert(EqualRect(&sourceRect,&actual)); // clicked owner wins, even if host restores target during Activate
    Ptr<Taskbar> taskbar(new Taskbar(),false);session->taskbar=Ptr<ITaskbarList>(taskbar.get());
    session->settings.group=true;session->groupActives[1]=source->id;taskbar->entries={root,other};session->updateTaskbar();
    assert(taskbar->entries==std::set<HWND>{root}&&target->taskbarRemoved);
    assert(taskbar->operations.front()==std::make_pair(true,root)); // add selected before deleting siblings
    taskbar->entries.insert(other);session->updateTaskbar();assert(taskbar->entries==std::set<HWND>{root}); // Office re-registration
    taskbar->entries.clear();session->updateTaskbar();assert(taskbar->entries==std::set<HWND>{root}); // Explorer recreation
    session->groupActives[1]=target->id;session->updateTaskbar();assert(taskbar->entries==std::set<HWND>{other}&&source->taskbarRemoved&&!target->taskbarRemoved);
    session->settings.visible=false;session->updateTaskbar();assert(taskbar->entries.size()==2); // hidden bar retains access
    session->settings.visible=true;target->independent=true;target->groupId=0;session->updateTaskbar();assert(taskbar->entries.size()==2); // independent windows remain separate
    target->independent=false;target->groupId=2;session->groupActives[2]=target->id;session->updateTaskbar();assert(taskbar->entries.size()==2); // one entry per group
    target->groupId=1;session->groupActives[1]=source->id;taskbar->failAdd=root;session->updateTaskbar();assert(taskbar->entries.size()==2); // shell failure must not strand documents
    taskbar->failAdd=nullptr;session->updateTaskbar();assert(taskbar->entries.size()==1);
    session->settings.group=false;session->updateTaskbar();assert(taskbar->entries.size()==2&&!target->taskbarRemoved);
    session->settings.group=true;session->groupActives[1]=source->id;session->syncWindowObservers();
    assert(session->rootObservers.size()==2);
    assert(session->inputTraceAvailable());
    // Diagnostic observation must preserve the original default result and
    // must not enumerate Office or manufacture a focus change.
    auto beforeInputCalls=fake->automationCalls;HWND beforeInputActive=GetActiveWindow(),beforeInputFocus=GetFocus();
    auto mouseActivation=SendMessageW(root,WM_MOUSEACTIVATE,(WPARAM)root,MAKELPARAM(HTCAPTION,WM_NCLBUTTONDOWN));
    assert(mouseActivation==MA_ACTIVATE&&fake->automationCalls==beforeInputCalls);
    assert(GetActiveWindow()==beforeInputActive&&GetFocus()==beforeInputFocus);
    auto inputLog=runtimelog::recorder().snapshot();
    assert(inputLog.find(L"window.input.message")!=std::wstring::npos&&inputLog.find(L"window.input.view")!=std::wstring::npos);
    assert(inputLog.find(L"\"phase\":1")!=std::wstring::npos&&inputLog.find(L"\"phase\":2")!=std::wstring::npos);
    assert(inputLog.find(L"\"hitCode\":2")!=std::wstring::npos);
    session->groupActives[1]=target->id;session->activeId=target->id;
    SendMessageW(root,WM_SYSCOMMAND,SC_RESTORE,0);session->processWindowLayout();assert(session->activeTabId(root)==source->id);

    SetWindowPos(root,nullptr,180,190,620,420,SWP_NOACTIVATE|SWP_NOZORDER);
    session->processWindowLayout();
    GetWindowRect(root,&sourceRect);GetWindowRect(other,&actual);assert(EqualRect(&sourceRect,&actual));
    ShowWindow(root,SW_SHOWMINNOACTIVE);
    assert(session->queuedLayoutRoot==root&&session->queuedLayoutCommand&&session->queuedLayoutMinimize);
    // Word can activate a sibling during a custom-caption minimize before
    // idle synchronization. Its normal-size notification must not win.
    session->groupActives[1]=target->id;session->activeId=target->id;session->requestWindowLayout(other,false);
    assert(session->queuedLayoutRoot==root&&session->queuedLayoutMinimize);
    session->processWindowLayout();assert(IsIconic(root)&&IsIconic(other));
    ShowWindow(root,SW_SHOWNOACTIVATE);session->processWindowLayout();assert(!IsIconic(root)&&!IsIconic(other));
    GetWindowRect(root,&sourceRect);GetWindowRect(other,&actual);assert(EqualRect(&sourceRect,&actual));
    ShowWindow(root,SW_SHOWMAXIMIZED);session->processWindowLayout();assert(IsZoomed(root)&&IsZoomed(other));
    ShowWindow(root,SW_SHOWNOACTIVATE);session->processWindowLayout();assert(!IsZoomed(root)&&!IsZoomed(other));
    // Reproduce the *modal* move/size loop, not just a single SetWindowPos.
    // Office/shell COM and sibling layouts must wait until it has unwound.
    for(auto host:{Host::Word,Host::Excel,Host::PowerPoint}){
        session->host=host;session->groupActives[1]=source->id;session->activeId=source->id;
        GetWindowRect(other,&oldRect);taskbar->operations.clear();
        auto peerStyle=GetWindowLongPtrW(other,GWL_EXSTYLE);auto peerVisible=IsWindowVisible(other);
        SendMessageW(root,WM_ENTERSIZEMOVE,0,0);
        COLORREF maskColor=0;BYTE maskAlpha=255;DWORD maskFlags=0;
        assert(session->windowMasks.size()==1&&session->maskSource==root);
        assert(GetLayeredWindowAttributes(other,&maskColor,&maskAlpha,&maskFlags)&&maskAlpha==0&&maskFlags==LWA_ALPHA);
        assert(IsWindowVisible(other)==peerVisible&&!(GetWindowLongPtrW(root,GWL_EXSTYLE)&WS_EX_LAYERED));
        for(int i=0;i<120;i++){
            SetWindowPos(root,nullptr,180+i,190,620+i%30,420+i%20,SWP_NOACTIVATE|SWP_NOZORDER);
            session->processWindowLayout();assert(!session->refresh());
            GetWindowRect(other,&actual);assert(EqualRect(&oldRect,&actual));
        }
        assert(taskbar->operations.empty()&&session->windowFrameBusy());
        SendMessageW(root,WM_EXITSIZEMOVE,0,0);session->processWindowLayout();
        assert(!session->windowFrameBusy()&&!session->queuedLayoutRoot);
        assert(session->windowMasks.empty()&&!session->maskSource&&GetWindowLongPtrW(other,GWL_EXSTYLE)==peerStyle);
        GetWindowRect(root,&sourceRect);GetWindowRect(other,&actual);assert(EqualRect(&sourceRect,&actual));
        // The old commanded/unchanged branch generated a new REFRESH on
        // every pass. Stable geometry now schedules no further work.
        session->refreshPending=false;session->operatingRoot=root;
        for(int i=0;i<120;i++)session->rootLayoutChanged(root);
        assert(!session->refreshPending&&taskbar->operations.empty());session->operatingRoot=nullptr;
        // Nested Office callbacks must not reset an outer coordination guard.
        session->coordinatingWindows=true;session->syncWindowObservers();assert(session->coordinatingWindows);session->coordinatingWindows=false;
        SendMessageW(root,WM_ENTERSIZEMOVE,0,0);assert(session->windowMasks.size()==1);
        SetWindowPos(root,nullptr,1200,700,800,600,SWP_NOACTIVATE|SWP_NOZORDER);
        SendMessageW(root,WM_CANCELMODE,0,0);session->processWindowLayout();
        assert(!session->windowFrameBusy()&&!session->operatingRoot&&session->windowMasks.empty()&&GetWindowLongPtrW(other,GWL_EXSTYLE)==peerStyle);
        GetWindowRect(root,&sourceRect);GetWindowRect(other,&actual);assert(EqualRect(&sourceRect,&actual));
    }
    // Preserve a pre-existing layered window's exact color/alpha policy.
    auto peerStyle=GetWindowLongPtrW(other,GWL_EXSTYLE);
    SetWindowLongPtrW(other,GWL_EXSTYLE,peerStyle|WS_EX_LAYERED);
    assert(SetLayeredWindowAttributes(other,RGB(12,34,56),93,LWA_ALPHA|LWA_COLORKEY));
    SendMessageW(root,WM_ENTERSIZEMOVE,0,0);assert(session->windowMasks.size()==1);
    SendMessageW(root,WM_EXITSIZEMOVE,0,0);session->processWindowLayout();
    COLORREF restoredColor=0;BYTE restoredAlpha=0;DWORD restoredFlags=0;
    assert(GetLayeredWindowAttributes(other,&restoredColor,&restoredAlpha,&restoredFlags)&&restoredColor==RGB(12,34,56)&&restoredAlpha==93&&restoredFlags==(LWA_ALPHA|LWA_COLORKEY));
    SetWindowLongPtrW(other,GWL_EXSTYLE,peerStyle);
    // An interrupted transaction without capture recovers after inactivity.
    SendMessageW(root,WM_ENTERSIZEMOVE,0,0);assert(session->windowMasks.size()==1);
    session->maskActivity=GetTickCount64()-4000;session->processWindowLayout();
    assert(!session->windowFrameBusy()&&session->windowMasks.empty()&&GetWindowLongPtrW(other,GWL_EXSTYLE)==peerStyle);
    target->independent=true;target->groupId=0;GetWindowRect(other,&oldRect);
    SendMessageW(root,WM_ENTERSIZEMOVE,0,0);assert(session->windowMasks.empty());SendMessageW(root,WM_EXITSIZEMOVE,0,0);session->processWindowLayout();
    SetWindowPos(root,nullptr,220,230,580,400,SWP_NOACTIVATE|SWP_NOZORDER);session->processWindowLayout();GetWindowRect(other,&actual);assert(EqualRect(&oldRect,&actual));
    target->independent=false;target->groupId=2;
    SendMessageW(root,WM_ENTERSIZEMOVE,0,0);assert(session->windowMasks.empty());SendMessageW(root,WM_EXITSIZEMOVE,0,0);session->processWindowLayout();
    SetWindowPos(root,nullptr,240,250,600,410,SWP_NOACTIVATE|SWP_NOZORDER);session->processWindowLayout();GetWindowRect(other,&actual);assert(EqualRect(&oldRect,&actual));
    target->groupId=1;session->settings.group=false;
    SetWindowPos(root,nullptr,260,270,610,420,SWP_NOACTIVATE|SWP_NOZORDER);session->processWindowLayout();GetWindowRect(other,&actual);assert(EqualRect(&oldRect,&actual));
    session->settings.group=true;SendMessageW(root,WM_ENTERSIZEMOVE,0,0);assert(session->windowMasks.size()==1);
    session->detachWindowObservers();assert(session->rootObservers.empty()&&session->windowMasks.empty()&&GetWindowLongPtrW(other,GWL_EXSTYLE)==peerStyle);
    assert(!session->inputTraceAvailable());
    session.reset();app.reset();DestroyWindow(other);DestroyWindow(root);CoUninitialize();
    std::cout<<"Tab slot geometry, restoration, independent/group boundaries, pane guards and OLE UI ownership passed.\n";
}
