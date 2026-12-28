#include "model.h"
#include "layout.h"
#include "window-layout.h"
#include "tab-color.h"
#include "excel-input.h"
#include "tab-menu.h"
#include "tab-order.h"
#include "rename-transition.h"
#include <msopc.h>
#include <xmllite.h>
#include <cstring>
#include <iterator>

#pragma comment(lib, "xmllite.lib")

// Compact only the task pane reached through our own ActiveX ancestry. Office
// draws the title inside its client area. A separate root child renders in the
// reserved strip, while only our own task-pane frame is hidden.
class PaneChrome {
    HWND frame=nullptr;
    Ptr<ITabBinding> control;
    bool side=false;
    static LRESULT CALLBACK proc(HWND w,UINT m,WPARAM a,LPARAM b,UINT_PTR,DWORD_PTR data){
        auto self=(PaneChrome*)data;
        auto keep=self->control;
        // Office may show its reserve frame while rebuilding a document view.
        // Keep that frame hidden before the show is committed, rather than
        // showing its title chrome and immediately hiding it again.
        if(m==WM_WINDOWPOSCHANGING&&keep&&keep->NativeWindow()!=keep->OleWindow()&&windowlayout::reserveFrame(w,keep->OleWindow(),GetAncestor(keep->NativeWindow(),GA_ROOT),true,self->side)){
            auto pos=(WINDOWPOS*)b;
            if(pos->flags&SWP_SHOWWINDOW)pos->flags=(pos->flags&~SWP_SHOWWINDOW)|SWP_HIDEWINDOW;
        }
        if(m==WM_NCDESTROY){RemoveWindowSubclass(w,proc,110);self->frame=nullptr;if(keep)keep->Mount(nullptr);}
        else if((m==WM_SIZE||m==WM_WINDOWPOSCHANGED)&&keep)keep->Mount(w);
        return DefSubclassProc(w,m,a,b);
    }
public:
    ~PaneChrome(){detach();}
    bool mounted()const{return frame&&IsWindow(frame)&&control&&windowlayout::reserveFrame(frame,control->OleWindow(),GetAncestor(control->NativeWindow(),GA_ROOT),true,side);}
    HWND window()const{return frame;}
    bool attach(ITabBinding* binding,bool sideDock){
        HWND h=windowlayout::paneFrame(binding->OleWindow(),GetAncestor(binding->NativeWindow(),GA_ROOT));
        if(!h||!windowlayout::reserveFrame(h,binding->OleWindow(),GetAncestor(binding->NativeWindow(),GA_ROOT),false,sideDock)){log(L"chrome.frameRejected");return false;}
        if(!SetWindowSubclass(h,proc,110,(DWORD_PTR)this)){log(L"chrome.subclassFailed",HRESULT_FROM_WIN32(GetLastError()));return false;}
        side=sideDock;control=Ptr<ITabBinding>(binding);frame=h;
        if(!control->Mount(h)){log(L"chrome.mountFailed");detach();return false;}
        log(L"chrome.compactMounted");return true;
    }
    void layout(){if(frame&&control)control->Mount(frame);}
    void detach(bool unmount=true){if(frame&&IsWindow(frame)){RemoveWindowSubclass(frame,proc,110);if(control&&unmount)control->Unmount();}frame=nullptr;control.reset();}
};

namespace {
constexpr UINT REFRESH=WM_APP+110;
constexpr UINT NATIVE_CLOSE=WM_APP+111;
constexpr UINT FRAME_CLOSE=WM_APP+112;
constexpr UINT NEW_DOCUMENT=WM_APP+113;
constexpr UINT TAB_SHORTCUT=WM_APP+114;
constexpr UINT SIDEBAR_LAYOUT=WM_APP+115;
constexpr UINT_PTR SIDEBAR_HOVER_TIMER=7;
LRESULT CALLBACK sessionProc(HWND w,UINT m,WPARAM a,LPARAM b){
    auto s=(Session*)GetWindowLongPtrW(w,GWLP_USERDATA);
    if(s&&m==WM_TIMER&&a==6){try{auto keep=s->shared_from_this();if(s->mixed&&!s->stopped)s->mixed->tick(*s);}catch(...){log(L"mixed.tick.failed",E_FAIL);}return 0;}
    if(m==WM_TIMER&&a==1&&s&&!s->windowFrameBusy()&&!s->coordinatingWindows)runtimelog::recorder().flush();
    if(m==WM_NCCREATE){s=(Session*)((CREATESTRUCTW*)b)->lpCreateParams;SetWindowLongPtrW(w,GWLP_USERDATA,(LONG_PTR)s);}
    if(s&&m==FRAME_CLOSE){auto keep=s->shared_from_this();s->processFrameClose();return 0;}
    if(s&&m==NATIVE_CLOSE){auto keep=s->shared_from_this();s->nativeClose();return 0;}
    if(s&&m==TAB_SHORTCUT){
        try{auto keep=s->shared_from_this();s->processTabShortcut(reinterpret_cast<HWND>(b),(int)a);}
        catch(...){log(L"session.shortcut.exception",E_FAIL);}
        return 0;
    }
    if(s&&m==WM_TIMER&&a==SIDEBAR_HOVER_TIMER){
        try{auto keep=s->shared_from_this();s->updateSidebarHover();}
        catch(...){log(L"session.sidebarHover.exception",E_FAIL);}
        return 0;
    }
    if(s&&m==SIDEBAR_LAYOUT){
        auto keep=s->shared_from_this();
        s->sidebarLayoutPending=false;
        if(s->refreshing||s->executing||s->windowFrameBusy())s->defer();
        else try{s->syncPanes();s->redraw();}catch(...){s->defer();}
        return 0;
    }
    if(s&&(m==NEW_DOCUMENT||(m==WM_TIMER&&a==5))){try{auto keep=s->shared_from_this();s->processCreate();}catch(...){log(L"session.create.exception",E_FAIL);}return 0;}
    if(s&&m==WM_TIMER&&a==3){auto keep=s->shared_from_this();s->nativeClose();return 0;}
    if(s&&m==WM_TIMER&&a==4){try{auto keep=s->shared_from_this();s->processWindowLayout();}catch(...){log(L"session.layout.exception",E_FAIL);}return 0;}
    if(s&&(m==WM_TIMER||m==REFRESH)){if(m==REFRESH)s->refreshPending=false;if(m==WM_TIMER&&a==2)KillTimer(w,2);try{auto keep=s->shared_from_this();if(s->windowFrameBusy()||s->coordinatingWindows){SetTimer(w,2,80,nullptr);return 0;}if(s->refresh()){s->finishClose();s->processVisualSession();}else if((s->executing||s->refreshing)&&m==WM_TIMER&&a==2)SetTimer(w,2,20,nullptr);}catch(...){log(L"session.refresh.exception",E_FAIL);}return 0;}
    return DefWindowProcW(w,m,a,b);
}
struct Flag {bool& value;explicit Flag(bool& x):value(x){value=true;}~Flag(){value=false;}};
bool valid(HWND h){DWORD pid=0;GetWindowThreadProcessId(h,&pid);return h&&IsWindow(h)&&pid==GetCurrentProcessId();}
std::wstring hostName(Host h){return h==Host::Word?L"Word":h==Host::Excel?L"Excel":L"PowerPoint";}
}
Session::Session(IDispatch* application,const std::wstring& root):app(application),storageRoot(root.empty()?dataDir():root){
    std::wstring name=call(app.get(),L"Name").str();
    if(name.find(L"Excel")!=std::wstring::npos)host=Host::Excel;
    else if(name.find(L"PowerPoint")!=std::wstring::npos)host=Host::PowerPoint;
    else if(name.find(L"Word")!=std::wstring::npos)host=Host::Word;
    else throw ComError(E_NOTIMPL,L"Unsupported Office host");
    settings.root=storageRoot;settings.load();pollTheme(true);settingsStamp=storage::Store(storageRoot).stamp(L"settings.ini");
    visualGroups.refresh(storage::Store(storageRoot));
}
Session::~Session(){stop();}
void Session::start(){
    if(timer||stopped)return;
    runtimelog::recorder().configure(storageRoot,(int)host);
    auto officeBuild=prop(app.get(),L"Build");auto buildParts=runtimelog::officeBuild(officeBuild.str(),officeBuild.number(-1));
    logEvent(L"session.context",{{"bits",sizeof(void*)*8},{"officeMajor",wcstol(prop(app.get(),L"Version").str().c_str(),nullptr,10)},{"officeBuild",buildParts.first},{"officeRevision",buildParts.second}});
    WNDCLASSEXW c{sizeof(c)};c.lpfnWndProc=sessionProc;c.hInstance=module;c.lpszClassName=L"openOfficetab.Session";RegisterClassExW(&c);
    timer=CreateWindowExW(0,c.lpszClassName,L"",0,0,0,0,0,HWND_MESSAGE,nullptr,module,this);
    if(!timer)throw ComError(HRESULT_FROM_WIN32(GetLastError()),L"SessionWindow");
    IID events;CLSIDFromString(host==Host::Word?L"{00020A01-0000-0000-C000-000000000046}":host==Host::Excel?L"{00024413-0000-0000-C000-000000000046}":L"{914934C2-5A91-11CF-8700-00AA0060263B}",&events);
    auto cp=app.as<IConnectionPointContainer>();
    if(cp&&SUCCEEDED(cp->FindConnectionPoint(events,connection.out()))){sink=Ptr<EventSink>(new EventSink(this,events),false);HRESULT hr=connection->Advise(sink.get(),&cookie);if(FAILED(hr)){connection.reset();sink.reset();log(L"events.advise.failed",hr);}else log(L"events.connected");}
    HRESULT hr=CoCreateInstance(CLSID_TaskbarList,nullptr,CLSCTX_INPROC_SERVER,IID_ITaskbarList,(void**)taskbar.out());if(SUCCEEDED(hr)&&FAILED(taskbar->HrInit()))taskbar.reset();
    mixed=std::make_unique<mixedoffice::Client>();SetTimer(timer,6,200,nullptr);
    SetTimer(timer,1,750,nullptr);defer();log(L"session.started");runtimelog::recorder().flush();
}
void Session::stop(){
    if(stopped)return;stopped=true;closeTabSearch();if(mixed)mixed->stop(*this);detachWindowObservers();
    try{flushPersistence(200);}catch(...){log(L"state.shutdown.flushFailed",E_FAIL);}
    queuedNewDocument=false;
    pendingVisualDocument.reset();
    if(timer){KillTimer(timer,1);KillTimer(timer,2);KillTimer(timer,5);KillTimer(timer,6);DestroyWindow(timer);timer=nullptr;}
    if(sink)sink->detach();if(connection&&cookie)connection->Unadvise(cookie);cookie=0;connection.reset();sink.reset();
    restore();
    for(auto& p:panes){if(p.control)p.control->Bind(nullptr,nullptr);p.chrome.reset();if(p.control)p.control->Unmount();try{call(p.office.get(),L"Delete",DISPATCH_METHOD);}catch(...){}}
    panes.clear();views.clear();factory.reset();ribbon.reset();app.reset();taskbar.reset();log(L"session.stopped");runtimelog::recorder().flush();
}
void Session::defer(){if(timer&&!stopped&&!refreshPending){refreshPending=true;if(!PostMessageW(timer,REFRESH,0,0))refreshPending=false;}}
void Session::bindFactory(IDispatch* f){factory=Ptr<IDispatch>(f);log(L"factory.available");defer();}
void Session::event(DISPID id,DISPPARAMS* params){
    logEvent(L"office.event",{{"dispid",id},{"activeId",(long long)activeId},{"frameBusy",windowFrameBusy()},{"executing",executing},{"refreshing",refreshing}});
    if(!stopped&&params&&params->cArgs&&((host==Host::Word&&id==11&&params->cArgs>=2)||(host==Host::Excel&&id==2911&&params->cArgs>=2)||(host==Host::PowerPoint&&(id==2005||id==2031)))){
        UINT index=(host==Host::Word||host==Host::Excel)?1:0;Var document;VariantCopyInd(&document.v,&params->rgvarg[index]);auto object=document.disp();
        auto path=prop(object.get(),L"Path").str().empty()?L"":prop(object.get(),L"FullName").str();
        if(!path.empty())for(auto& view:views)if(object&&object.as<IUnknown>().get()==view->document.as<IUnknown>().get()){
            auto old=view->path;view->path=path;initializePreference(*view,false,old);initializeVisualKey(*view,old);}
    }
    if(host==Host::PowerPoint&&id==2031&&params&&params->cArgs){
        Var value;VariantCopyInd(&value.v,&params->rgvarg[0]);auto closing=value.disp();
        for(auto& view:views)if(closing&&closing.as<IUnknown>().get()==view->document.as<IUnknown>().get()){rememberClosed(view->path);break;}
    }
    if(host==Host::PowerPoint&&id==2004&&pendingCloseId&&params&&params->cArgs){
        Var value;VariantCopyInd(&value.v,&params->rgvarg[0]);auto closing=value.disp();auto target=find(pendingCloseId);
        if(target&&closing&&closing.as<IUnknown>().get()==target->document.as<IUnknown>().get())pendingCloseAccepted=true;
    }
    if(stopped)return;
    // WindowActivate precedes completion of Word's Ribbon transfer. Creating
    // CTPs or resizing roots here can strand its NetUI content in a hidden
    // parking pane, including the custom caption. Let Office finish the event.
    defer();
}
std::shared_ptr<View> Session::find(unsigned long long id)const{for(auto& v:views)if(v->id==id)return v;return mixed?mixed->remote(id):nullptr;}
unsigned Session::groupForWindow(HWND root)const{
    if(root)root=GetAncestor(root,GA_ROOT);for(auto& v:views)if(v->hwnd==root)return v->groupId;return currentGroup();
}
unsigned Session::currentGroup()const{auto v=find(activeId);return v?v->groupId:1;}
std::vector<std::shared_ptr<View>> Session::rawTabViews(HWND root)const{
    std::vector<std::shared_ptr<View>> mixedViews;if(mixed&&root&&mixed->members(*this,root,mixedViews))return mixedViews;
    unsigned group=root?groupForWindow(root):0;
    std::vector<std::shared_ptr<View>> result;for(auto& v:views)if(!v->independent&&(!root||v->groupId==group))result.push_back(v);
    return result;
}
unsigned long long Session::activeTabId(HWND root)const{
    unsigned group=root?groupForWindow(root):currentGroup();
    auto it=groupActives.find(group);auto current=it==groupActives.end()?nullptr:find(it->second);
    if(current&&!current->independent&&current->groupId==group)return current->id;
    for(auto& v:views)if(!v->independent&&v->groupId==group)return v->id;return 0;
}
unsigned long long Session::displayedTabId(HWND root)const{
    // Each SDI root renders its own document even while Office's global
    // ActiveWindow or the group's taskbar selection is catching up.
    if(root)root=GetAncestor(root,GA_ROOT);
    for(auto& v:views)if(root&&v->hwnd==root&&!v->independent)return v->id;
    return activeTabId(root);
}
void Session::setActiveView(unsigned long long id){
    auto previous=activeId;bool changed=activeId!=id;activeId=id;
    auto view=find(id);
    if(view&&!view->independent){
        auto selected=groupActives.find(view->groupId);
        changed=changed||selected==groupActives.end()||selected->second!=id;
        groupActiveId=id;groupActives[view->groupId]=id;
    }
    // Layout can commit the selection before the next refresh reads it.
    // Invalidate here, rather than comparing that already-updated cache later.
    if(changed){diagnostic::Scope cause(runtimelog::traceContext.origin?runtimelog::traceContext.origin:diagnostic::Refresh);logEvent(L"selection.commit",{{"previousId",(long long)previous},{"activeId",(long long)id},{"group",view?view->groupId:0},{"hwnd",view?(long long)(UINT_PTR)view->hwnd:0}});if(windowFrameBusy())diagnosticSnapshot(2);redraw();}
}
void Session::cancelLayoutDiagnostic(int reason){
    if(queuedLayoutId)logEvent(L"layout.cancel",{{"layoutId",queuedLayoutId},{"reason",reason},{"requestTrace",queuedLayoutTrace},{"hwnd",diagnostic::window(queuedLayoutRoot)}});
    queuedLayoutId=0;queuedLayoutTrace=0;
}
void Session::diagnosticSnapshot(int reason){
    if(!snapshotDiagnosticGate.take(GetTickCount64(),1000))return;
    logEvent(L"state.snapshot",{{"reason",reason},{"activeId",(long long)activeId},{"foregroundHwnd",diagnostic::window(GetForegroundWindow())},{"activeHwnd",diagnostic::window(GetActiveWindow())},{"viewCount",(long long)views.size()},{"layoutId",queuedLayoutId},{"sizingHwnd",diagnostic::window(sizingRoot)},{"operatingHwnd",diagnostic::window(operatingRoot)},{"frameBusy",windowFrameBusy()},{"suppressed",snapshotDiagnosticGate.drain()},{"truncated",views.size()>32}});
    size_t count=0;for(auto& v:views){if(count++>=32)break;logEvent(L"state.view",{{"reason",reason},{"viewId",(long long)v->id},{"hwnd",diagnostic::window(v->hwnd)},{"group",v->groupId},{"selectedId",(long long)displayedTabId(v->hwnd)},{"groupSelectedId",(long long)activeTabId(v->hwnd)},{"visible",IsWindowVisible(v->hwnd)!=FALSE},{"enabled",IsWindowEnabled(v->hwnd)!=FALSE},{"minimized",IsIconic(v->hwnd)!=FALSE},{"masked",windowMasks.count(v->hwnd)!=0}});}
}
bool Session::showTabs(HWND root)const{
    for(auto& v:views)if(v->hwnd==root)return settings.visible&&!v->independent&&(!settings.autoHide||tabViews(root).size()>1);
    return false;
}
bool Session::setIndependent(unsigned long long id,bool independent){
    logEvent(L"group.independent.request",{{"viewId",(long long)id},{"independent",independent}});
    auto v=find(id);if(!v)return false;return moveToGroup(id,independent?0:v->lastGroupId);
}
bool Session::moveToGroup(unsigned long long id,unsigned group){
    logEvent(L"group.move.request",{{"viewId",(long long)id},{"group",group}});
    auto keep=shared_from_this();if(stopped||executing||refreshing)return false;
    auto v=find(id);if(!v||!valid(v->hwnd)||v->mixedGroup)return false;
    if(v->groupId==group)return true;
    if(group>=nextGroupId)return false;
    restoreWindowMasks();
    std::shared_ptr<View> destination;
    for(auto& candidate:views)if(candidate->groupId==group&&group&&candidate->id!=id){destination=candidate;if(candidate->id==activeTabId(candidate->hwnd))break;}
    try{
        Flag busy(executing);
        restoreView(*v);if(v->groupId)v->lastGroupId=v->groupId;
        v->groupId=group;v->independent=group==0;
        if(group){groupActiveId=id;groupActives[group]=id;v->lastGroupId=group;}
        else if(groupActiveId==id)groupActiveId=0;
        if(destination&&valid(destination->hwnd)&&IsWindowEnabled(destination->hwnd)){
            WINDOWPLACEMENT desired{sizeof(desired)};RECT bounds{};
            if(windowlayout::capture(destination->hwnd,desired,bounds)&&!windowlayout::minimized(desired)&&windowlayout::capture(v->hwnd,v->original,v->originalBounds)){
                if(windowlayout::apply(v->hwnd,desired,bounds)){v->moved=true;windowlayout::capture(v->hwnd,v->applied,v->appliedBounds);}}
        }
        // Keep the original Office document, including unsaved edits. Only
        // membership, the reserved strip and grouping behavior are changed.
        persistView(*v);syncPanes();updateTaskbar();redraw();
        call(v->window.get(),L"Activate",DISPATCH_METHOD);
    }catch(const ComError& e){report(e);}
    refresh();auto actual=find(id);return actual&&actual->groupId==group;
}
bool Session::refresh(){
    if(stopped||refreshing||executing||coordinatingWindows||windowFrameBusy()||!app)return false;
    if(excelEditing())return false;
    Flag busy(refreshing);
    try{
        // Enumeration is transactional: a rejected/partial Office call must not remove live tabs.
        if(host==Host::Excel&&!prop(app.get(),L"Ready").boolean(false))return false;
        pollPersistence();
        // A hidden workbook or another editing view is not a closed document.
        std::set<std::wstring> openPaths;
        auto documents=call(app.get(),host==Host::Word?L"Documents":host==Host::Excel?L"Workbooks":L"Presentations").disp();
        long documentCount=call(documents.get(),L"Count").number();
        for(long i=1;i<=documentCount;i++){auto document=item(documents.get(),i);if(!call(document.get(),L"Path").str().empty())openPaths.insert(storage::normalize(call(document.get(),L"FullName").str()));}
        auto handle=[&](IDispatch* window)->HWND{
            if(host!=Host::PowerPoint)return (HWND)(UINT_PTR)(DWORD)call(window,L"Hwnd").number();
            auto identity=Ptr<IDispatch>(window).as<IUnknown>();
            for(auto& old:views)if(old->identity.get()==identity.get()&&valid(old->hwnd))return old->hwnd;
            return nullptr;
        };
        std::vector<std::shared_ptr<View>> discovered;
        auto append=[&](Ptr<IDispatch> win,Ptr<IDispatch> doc){
            HWND h=handle(win.get());
            if(!valid(h)&&host!=Host::PowerPoint)return;
            auto ident=win.as<IUnknown>();if(!ident)return;
            std::shared_ptr<View> v;
            // Excel may expose a fresh Window COM wrapper on every enumeration.
            // The process-local top-level HWND identifies a live Office view.
            for(auto& old:views)if((h&&old->hwnd==h)||(host==Host::PowerPoint&&old->identity.get()==ident.get())){v=std::make_shared<View>(*old);break;}
            bool isNew=!v;std::wstring oldPath=v?v->path:L"";
            if(!v){v=std::make_shared<View>();v->id=nextId++;v->hwnd=h;v->identity=ident;GetWindowPlacement(h,&v->original);
                if(pendingNewDocument&&GetTickCount64()-pendingNewSince>5000)pendingNewDocument=false;
                v->groupId=pendingNewDocument?newDocumentGroup:currentGroup();v->independent=v->groupId==0;v->lastGroupId=v->groupId?v->groupId:1;pendingNewDocument=false;}
            if(isNew)for(auto& parent:views)if(parent->mixedGroup&&v->groupId==parent->groupId){v->groupId=parent->mixedOriginalGroup;v->independent=parent->mixedOriginalIndependent;v->lastGroupId=v->groupId?v->groupId:1;break;}
            v->window=win;v->document=doc;v->title=call(doc.get(),L"Name").str();
            std::wstring caption=prop(win.get(),L"Caption").str();
            if(caption.find(L":")!=std::wstring::npos)v->title=caption;
            v->saved=call(doc.get(),L"Saved").boolean(true);v->readOnly=prop(doc.get(),L"ReadOnly").boolean();
            v->path=prop(doc.get(),L"Path").str().empty()?L"":prop(doc.get(),L"FullName").str();
            initializePreference(*v,isNew,oldPath);
            initializeVisualKey(*v,oldPath);
            if(isNew)logEvent(L"view.discovered",{{"viewId",(long long)v->id},{"hwnd",(long long)(UINT_PTR)v->hwnd},{"group",v->groupId},{"saved",v->saved},{"readOnly",v->readOnly},{"hasPath",!v->path.empty()},{"dpi",dpi(v->hwnd)}});
            if(std::none_of(discovered.begin(),discovered.end(),[&](auto& x){return (h&&x->hwnd==h)||x->identity.get()==ident.get();}))discovered.push_back(v);
        };
        if(host==Host::Excel){
            auto books=call(app.get(),L"Workbooks").disp();long n=call(books.get(),L"Count").number();
            for(long i=1;i<=n;i++){auto doc=item(books.get(),i);auto windows=call(doc.get(),L"Windows").disp();long k=call(windows.get(),L"Count").number();for(long j=1;j<=k;j++){auto win=item(windows.get(),j);if(call(win.get(),L"Visible").boolean())append(win,doc);}}
        }else{
            auto windows=call(app.get(),L"Windows").disp();long n=call(windows.get(),L"Count").number();
            for(long i=1;i<=n;i++){auto win=item(windows.get(),i);auto doc=call(win.get(),host==Host::Word?L"Document":L"Presentation").disp();if(doc)append(win,doc);}
        }
        // Read the active window before committing removals or a new snapshot.
        // A busy/temporarily unmapped ActiveWindow is unknown, not "no document".
        int previousAgreement=activeWindowMatchesNative;unsigned long long comId=0;
        unsigned long long found=0;lastActiveWindowQuerySucceeded=false;activeWindowMatchesNative=-1;
        if(!discovered.empty()){
            auto active=call(app.get(),L"ActiveWindow").disp();
            if(!active)throw ComError(E_PENDING,L"ActiveWindow.unavailable");
            HWND activeWindow=handle(active.get());auto activeIdentity=active.as<IUnknown>();
            for(auto& v:discovered)if((activeWindow&&v->hwnd==activeWindow)||(host==Host::PowerPoint&&v->identity.get()==activeIdentity.get()))found=v->id;
            if(!found)throw ComError(E_PENDING,L"ActiveWindow.unmapped");comId=found;
            // COM activation can finish before its SDI frame reaches the front.
            // Do not publish the requested file as selected over another file's
            // still-active native frame. External activation will queue a retry.
            HWND native=GetAncestor(GetForegroundWindow(),GA_ROOT);
            auto visible=std::find_if(discovered.begin(),discovered.end(),[&](auto& v){return v->hwnd&&v->hwnd==native;});
            if(visible==discovered.end()){
                native=GetAncestor(GetActiveWindow(),GA_ROOT);
                visible=std::find_if(discovered.begin(),discovered.end(),[&](auto& v){return v->hwnd&&v->hwnd==native;});
            }
            if(visible!=discovered.end()&&!IsIconic((*visible)->hwnd)){
                activeWindowMatchesNative=(*visible)->id==found?1:0;
                found=(*visible)->id;
            }
        }
        lastActiveWindowQuerySucceeded=true;
        if(activeWindowMatchesNative==0)diagnosticSnapshot(1);
        if(previousAgreement!=activeWindowMatchesNative||activeWindowMatchesNative==0)logEvent(L"selection.observed",{{"comId",(long long)comId},{"nativeId",(long long)found},{"agreement",activeWindowMatchesNative},{"viewCount",(long long)discovered.size()}});
        // Preserve the displayed order, independent of Office's changing collection indexes.
        std::vector<std::shared_ptr<View>> ordered;
        for(auto& v:views){auto it=std::find_if(discovered.begin(),discovered.end(),[&](auto& x){return v->id==x->id;});if(it!=discovered.end())ordered.push_back(*it);else{logEvent(L"view.removed",{{"viewId",(long long)v->id},{"hwnd",(long long)(UINT_PTR)v->hwnd}});if(!v->path.empty()&&!openPaths.count(storage::normalize(v->path)))rememberClosed(v->path);restoreView(*v);}}
        for(auto& v:discovered)if(std::none_of(ordered.begin(),ordered.end(),[&](auto& x){return x->id==v->id;}))ordered.push_back(v);
        bool visualChanged=views.size()!=ordered.size();
        for(size_t i=0;!visualChanged&&i<views.size();i++){
            auto& a=views[i];auto& b=ordered[i];
            visualChanged=a->id!=b->id||a->title!=b->title||a->saved!=b->saved||a->readOnly!=b->readOnly||a->locked!=b->locked||a->independent!=b->independent||a->groupId!=b->groupId;
        }
        views=std::move(ordered);
        auto candidate=find(found);
        if(settings.group&&candidate&&!candidate->independent){
            auto members=tabViews(candidate->hwnd);bool allMinimized=!members.empty()&&std::all_of(members.begin(),members.end(),[](auto& v){return IsIconic(v->hwnd)!=FALSE;});
            auto previous=find(activeTabId(candidate->hwnd));if(allMinimized&&previous)found=previous->id;
        }
        setActiveView(found);
        refreshWordWorkspace();
        syncPanes();syncWindowObservers();updateTaskbar();if(visualChanged)redraw();failures=0;return true;
    }catch(const ComError& e){lastError=e.hr;lastOperation=L"refresh.rejected";if(++failures==1||failures%80==0)log((L"refresh.rejected."+e.where).c_str(),e.hr);return false;}
    catch(...){log(L"refresh.exception",E_FAIL);return false;}
}
void Session::syncPanes(){
    if(!factory||stopped)return;
    const bool side=tablayout::sideDock(settings.position);
    const bool collapsed=side&&sidebarCollapsed,autoReveal=collapsed&&settings.sidebarEdgeReveal;
    if(timer){
        if(autoReveal)SetTimer(timer,SIDEBAR_HOVER_TIMER,32,nullptr);
        else{KillTimer(timer,SIDEBAR_HOVER_TIMER);sidebarRevealRoot=sidebarHoverRoot=nullptr;sidebarHoverSince=0;}
    }
    const wchar_t* extent=side?L"Width":L"Height";
    for(auto it=panes.begin();it!=panes.end();){
        const bool hasView=static_cast<bool>(find(it->viewId));
        if(hasView&&it->dockPosition==settings.position){++it;continue;}
        if(hasView){
            // A visible, locked Office pane can keep its old dock even after the
            // position property is set. Create the replacement in the new dock.
            try{call(it->office.get(),L"Delete",DISPATCH_METHOD);}
            catch(const ComError& e){log(L"pane.redock.failed",e.hr);++it;continue;}
        }
        it->chrome.reset();
        if(it->control){it->control->Unmount();it->control->Bind(nullptr,nullptr);}
        if(!hasView)try{call(it->office.get(),L"Delete",DISPATCH_METHOD);}catch(...){}
        it=panes.erase(it);
    }
    for(auto& v:views){
        auto it=std::find_if(panes.begin(),panes.end(),[&](auto& p){return p.viewId==v->id;});
        if(it==panes.end()){
            if(valid(v->hwnd)&&windowlayout::ribbonInitializing(v->hwnd)){
                SetTimer(timer,2,50,nullptr);continue;
            }
            try{
                Pane p;p.viewId=v->id;
                p.office=call(factory.get(),L"CreateCTP",DISPATCH_METHOD,{Var(std::wstring(L"openOfficetab.Tabs")),Var(std::wstring(L"  ")),Var(v->window.get())}).disp();
                if(!p.office)throw ComError(E_NOINTERFACE,L"CreateCTP");
                auto content=call(p.office.get(),L"ContentControl").disp();p.control=content.as<ITabBinding>();
                if(!p.control)throw ComError(E_NOINTERFACE,L"TabBinding");
                p.control->Bind(this,v->hwnd);put(p.office.get(),L"DockPosition",Var((long)settings.position));
                p.dockPosition=settings.position;
                put(p.office.get(),L"DockPositionRestrict",Var(1L));
                p.requestedExtent=MulDiv(side?currentSidebarWidth():tablayout::rowHeight,dpi(v->hwnd),96);
                put(p.office.get(),extent,Var(p.requestedExtent));
                panes.push_back(std::move(p));log(L"pane.created");it=panes.end()-1;
            }catch(const ComError& e){log(L"pane.create.failed",e.hr);continue;}
        }
        try{
            if(it->dockPosition!=settings.position)continue;
            const bool show=showTabs(v->hwnd),reserve=show&&(!collapsed||(host==Host::PowerPoint&&!valid(v->hwnd)));
            if(collapsed&&it->chrome){it->chrome->detach(false);it->chrome.reset();}
            if(prop(it->office.get(),L"Visible").boolean()!=reserve)put(it->office.get(),L"Visible",Var(reserve));
            // PowerPoint does not expose DocumentWindow.Hwnd. CreateCTP binds
            // this exact COM window; its own OLE ancestry gives an unambiguous
            // root without caption matching or touching another add-in's pane.
            if(host==Host::PowerPoint&&!valid(v->hwnd)){
                HWND root=GetAncestor(it->control->OleWindow(),GA_ROOT);
                if(valid(root)){v->hwnd=root;GetWindowPlacement(root,&v->original);it->control->Bind(this,root);}
            }
            if(collapsed){
                it->sidebarOpening=false;
                const bool flyout=autoReveal&&sidebarRevealRoot==v->hwnd;
                if(!show||(autoReveal&&!flyout)||!it->control->MountSidebarOverlay(flyout,flyout))
                    it->control->HideSidebarOverlay(show&&autoReveal&&!flyout);
                continue;
            }
            // Height includes Office's title chrome, and is in pixels. Measure the actual
            // ActiveX content after showing instead of assuming a fixed chrome height.
            HWND control=it->control->NativeWindow();
            if(it->chrome&&!it->chrome->mounted()){it->chrome.reset();it->requestedExtent=0;}
            if(show&&control&&!it->chrome){auto chrome=std::make_shared<PaneChrome>();if(chrome->attach(it->control.get(),side)){it->chrome=chrome;it->requestedExtent=0;}}
            // OLE activation and Office's parent hierarchy arrive asynchronously.
            // Retry briefly during initialization; do not wait for the idle timer.
            if(show&&!it->chrome&&it->initAttempts<50){it->initAttempts++;SetTimer(timer,2,20,nullptr);}
            else if(it->chrome)it->initAttempts=0;
            if(!show||it->chrome||it->initAttempts>=50)it->sidebarOpening=false;
            if(show&&control){
                // OLE may be parked in a 50x50 host during Office activation.
                // Its transient width must not shrink the requested tab height.
                RECT bounds{};
                {windowlayout::PhysicalCoordinates physical;GetClientRect(v->hwnd,&bounds);}
                long desired=MulDiv(side?currentSidebarWidth():tablayout::rowHeight*tabRows(v->hwnd,bounds.right-bounds.left),dpi(v->hwnd),96);
                // Respect an Office minimum instead of repeatedly fighting it.
                if(it->requestedExtent!=desired){put(it->office.get(),extent,Var(desired));it->requestedExtent=desired;}
            }
            if(it->chrome)it->chrome->layout();
            HWND display=it->control->NativeWindow();bool displayReady=show&&(display==it->control->OleWindow()||it->sidebarOpening||(it->chrome&&it->chrome->mounted()));
            if(display&&((GetWindowLongPtrW(display,GWL_STYLE)&WS_VISIBLE)!=0)!=displayReady)diagnostic::show(display,displayReady?SW_SHOWNOACTIVATE:SW_HIDE);
        }catch(...){}
    }
}
void Session::redraw(){for(auto& p:panes)if(p.control){HWND h=p.control->NativeWindow();if(h)InvalidateRect(h,nullptr,FALSE);}}
void Session::toggleSidebar(){
    if(stopped||!tablayout::sideDock(settings.position))return;
    sidebarCollapsed=!sidebarCollapsed;
    sidebarRevealRoot=sidebarHoverRoot=nullptr;sidebarHoverSince=0;
    if(!sidebarCollapsed){
        const auto foreground=GetForegroundWindow();
        for(auto& pane:panes)if(pane.control){
            const auto view=find(pane.viewId);
            if(view&&view->hwnd==foreground&&showTabs(foreground)){
                // Paint the sidebar in place while Office restores the reserved column.
                pane.sidebarOpening=pane.control->MountSidebarOverlay(true,false);
                if(pane.sidebarOpening){
                    pane.initAttempts=0;
                    RedrawWindow(pane.control->NativeWindow(),nullptr,nullptr,RDW_INVALIDATE|RDW_UPDATENOW|RDW_ALLCHILDREN);
                }
                break;
            }
        }
    }
    requestSidebarLayout();
}
void Session::requestSidebarLayout(){
    if(stopped||sidebarLayoutPending)return;
    sidebarLayoutPending=timer&&PostMessageW(timer,SIDEBAR_LAYOUT,0,0)!=FALSE;
    if(!sidebarLayoutPending)defer();
}
void Session::updateSidebarHover(){
    if(stopped||refreshing||executing||frameDialogActive||windowFrameBusy()||
       !sidebarCollapsed||!settings.sidebarEdgeReveal||!tablayout::sideDock(settings.position))return;
    windowlayout::PhysicalCoordinates coordinates;
    const auto foreground=GetForegroundWindow();
    if(foreground&&foreground==tabSearchWindow()&&GetWindow(foreground,GW_OWNER)==sidebarRevealRoot)return;
    HWND wanted=nullptr;
    POINT mouse{};
    if(foreground&&IsWindowEnabled(foreground)&&showTabs(foreground)&&GetCursorPos(&mouse)){
        GUITHREADINFO input{sizeof(input)};
        GetGUIThreadInfo(GetCurrentThreadId(),&input);
        const bool interacting=input.hwndCapture||(input.flags&(GUI_INMENUMODE|GUI_INMOVESIZE|GUI_POPUPMENUMODE));
        const bool ownWindow=GetAncestor(WindowFromPoint(mouse),GA_ROOT)==foreground;
        if(ownWindow&&!interacting&&!(GetAsyncKeyState(VK_LBUTTON)&0x8000)){
            RECT bounds{};
            if(GetClientRect(foreground,&bounds)){
                MapWindowPoints(foreground,nullptr,(POINT*)&bounds,2);
                constexpr int revealEdgeDip=16;
                const int scale=dpi(foreground),edge=MulDiv(revealEdgeDip,scale,96);
                const bool atEdge=PtInRect(&bounds,mouse)&&(settings.position==0?mouse.x<bounds.left+edge:mouse.x>=bounds.right-edge);
                if(atEdge&&windowlayout::sidebarWorkArea(foreground,MulDiv(96,scale,96),bounds)){
                    MapWindowPoints(foreground,nullptr,(POINT*)&bounds,2);
                    if(PtInRect(&bounds,mouse)&&!excelEditing())wanted=foreground;
                }
            }
        }
        if(sidebarRevealRoot==foreground){
            for(const auto& pane:panes)if(pane.control){
                const auto display=pane.control->NativeWindow();
                RECT bounds{};
                if(display&&GetAncestor(display,GA_ROOT)==foreground&&IsWindowVisible(display)&&GetWindowRect(display,&bounds)&&
                   (interacting||(ownWindow&&PtInRect(&bounds,mouse)))){wanted=foreground;break;}
            }
        }
    }
    if(wanted==sidebarRevealRoot){sidebarHoverRoot=wanted;sidebarHoverSince=0;return;}
    const auto now=GetTickCount64();
    if(wanted!=sidebarHoverRoot||!sidebarHoverSince){sidebarHoverRoot=wanted;sidebarHoverSince=now;}
    if((sidebarRevealRoot&&sidebarRevealRoot!=foreground)||now-sidebarHoverSince>=(wanted?95:170)){
        const auto previous=sidebarRevealRoot;
        sidebarRevealRoot=wanted;sidebarHoverSince=0;
        for(auto& pane:panes)if(pane.control){
            const auto view=find(pane.viewId);
            if(!view)continue;
            if(view->hwnd==previous)pane.control->HideSidebarOverlay(previous==foreground);
            if(view->hwnd==wanted&&!pane.control->MountSidebarOverlay(true,true))sidebarRevealRoot=nullptr;
        }
    }
}
void Session::report(const ComError& e){lastError=e.hr;lastOperation=L"command.failed."+e.where;log((L"command.rejected."+e.where).c_str(),e.hr);if(FAILED(e.detail))log(L"command.officeException",e.detail);defer();}
void Session::align(const std::shared_ptr<View>& target,const std::shared_ptr<View>& source){
    if(!target||!source||target->independent||source->independent||target->groupId!=source->groupId||source->hwnd==target->hwnd||!valid(source->hwnd)||!valid(target->hwnd))return;
    if(!IsWindowEnabled(source->hwnd)||!IsWindowEnabled(target->hwnd))return;
    WINDOWPLACEMENT p{sizeof(p)};RECT bounds{};if(!windowlayout::capture(source->hwnd,p,bounds)||windowlayout::minimized(p)||windowlayout::sameSlot(target->hwnd,p,bounds))return;
    if(!target->moved&&!windowlayout::capture(target->hwnd,target->original,target->originalBounds))return;
    if(windowlayout::apply(target->hwnd,p,bounds)){target->moved=true;windowlayout::capture(target->hwnd,target->applied,target->appliedBounds);}
}
bool Session::excelEditing()const{
    if(host!=Host::Excel)return false;
    for(auto& view:views)if(valid(view->hwnd))return excelinput::editing(view->hwnd);
    return false;
}
bool Session::queueTabShortcut(HWND root,int shortcut,bool repeated){
    if(stopped||executing||refreshing||frameDialogActive||windowFrameBusy()||!timer)return false;
    const bool sidebar=shortcut&&shortcut==settings.shortcutSidebar&&tablayout::sideDock(settings.position)&&showTabs(root);
    if(!shortcut||(!sidebar&&shortcut!=settings.shortcutNext&&shortcut!=settings.shortcutPrevious&&shortcut!=settings.shortcutToggle&&shortcut!=settings.shortcutSearch))return false;
    if(GetForegroundWindow()!=root||!IsWindowEnabled(root))return false;
    if(std::none_of(views.begin(),views.end(),[root](const auto& view){return !view->independent&&view->hwnd==root;}))return false;
    if(host==Host::Excel&&excelinput::mode(root)!=0)return false;
    return repeated||PostMessageW(timer,TAB_SHORTCUT,shortcut,reinterpret_cast<LPARAM>(root))!=FALSE;
}
void Session::processTabShortcut(HWND root,int shortcut){
    if(stopped||executing||refreshing||frameDialogActive||windowFrameBusy()||GetForegroundWindow()!=root||!valid(root)||!IsWindowEnabled(root))return;
    if(host==Host::Excel&&excelinput::mode(root)!=0)return;
    if(!shortcut)return;
    auto selected=displayedTabId(root);
    if(!selected)return;
    if(shortcut==settings.shortcutToggle){toggleVisible();return;}
    if(shortcut==settings.shortcutSearch){searchTabs(root);return;}
    if(shortcut==settings.shortcutSidebar&&showTabs(root)){toggleSidebar();return;}
    if(!showTabs(root)||(shortcut!=settings.shortcutNext&&shortcut!=settings.shortcutPrevious))return;
    auto tabs=tabViews(root);
    if(tabs.size()<2)return;
    auto current=std::find_if(tabs.begin(),tabs.end(),[selected](const auto& view){return view->id==selected;});
    if(current==tabs.end())return;
    size_t index=static_cast<size_t>(current-tabs.begin());
    activate(tabs[(index+(shortcut==settings.shortcutNext?1:tabs.size()-1))%tabs.size()]->id,root);
}
void Session::activate(unsigned long long id,HWND owner){
    if(id&mixedoffice::remoteBit){
        if(mixed&&mixed->request(*this,id,mixedoffice::Activate,owner))if(auto target=find(id))expandVisualTab(*target);
        return;
    }
    diagnostic::Scope cause(diagnostic::Tab);
    logEvent(L"tab.activate.request",{{"viewId",(long long)id},{"activeId",(long long)activeId},{"frameBusy",windowFrameBusy()}});
    auto keep=shared_from_this();if(stopped||executing)return;auto target=find(id);if(!target)return;
    // Use the clicked bar's root, not the globally last active document: Windows
    // can expose another Office window while the previous pane is still visible.
    if(owner)owner=GetAncestor(owner,GA_ROOT);else owner=GetForegroundWindow();
    auto source=find(activeId);for(auto& v:views)if(v->hwnd==owner){source=v;break;}
    if(excelEditing()){
        restoreWindowMasks();
        if(source&&source->groupId==target->groupId&&excelinput::showReference(source->hwnd,target->hwnd)){
            setActiveView(target->id);lastOperation=L"excel.reference.switch";lastError=S_OK;defer();
        }
        return;
    }
    // An Office modal dialog can disable a root while COM still accepts its
    // Window.Activate. That cannot be treated as a completed document switch.
    if(!valid(target->hwnd)||!IsWindowEnabled(target->hwnd)||(source&&valid(source->hwnd)&&!IsWindowEnabled(source->hwnd))){defer();return;}
    restoreWindowMasks();
    try{Flag busy(executing);align(target,source);diagnostic::perform(diagnostic::ComActivate,target->hwnd,[&]{call(target->window.get(),L"Activate",DISPATCH_METHOD);return true;});align(target,source);
        // PowerPoint can change ActiveWindow without raising its SDI root.
        // Never raise a disabled root behind an Office modal dialog.
        if(valid(target->hwnd)&&IsWindowEnabled(target->hwnd)){
            // In PowerPoint, DocumentWindow.Activate alone can leave its SDI
            // frame inactive when all frames already share identical bounds.
            if(GetWindowThreadProcessId(target->hwnd,nullptr)==GetCurrentThreadId())diagnostic::active(target->hwnd);
            if(GetForegroundWindow()!=target->hwnd)diagnostic::foreground(target->hwnd);
            // A sibling's restore/activation callback may have raised it again.
            // Explicitly raise the requested SDI root, then recheck local focus.
            diagnostic::position(target->hwnd,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
            if(GetWindowThreadProcessId(target->hwnd,nullptr)==GetCurrentThreadId()&&GetActiveWindow()!=target->hwnd)diagnostic::active(target->hwnd);
        }
        // A deliberate tab selection supersedes an older, deferred restore
        // command from any group; an older group must not steal this selection.
        if(queuedLayoutRoot){cancelLayoutDiagnostic(2);queuedLayoutRoot=nullptr;queuedLayoutCommand=false;queuedLayoutMinimize=false;if(timer)KillTimer(timer,4);}
    }catch(const ComError& e){report(e);}
    refresh();auto current=find(id);
    if(current&&activeId==id)expandVisualTab(*current);
    if(current){HWND previous=operatingRoot;operatingRoot=current->hwnd;try{rootLayoutChanged(current->hwnd);}catch(...){operatingRoot=previous;throw;}operatingRoot=previous;}
}
bool Session::close(unsigned long long id,bool fromFrame){
    if(id&mixedoffice::remoteBit){if(mixed)mixed->request(*this,id,mixedoffice::Close,nullptr);return false;}
    logEvent(L"tab.close.request",{{"viewId",(long long)id},{"fromFrame",fromFrame}});
    auto keep=shared_from_this();if(stopped||executing||pendingCloseId)return false;auto v=find(id);if(!v||(v->locked&&!fromFrame))return false;
    if(host==Host::PowerPoint||(host==Host::Word&&fromFrame)){
        if(!valid(v->hwnd)||!timer)return false;
        pendingCloseId=id;pendingCloseAccepted=false;pendingCloseUntil=0;
        if(!PostMessageW(timer,NATIVE_CLOSE,0,0)){pendingCloseId=0;return false;}
        return true; // Accepted request; completion/cancellation occurs in the Office UI loop.
    }
    try{
        Flag busy(executing);
        if(host==Host::Word)call(v->window.get(),L"Close",DISPATCH_METHOD,{Var(-2L)}); // wdPromptToSaveChanges
        else if(host==Host::Excel)call(v->window.get(),L"Close",DISPATCH_METHOD);
    }catch(const ComError& e){pendingCloseId=0;pendingCloseAccepted=false;report(e);return false;}
    if(stopped)return true;
    if(!refresh()){defer();return pendingCloseAccepted;}
    if(find(id)){
        if(pendingCloseAccepted){defer();return true;}
        pendingCloseId=0;return false;
    }
    pendingCloseId=0;pendingCloseAccepted=false;quitIfEmpty();return true;
}
void Session::nativeClose(){
    if(stopped||!pendingCloseId)return;
    if(executing||refreshing){SetTimer(timer,3,20,nullptr);return;}
    KillTimer(timer,3);auto target=find(pendingCloseId);
    if(!target||!valid(target->hwnd)){refresh();finishClose();return;}
    try{
        Flag busy(executing);
        // A caption close already identifies the native Word frame. Its
        // cached Window COM wrapper can reject Close/Activate while Word is
        // rebuilding Windows; let Office handle its own WM_CLOSE and save UI.
        if(host!=Host::Word)diagnostic::perform(diagnostic::ComActivate,target->hwnd,[&]{call(target->window.get(),L"Activate",DISPATCH_METHOD);return true;});
        auto started=GetTickCount64();log(L"close.native.begin");
        SendMessageW(target->hwnd,WM_CLOSE,0,0);
        log((L"close.native.return.ms="+std::to_wstring(GetTickCount64()-started)).c_str());
    }catch(const ComError& e){report(e);pendingCloseId=0;pendingBatch.clear();frameBatch=false;return;}
    if(stopped)return;
    if(!refresh()){
        // Word's Windows collection can remain unavailable after its native
        // close returns. Do not lock caption input indefinitely or continue a
        // batch whose preceding close/cancellation cannot yet be confirmed.
        if(host==Host::Word){pendingCloseId=0;pendingCloseAccepted=false;pendingCloseUntil=0;pendingBatch.clear();frameBatch=false;log(L"close.word.refreshDeferred",lastError);}
        defer();return;
    }
    // PowerPoint may post the final close even from its UI loop. Keep the
    // cancellation observer alive until that native operation settles.
    pendingCloseUntil=GetTickCount64()+(host==Host::PowerPoint?1000:0);
    finishClose();defer();
}
void Session::finishClose(){
    if(stopped||executing||refreshing||!pendingCloseId)return;
    if(find(pendingCloseId)){
        if(!pendingCloseAccepted&&pendingCloseUntil&&GetTickCount64()>=pendingCloseUntil){pendingCloseId=0;pendingBatch.clear();frameBatch=false;}
        return;
    }
    pendingCloseId=0;pendingCloseAccepted=false;
    bool fromFrame=frameBatch;frameBatch=false;auto remaining=std::move(pendingBatch);pendingBatch.clear();
    if(views.empty())quitIfEmpty();
    if(!stopped&&!remaining.empty())batchClose(std::move(remaining),fromFrame);
}
void Session::quitIfEmpty(){
    if(stopped||executing||!app||!views.empty())return;
    try{
        auto docs=call(app.get(),host==Host::Word?L"Documents":host==Host::Excel?L"Workbooks":L"Presentations").disp();
        if(call(docs.get(),L"Count").number()!=0)return;
        auto protectedViews=call(app.get(),L"ProtectedViewWindows").disp();
        if(call(protectedViews.get(),L"Count").number()!=0)return;
        auto application=app;Flag busy(executing);lastOperation=L"close.last.quit";lastError=S_OK;
        if(host==Host::Word)call(application.get(),L"Quit",DISPATCH_METHOD,{Var(-2L)});
        else call(application.get(),L"Quit",DISPATCH_METHOD);
    }catch(const ComError& e){report(e);}
}
bool Session::save(unsigned long long id,bool saveAs){
    if(id&mixedoffice::remoteBit)return false;
    logEvent(L"document.save.request",{{"viewId",(long long)id},{"saveAs",saveAs}});
    auto keep=shared_from_this();if(stopped||executing)return false;auto v=find(id);if(!v||v->readOnly)return false;
    try{
        Flag busy(executing);call(v->window.get(),L"Activate",DISPATCH_METHOD);
        if(saveAs||v->path.empty()){
            auto bars=call(app.get(),L"CommandBars").disp();call(bars.get(),L"ExecuteMso",DISPATCH_METHOD,{Var(std::wstring(L"FileSaveAs"))});
        }else call(v->document.get(),L"Save",DISPATCH_METHOD);
    }catch(const ComError& e){report(e);return false;}
    if(!refresh())return false;auto actual=find(id);return actual&&actual->saved;
}
namespace {
enum class PresentationFormat { unknown, transitional, strict };

PresentationFormat presentationFormat(const std::wstring& path) {
    Ptr<IOpcFactory> factory;
    Ptr<IStream> archive;
    Ptr<IOpcPackage> package;
    Ptr<IOpcRelationshipSet> relationships;
    Ptr<IOpcPartSet> parts;
    if (FAILED(CoCreateInstance(__uuidof(OpcFactory), nullptr, CLSCTX_INPROC_SERVER,
            IID_PPV_ARGS(factory.out()))) ||
        FAILED(factory->CreateStreamOnFile(path.c_str(), OPC_STREAM_IO_READ, nullptr,
            FILE_ATTRIBUTE_NORMAL, archive.out())) ||
        FAILED(factory->ReadPackageFromStream(archive.get(), OPC_CACHE_ON_ACCESS, package.out())) ||
        FAILED(package->GetRelationshipSet(relationships.out())) ||
        FAILED(package->GetPartSet(parts.out()))) return PresentationFormat::unknown;

    constexpr struct { PresentationFormat format; const wchar_t* type; const wchar_t* xmlNamespace; } formats[] = {
        {PresentationFormat::transitional,
            L"http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument",
            L"http://schemas.openxmlformats.org/presentationml/2006/main"},
        {PresentationFormat::strict,
            L"http://purl.oclc.org/ooxml/officeDocument/relationships/officeDocument",
            L"http://purl.oclc.org/ooxml/presentationml/main"}
    };
    auto found = PresentationFormat::unknown;
    for (const auto& candidate : formats) {
        Ptr<IOpcRelationshipEnumerator> entries;
        BOOL present = FALSE;
        if (FAILED(relationships->GetEnumeratorForType(candidate.type, entries.out())) ||
            FAILED(entries->MoveNext(&present))) return PresentationFormat::unknown;
        if (!present) continue;
        if (found != PresentationFormat::unknown) return PresentationFormat::unknown;
        Ptr<IOpcRelationship> relation;
        OPC_URI_TARGET_MODE mode{};
        Ptr<IOpcUri> source;
        Ptr<IUri> target;
        Ptr<IOpcPartUri> partUri;
        Ptr<IOpcPart> part;
        if (FAILED(entries->GetCurrent(relation.out())) ||
            FAILED(entries->MoveNext(&present)) || present ||
            FAILED(relation->GetTargetMode(&mode)) || mode != OPC_URI_TARGET_MODE_INTERNAL ||
            FAILED(relation->GetSourceUri(source.out())) ||
            FAILED(relation->GetTargetUri(target.out())) ||
            FAILED(source->CombinePartUri(target.get(), partUri.out())) ||
            FAILED(parts->GetPart(partUri.get(), part.out()))) return PresentationFormat::unknown;
        LPWSTR contentType = nullptr;
        if (FAILED(part->GetContentType(&contentType))) return PresentationFormat::unknown;
        const bool isPresentation = contentType &&
            wcscmp(contentType, L"application/vnd.openxmlformats-officedocument.presentationml.presentation.main+xml") == 0;
        CoTaskMemFree(contentType);
        if (!isPresentation) return PresentationFormat::unknown;

        Ptr<IStream> xml;
        Ptr<IXmlReader> reader;
        if (FAILED(part->GetContentStream(xml.out())) ||
            FAILED(CreateXmlReader(IID_PPV_ARGS(reader.out()), nullptr)) ||
            FAILED(reader->SetProperty(XmlReaderProperty_DtdProcessing, DtdProcessing_Prohibit)) ||
            FAILED(reader->SetInput(xml.get()))) return PresentationFormat::unknown;
        XmlNodeType node{};
        while (reader->Read(&node) == S_OK && node != XmlNodeType_Element) {}
        const wchar_t* local = nullptr;
        const wchar_t* xmlNamespace = nullptr;
        if (node != XmlNodeType_Element || FAILED(reader->GetLocalName(&local, nullptr)) ||
            FAILED(reader->GetNamespaceUri(&xmlNamespace, nullptr)) ||
            !local || wcscmp(local, L"presentation") != 0 ||
            !xmlNamespace || wcscmp(xmlNamespace, candidate.xmlNamespace) != 0) return PresentationFormat::unknown;
        found = candidate.format;
    }
    return found;
}

struct RenameFileHandle {
    HANDLE value;
    ~RenameFileHandle() { close(); }
    void close() {
        if (value != INVALID_HANDLE_VALUE) CloseHandle(value);
        value = INVALID_HANDLE_VALUE;
    }
};

bool fileStamp(HANDLE file, BY_HANDLE_FILE_INFORMATION& stamp) {
    return file != INVALID_HANDLE_VALUE && GetFileInformationByHandle(file, &stamp) &&
        !(stamp.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_REPARSE_POINT));
}

bool sameFileIdentity(const BY_HANDLE_FILE_INFORMATION& actual, const BY_HANDLE_FILE_INFORMATION& expected) {
    return expected.dwVolumeSerialNumber == actual.dwVolumeSerialNumber &&
        expected.nFileIndexHigh == actual.nFileIndexHigh && expected.nFileIndexLow == actual.nFileIndexLow &&
        expected.ftCreationTime.dwLowDateTime == actual.ftCreationTime.dwLowDateTime &&
        expected.ftCreationTime.dwHighDateTime == actual.ftCreationTime.dwHighDateTime;
}

bool sameSavedFile(HANDLE file, const BY_HANDLE_FILE_INFORMATION& expected) {
    BY_HANDLE_FILE_INFORMATION actual{};
    return fileStamp(file, actual) && sameFileIdentity(actual, expected) &&
        expected.nFileSizeHigh == actual.nFileSizeHigh && expected.nFileSizeLow == actual.nFileSizeLow &&
        CompareFileTime(&expected.ftLastWriteTime, &actual.ftLastWriteTime) == 0;
}

bool removeSavedFile(const std::wstring& path, const BY_HANDLE_FILE_INFORMATION& expected) {
    RenameFileHandle file{CreateFileW(path.c_str(), DELETE | FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr)};
    if (!sameSavedFile(file.value, expected)) return false;
    FILE_DISPOSITION_INFO disposition{TRUE};
    return SetFileInformationByHandle(file.value, FileDispositionInfo, &disposition, sizeof(disposition)) != FALSE;
}

struct PresentationSaveTarget {
    const std::wstring& path;
    RenameFileHandle file;
    BY_HANDLE_FILE_INFORMATION initial{};
    bool reserved;

    explicit PresentationSaveTarget(const std::wstring& target) :
        path(target),
        // CREATE_NEW acquires the name atomically. Keep it open without
        // FILE_SHARE_DELETE so the reservation cannot be moved or replaced
        // while PowerPoint writes into the existing file.
        file{CreateFileW(target.c_str(), FILE_READ_DATA | FILE_READ_ATTRIBUTES,
            FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr)},
        reserved(fileStamp(file.value, initial)) {}

    ~PresentationSaveTarget() {
        const bool unused = reserved && sameSavedFile(file.value, initial);
        file.close();
        if (unused) removeSavedFile(path, initial);
    }

    bool containsSavedPresentation() const {
        RenameFileHandle current{CreateFileW(path.c_str(), FILE_READ_ATTRIBUTES,
            FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
            FILE_FLAG_OPEN_REPARSE_POINT, nullptr)};
        BY_HANDLE_FILE_INFORMATION stamp{};
        return fileStamp(current.value, stamp) && sameFileIdentity(stamp, initial) &&
            (stamp.nFileSizeHigh || stamp.nFileSizeLow);
    }
};

documentrename::Result savePresentationAs(IDispatch* document, const std::wstring& oldPath,
        const std::wstring& newPath, PresentationFormat format) {
    using documentrename::Result;
    RenameFileHandle original{CreateFileW(oldPath.c_str(), FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
        FILE_FLAG_OPEN_REPARSE_POINT, nullptr)};
    BY_HANDLE_FILE_INFORMATION stamp{};
    if (!fileStamp(original.value, stamp) || presentationFormat(oldPath) != format) return Result::failed;

    PresentationSaveTarget target(newPath);
    if (!target.reserved) return Result::failed;
    constexpr long openXmlPresentation = 24;
    constexpr long strictOpenXmlPresentation = 38;
    call(document, L"SaveAs", DISPATCH_METHOD, {Var(newPath),
        Var(format == PresentationFormat::strict ? strictOpenXmlPresentation : openXmlPresentation)});
    if (storage::normalize(call(document, L"FullName").str()) != storage::normalize(newPath) ||
        !call(document, L"Saved").boolean() || !target.containsSavedPresentation() ||
        presentationFormat(newPath) != format) return Result::failed;

    return removeSavedFile(oldPath, stamp) ? Result::renamed : Result::originalRetained;
}

bool moveSavedFile(const std::wstring& oldPath, const std::wstring& newPath,
        const BY_HANDLE_FILE_INFORMATION& expected) {
    RenameFileHandle file{CreateFileW(oldPath.c_str(), DELETE | FILE_READ_ATTRIBUTES, FILE_SHARE_READ,
        nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr)};
    if (!sameSavedFile(file.value, expected)) return false;
    const auto nameBytes = newPath.size() * sizeof(wchar_t);
    const auto bufferSize = offsetof(FILE_RENAME_INFO, FileName) + nameBytes + sizeof(wchar_t);
    std::vector<BYTE> buffer(bufferSize);
    auto rename = reinterpret_cast<FILE_RENAME_INFO*>(buffer.data());
    rename->ReplaceIfExists = FALSE;
    rename->FileNameLength = static_cast<DWORD>(nameBytes);
    std::memcpy(rename->FileName, newPath.data(), nameBytes);
    return SetFileInformationByHandle(file.value, FileRenameInfo, rename, static_cast<DWORD>(bufferSize)) != FALSE;
}
}

documentrename::Result Session::renameFile(unsigned long long id, const std::wstring& name) {
    using documentrename::Result;
    auto view = find(id);
    if (!view) return Result::failed;
    const auto oldPath = view->path;
    const auto extension = documentrename::extension(oldPath);
    if (!documentrename::validStem(name, extension)) return Result::failed;
    return relocateDocument(id, oldPath, documentrename::target(oldPath, name));
}

documentrename::Result Session::relocateDocument(unsigned long long id, const std::wstring& oldPath,
        const std::wstring& newPath, visualgroups::Id visualGroup) {
    using documentrename::Result;
    auto keep = shared_from_this();
    auto view = find(id);
    if (stopped || executing || refreshing || pendingCloseId || windowFrameBusy() || !view ||
        view->remote || !view->document || view->path != oldPath || view->readOnly ||
        !storage::localFile(oldPath) || !storage::localFile(newPath) || excelEditing()) return Result::failed;
    if (visualGroup && (view->mixedGroup || view->locked || visualGroups.group(view->visualKey) != visualGroup))
        return Result::failed;
    if (newPath == oldPath) return Result::renamed;
    if (storage::normalize(newPath) == storage::normalize(oldPath)) return Result::failed;
    if (GetFileAttributesW(newPath.c_str()) != INVALID_FILE_ATTRIBUTES ||
        GetLastError() != ERROR_FILE_NOT_FOUND) return Result::failed;

    const auto position = std::distance(views.begin(), std::find(views.begin(), views.end(), view));
    std::wstring reopenedPath;
    Result result = Result::failed;
    RenameTransition transition;
    try {
        Flag busy(executing);
        auto document = view->document;
        if (call(document.get(), L"FullName").str() != oldPath ||
            call(document.get(), L"ReadOnly").boolean()) return Result::failed;
        auto windows = call(document.get(), L"Windows").disp();
        if (call(windows.get(), L"Count").number() != 1) return Result::failed;
        const bool pptx = !visualGroup && host == Host::PowerPoint && documentrename::isPptx(oldPath);
        const auto format = pptx ? presentationFormat(oldPath) : PresentationFormat::unknown;
        if (pptx && format == PresentationFormat::unknown) return Result::failed;

        call(view->window.get(), L"Activate", DISPATCH_METHOD);
        if (call(document.get(), L"FullName").str() != oldPath ||
            call(document.get(), L"ReadOnly").boolean() ||
            call(windows.get(), L"Count").number() != 1) return Result::failed;
        if (pptx) {
            result = savePresentationAs(document.get(), oldPath, newPath, format);
        } else {
            auto documents = call(app.get(), host == Host::Word ? L"Documents" :
                host == Host::Excel ? L"Workbooks" : L"Presentations").disp();
            // Save the live document in its current format and directory. Office
            // never receives the requested destination as a path to write.
            if (!call(document.get(), L"Saved").boolean()) {
                if (visualGroup) return Result::failed;
                call(document.get(), L"Save", DISPATCH_METHOD);
            }
            if (call(document.get(), L"FullName").str() != oldPath ||
                !call(document.get(), L"Saved").boolean() ||
                call(windows.get(), L"Count").number() != 1) return Result::failed;

            RenameFileHandle saved{CreateFileW(oldPath.c_str(), FILE_READ_ATTRIBUTES,
                FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                FILE_FLAG_OPEN_REPARSE_POINT, nullptr)};
            BY_HANDLE_FILE_INFORMATION stamp{};
            if (!fileStamp(saved.value, stamp)) return Result::failed;

            const HWND root = GetAncestor(view->hwnd, GA_ROOT);
            // A visual transition is optional; DWM/capture failure must not disable renaming.
            if (root && root == GetForegroundWindow()) transition.begin(root, module);

            if (host == Host::Word) call(document.get(), L"Close", DISPATCH_METHOD, {Var(0L)});
            else if (host == Host::Excel) call(document.get(), L"Close", DISPATCH_METHOD, {Var(false)});
            else call(document.get(), L"Close", DISPATCH_METHOD);
            const auto oldKey = storage::normalize(oldPath);
            const auto count = call(documents.get(), L"Count").number();
            for (long i = 1; i <= count; ++i) {
                auto openDocument = item(documents.get(), i);
                if (storage::normalize(call(openDocument.get(), L"FullName").str()) == oldKey)
                    return Result::failed; // A BeforeClose handler can cancel without a COM error.
            }

            bool moved = moveSavedFile(oldPath, newPath, stamp);
            bool groupUpdated = true;
            if (moved && visualGroup) {
                const auto appHost = static_cast<unsigned>(host);
                const auto key = visualgroups::documentKey(appHost, newPath);
                groupUpdated = visualGroups.commit(storage::Store(storageRoot), [&](auto& workspace) {
                    if (workspace.group(view->visualKey) != visualGroup ||
                        !workspace.propagate(view->visualKey, key, true)) return false;
                    const auto group = workspace.find(visualGroup);
                    return group && (group->pin == visualgroups::Pin::none ||
                        workspace.rememberPinnedFile(key, appHost, newPath));
                });
                if (!groupUpdated && moveSavedFile(newPath, oldPath, stamp)) moved = false;
            }
            const auto& path = moved ? newPath : oldPath;
            if (moved) {
                result = groupUpdated ? Result::reopenFailed : Result::groupUpdateFailed;
                view->path = newPath;
                persistView(*view);
            }
            // Reopen only the file we saved. A different file could have replaced
            // the original while Office released its handles.
            RenameFileHandle reopenFile{CreateFileW(path.c_str(), FILE_READ_ATTRIBUTES,
                FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                FILE_FLAG_OPEN_REPARSE_POINT, nullptr)};
            if (sameSavedFile(reopenFile.value, stamp)) {
                auto reopened = call(documents.get(), L"Open", DISPATCH_METHOD, {Var(path)}).disp();
                if (reopened && storage::normalize(call(reopened.get(), L"FullName").str()) == storage::normalize(path)) {
                    reopenedPath = path;
                    if (moved && groupUpdated) result = Result::renamed;
                }
            }
        }
    } catch (const ComError& error) {
        report(error);
    }
    if (refresh() && !reopenedPath.empty()) {
        const auto key = storage::normalize(reopenedPath);
        auto reopened = std::find_if(views.begin(), views.end(), [&](const auto& item) {
            return storage::normalize(item->path) == key;
        });
        if (reopened != views.end()) {
            auto replacement = *reopened;
            replacement->locked = view->locked;
            replacement->groupId = view->groupId;
            replacement->lastGroupId = view->lastGroupId;
            replacement->independent = view->independent;
            replacement->manualTabWidth = view->manualTabWidth;
            views.erase(reopened);
            views.insert(views.begin() + std::min(position, static_cast<std::vector<std::shared_ptr<View>>::difference_type>(views.size())), replacement);
            syncPanes();
            updateTaskbar();
            redraw();
            transition.reveal(GetAncestor(replacement->hwnd, GA_ROOT));
        }
    }
    defer();
    logEvent(L"document.rename.result", {{"viewId", (long long)id}, {"result", (int)result}});
    return result;
}
void Session::create(bool independent,HWND owner,visualgroups::Id visualGroup){
    logEvent(L"document.new.request",{{"independent",independent},{"activeId",(long long)activeId}});
    if(stopped||executing||queuedNewDocument||(visualGroup&&pendingVisualDocument)||!timer)return;
    queuedNewGroup=independent?0:(owner?groupForWindow(owner):currentGroup());
    queuedVisualGroup=visualGroup;
    queuedVisualRoot=0;
    if(visualGroup)for(const auto& view:views)
        if(view->hwnd==GetAncestor(owner,GA_ROOT)){queuedVisualRoot=view->id;break;}
    queuedNewDocument=true;
    // Do not run native Office commands on the tab child's mouse-message
    // stack. Office must regain its normal document command/UI context first.
    if(!PostMessageW(timer,NEW_DOCUMENT,0,0))queuedNewDocument=false;
}
void Session::processCreate(){
    if(timer)KillTimer(timer,5);
    if(stopped||!queuedNewDocument)return;
    if(executing||refreshing||coordinatingWindows||windowFrameBusy()){
        if(timer)SetTimer(timer,5,30,nullptr);return;
    }
    auto keep=shared_from_this();unsigned group=queuedNewGroup;queuedNewDocument=false;
    const auto visualGroup=queuedVisualGroup;
    const auto anchor=find(queuedVisualRoot);
    if(visualGroup&&(!anchor||!visualProjection(rawTabViews(anchor->hwnd)).find(visualGroup)||excelEditing()))return;
    try{
        Flag busy(executing),newCommand(creating);
        pendingNewDocument=true;pendingNewSince=GetTickCount64();newDocumentGroup=group;
        if(visualGroup){
            auto docs=call(app.get(),host==Host::Word?L"Documents":host==Host::Excel?L"Workbooks":L"Presentations").disp();
            pendingVisualDocument=call(docs.get(),L"Add",DISPATCH_METHOD).disp().as<IUnknown>();
            pendingVisualGroup=visualGroup;
            pendingVisualRoot=anchor->id;
            pendingVisualMixed=anchor->mixedGroup;
            pendingVisualSince=GetTickCount64();
        }else{
            auto bars=call(app.get(),L"CommandBars").disp();
            call(bars.get(),L"ExecuteMso",DISPATCH_METHOD,{Var(std::wstring(L"FileNewDefault"))});
        }
    }catch(const ComError& e){pendingNewDocument=false;report(e);}
    if(refresh())processVisualSession();
}
void Session::open(){log(L"document.open.request");auto keep=shared_from_this();if(stopped||executing)return;try{Flag busy(executing);auto b=call(app.get(),L"CommandBars").disp();call(b.get(),L"ExecuteMso",DISPATCH_METHOD,{Var(std::wstring(L"FileOpen"))});}catch(const ComError& e){report(e);}refresh();}
void Session::batchClose(std::vector<unsigned long long> ids,bool fromFrame){
    if(ids.size()>1)for(auto id:ids){auto v=find(id);if(v&&v->mixedGroup){lastError=E_NOTIMPL;return;}}
    auto keep=shared_from_this();if(pendingCloseId)return;frameBatch=fromFrame;
    for(size_t i=0;i<ids.size();i++){auto id=ids[i];auto v=find(id);if(!v||(v->locked&&!fromFrame)||v->independent)continue;
        if(!close(id,fromFrame)){frameBatch=false;return;}
        if(pendingCloseId){pendingBatch.assign(ids.begin()+i+1,ids.end());return;}
    }frameBatch=false;
}
void Session::saveAll(HWND owner){auto keep=shared_from_this();auto active=find(activeId);if(!owner&&active)owner=active->hwnd;if(mixed&&mixed->contains(owner)){lastError=E_NOTIMPL;MessageBoxW(owner,tr(L"混合标签组暂不支持批量保存或关闭。请逐个处理文档。"),L"openOfficeTab",MB_OK|MB_ICONINFORMATION);return;}std::vector<unsigned long long> ids;std::vector<IUnknown*> docs;for(auto& v:tabViews(owner)){auto i=v->document.as<IUnknown>();if(std::find(docs.begin(),docs.end(),i.get())==docs.end()){docs.push_back(i.get());if(!v->saved)ids.push_back(v->id);}}for(auto id:ids)if(!save(id))break;}
void Session::reorder(unsigned long long from,unsigned long long to,int edge){
    if(from==to)return;
    auto source=find(from);
    auto target=find(to);
    if((source&&source->mixedGroup)||(target&&target->mixedGroup)){
        if(mixed)mixed->reorder(*this,from,to,edge);
        return;
    }
    logEvent(L"tab.reorder.request",{{"viewId",(long long)from},{"targetId",(long long)to}});
    auto a=std::find(views.begin(),views.end(),source);
    auto b=std::find(views.begin(),views.end(),target);
    if(a==views.end()||b==views.end())return;
    auto index=b-views.begin();
    if(edge){
        if(a<b)--index;
        if(edge>0)++index;
    }
    views.erase(a);
    views.insert(views.begin()+index,source);
    redraw();
}
void Session::sortTabsByName(unsigned long long id,HWND owner){
    auto clicked=find(id);
    if(stopped||!clicked||clicked->independent)return;
    auto root=owner?GetAncestor(owner,GA_ROOT):clicked->hwnd;
    std::vector<visualgroups::DocumentKey> ranked;
    for(const auto& tab:rawTabViews(root))
        if(visualGroups.position(tab->visualKey))ranked.push_back(tab->visualKey);
    if(!ranked.empty()&&!editVisualGroups(root,[&](visualgroups::Workspace& workspace){
        workspace.resetOrder(ranked);return true;
    }))return;
    if(clicked->mixedGroup){
        if(mixed)mixed->sortByName(*this,root,clicked->mixedGroup);
        return;
    }
    auto inGroup=[&](const auto& view){
        return !view->independent&&!view->mixedGroup&&view->groupId==clicked->groupId;
    };
    std::vector<std::shared_ptr<View>> ordered;
    std::copy_if(views.begin(),views.end(),std::back_inserter(ordered),inGroup);
    if(ordered.size()<2)return;
    std::stable_sort(ordered.begin(),ordered.end(),[](const auto& a,const auto& b){
        return taborder::fileNameLess(a->title,b->title);
    });
    auto next=ordered.begin();
    for(auto& view:views)if(inGroup(view))view=*next++;
    redraw();
}
void Session::restoreView(View& v){
    if(valid(v.hwnd)){
        if(v.taskbarRemoved&&taskbar)taskbar->AddTab(v.hwnd);
        if(v.moved&&windowlayout::matches(v.hwnd,v.applied,v.appliedBounds))windowlayout::apply(v.hwnd,v.original,v.originalBounds);
    }v.taskbarRemoved=false;v.moved=false;
}
void Session::restore(bool suspendAutomaticMixing){
    if(suspendAutomaticMixing)for(auto& v:views)v->autoMixedExcluded=true;
    if(mixed)mixed->stop(*this);
    restoreWindowMasks();bool previous=coordinatingWindows;coordinatingWindows=true;groupSlots.clear();for(auto& v:views)restoreView(*v);coordinatingWindows=previous;log(L"windows.restored");
}
void Session::updateTaskbar(){
    if(!taskbar)return;
    // Office can register a window again after activation, or after Explorer
    // recreates the taskbar. taskbarRemoved records our responsibility to
    // restore it, not proof of the shell's current state. Reconcile at idle.
    // Establish each group's recovery entry before removing any siblings.
    std::set<unsigned> ready;
    for(auto& v:views){
        if(!valid(v->hwnd))continue;
        if(v->mixedGroup)continue; // Mixed presentation owns taskbar membership.
        bool grouped=settings.group&&showTabs(v->hwnd)&&!v->independent;
        if(grouped&&v->id==activeTabId(v->hwnd)){
            if(SUCCEEDED(taskbar->AddTab(v->hwnd))){v->taskbarRemoved=false;ready.insert(v->groupId);}
        }else if(!grouped&&v->taskbarRemoved&&SUCCEEDED(taskbar->AddTab(v->hwnd)))v->taskbarRemoved=false;
    }
    for(auto& v:views)if(!v->mixedGroup&&valid(v->hwnd)&&ready.count(v->groupId)&&!v->independent&&v->id!=activeTabId(v->hwnd)){
        if(SUCCEEDED(taskbar->DeleteTab(v->hwnd)))v->taskbarRemoved=true;
    }
}
void Session::toggleGroup(){settings.synchronize();settings.group=!settings.group;if(!settings.group)restore();changed();}
void Session::toggleVisible(){settings.visible=!settings.visible;if(!settings.visible)restore();changed();}
void Session::changed(){logEvent(L"settings.changed",{{"visible",settings.visible},{"grouped",settings.group},{"width",settings.tabWidth},{"theme",settings.themeMode},{"language",settings.language}});settings.save();syncPanes();updateTaskbar();redraw();}
bool Session::recover(){
    auto keep=shared_from_this();if(stopped||executing||refreshing)return false;
    settings.visible=true;settings.autoHide=false;restore(true);
    // Rebuild only our own panes, retaining documents, membership and order.
    for(auto& p:panes){if(p.control)p.control->Bind(nullptr,nullptr);p.chrome.reset();if(p.control)p.control->Unmount();try{call(p.office.get(),L"Delete",DISPATCH_METHOD);}catch(const ComError& e){report(e);}}
    panes.clear();settings.save();bool ok=refresh();lastOperation=ok?L"recovery.completed":L"recovery.deferred";if(ok)lastError=S_OK;defer();return ok;
}
std::wstring Session::state()const{
    std::wstring r=L"{\"version\":\"0.4.0\",\"host\":"+json(hostName(host))+L",\"style\":"+json(settings.barStyle==1?L"open":L"browser")+L",\"activeId\":"+std::to_wstring(activeId)+L",\"activeTabId\":"+std::to_wstring(activeTabId())+L",\"tabCount\":"+std::to_wstring(tabViews().size())+L",\"visible\":"+(settings.visible?L"true":L"false")+L",\"group\":"+(settings.group?L"true":L"false")+L",\"panes\":"+std::to_wstring(panes.size())+L",\"views\":[";
    for(size_t i=0;i<views.size();i++){auto& v=views[i];if(i)r+=L",";r+=L"{\"id\":"+std::to_wstring(v->id)+L",\"hwnd\":"+std::to_wstring((UINT_PTR)v->hwnd)+L",\"title\":"+json(v->title)+L",\"groupId\":"+std::to_wstring(v->groupId)+L",\"saved\":"+(v->saved?L"true":L"false")+L",\"readOnly\":"+(v->readOnly?L"true":L"false")+L",\"locked\":"+(v->locked?L"true":L"false")+L",\"independent\":"+(v->independent?L"true":L"false")+L",\"taskbarRemoved\":"+(v->taskbarRemoved?L"true":L"false")+L",\"manualTabWidth\":"+std::to_wstring(v->manualTabWidth)+L",\"moved\":"+(v->moved?L"true":L"false")+L"}";}
    r+=L"],\"mixedTabs\":[";
    auto current=find(activeId);bool firstMixed=true;
    if(current&&current->mixedGroup)for(auto& v:tabViews(current->hwnd)){if(!firstMixed)r+=L",";firstMixed=false;r+=L"{\"id\":"+std::to_wstring(v->id)+L",\"host\":"+std::to_wstring(v->tabHost)+L",\"width\":"+std::to_wstring(v->manualTabWidth)+L",\"title\":"+json(v->title)+L"}";}
    r+=L"],\"paneMetrics\":[";
    for(size_t i=0;i<panes.size();i++){
        if(i)r+=L",";auto& p=panes[i];HWND h=p.control?p.control->NativeWindow():nullptr;RECT rc{};if(h)GetWindowRect(h,&rc);
        r+=L"{\"viewId\":"+std::to_wstring(p.viewId)+L",\"controlHwnd\":"+std::to_wstring((UINT_PTR)h)+L",\"width\":"+std::to_wstring(rc.right-rc.left)+L",\"height\":"+std::to_wstring(rc.bottom-rc.top)+L",\"dpi\":"+std::to_wstring(dpi(h))+L",\"officeHeight\":"+std::to_wstring(prop(p.office.get(),L"Height").number())+L",\"ancestors\":[";
        for(int j=0;h&&j<10;j++){h=GetParent(h);if(!h)break;wchar_t cls[128];GetClassNameW(h,cls,128);GetWindowRect(h,&rc);RECT client{};GetClientRect(h,&client);if(j)r+=L",";r+=L"{\"class\":"+json(cls)+L",\"height\":"+std::to_wstring(rc.bottom-rc.top)+L",\"clientHeight\":"+std::to_wstring(client.bottom-client.top)+L",\"hwnd\":"+std::to_wstring((UINT_PTR)h)+L"}";}
        HWND frame=p.chrome?p.chrome->window():nullptr;RECT reserved{},display{};if(frame)GetWindowRect(frame,&reserved);HWND native=p.control?p.control->NativeWindow():nullptr;if(native)GetWindowRect(native,&display);
        r+=L"],\"displayLeft\":"+std::to_wstring(display.left)+L",\"displayTop\":"+std::to_wstring(display.top)+L",\"reserveFrameHwnd\":"+std::to_wstring((UINT_PTR)frame)+L",\"reserveFrameVisible\":"+(IsWindowVisible(frame)?L"true":L"false")+L",\"displayVisible\":"+(native&&(GetWindowLongPtrW(native,GWL_STYLE)&WS_VISIBLE)?L"true":L"false")+L",\"officeVisible\":"+(prop(p.office.get(),L"Visible").boolean()?L"true":L"false")+L",\"seamVisible\":"+(p.control&&IsWindowVisible(p.control->SeamWindow())?L"true":L"false")+L",\"seamHwnd\":"+std::to_wstring((UINT_PTR)(p.control?p.control->SeamWindow():nullptr))+L",\"matchesReservedRect\":"+(frame&&native&&EqualRect(&reserved,&display)?L"true":L"false")+L"}";
    }
    return r+L"],\"lastActiveWindowQuerySucceeded\":"+(lastActiveWindowQuerySucceeded?L"true":L"false")+L",\"activeWindowMatchesNative\":"+(activeWindowMatchesNative<0?L"null":activeWindowMatchesNative?L"true":L"false")+L",\"diagnostics\":"+diagnostics()+L"}";
}
void Session::menu(HWND owner,unsigned long long id,POINT pt){
    auto keep=shared_from_this();auto v=find(id);if(!v)return;
    VisualMenu visual;
    if(v->mixedGroup){
        tabmenu::Menu menu(owner,host,darkMode(),language());
        menu.add(menu.handle(),1,tr(L"切换到此文档"));menu.add(menu.handle(),5,tr(L"关闭当前标签"),tabmenu::Glyph::close,!v->locked);
        menu.add(menu.handle(),2,tr(L"保存"),tabmenu::Glyph::save,!(id&mixedoffice::remoteBit)&&!v->readOnly);
        menu.add(menu.handle(),20,tr(L"重命名文件…"),tabmenu::Glyph::rename,!(id&mixedoffice::remoteBit)&&!v->readOnly&&storage::localFile(v->path));
        menu.add(menu.handle(),tabmenu::sortGroupByNameId,tr(L"本组按文件名排序"),tabmenu::Glyph::none,tabViews(GetAncestor(owner,GA_ROOT)).size()>1);
        menu.add(menu.handle(),61,tr(L"混合 Office 标签组…"),tabmenu::Glyph::stack);
        populateVisualMenu(menu,visual,GetAncestor(owner,GA_ROOT),id);
        menu.separator();menu.add(menu.handle(),62,tr(L"退出混合标签组"),tabmenu::Glyph::external);
        auto choice=menu.track(pt);if(choice==1)activate(id,owner);if(choice==5)close(id);if(choice==2)save(id);if(choice==20)renameDialog(GetAncestor(owner,GA_ROOT),id);if(choice==61&&mixed)mixed->choose(*this,owner,id,pt);if(choice==62&&mixed)mixed->leave(*this,id);
        if(choice==tabmenu::sortGroupByNameId)sortTabsByName(id,owner);
        visualMenuCommand(visual,owner,id,choice);
        return;
    }
    UINT command = 0;
    {
        tabmenu::Menu menu(owner, host, darkMode(), language());
        tabmenu::populate(menu, *v, language(), !v->independent&&tabViews(v->hwnd).size()>1);
        menu.separator();menu.add(menu.handle(),61,tr(L"混合 Office 标签组…"),tabmenu::Glyph::stack);
        populateVisualMenu(menu,visual,GetAncestor(owner,GA_ROOT),id);
        command = menu.track(pt);
    }
    if (!command || stopped) return;
    v = find(id);
    if (!v) return;
    if(command==61&&mixed){mixed->choose(*this,owner,id,pt);return;}
    if(visualMenuCommand(visual,owner,id,command))return;
    if(command==1)activate(id);if(command==2)save(id);if(command==3)save(id,true);if(command==4)saveAll(v->hwnd);if(command==5)close(id);if(command==12)setIndependent(id,true);
    if(command>=6&&command<=9){std::vector<unsigned long long> ids;bool after=false;for(auto& x:tabViews(v->hwnd)){if(x->id==id){after=true;if(command==9)ids.push_back(x->id);continue;}if(command==6||command==9||(command==7&&!after)||(command==8&&after))ids.push_back(x->id);}batchClose(ids);}
    if(command==10){v->locked=!v->locked;redraw();}
    if(command==11&&!v->path.empty()&&v->path.find(L"://")==std::wstring::npos){std::wstring parent=v->path.substr(0,v->path.find_last_of(L"\\/"));ShellExecuteW(owner,L"open",parent.c_str(),nullptr,nullptr,SW_SHOWNORMAL);}
    if(command==13)newTabGroup(id);if(command==14)chooseGroup(owner,id);if(command==15)create(true,owner);
    if(command==20)renameDialog(GetAncestor(owner,GA_ROOT),id);
    if(command==tabmenu::sortGroupByNameId)sortTabsByName(id,owner);
    if(command==17)recentMenu(owner,pt);if(command==18)resetFilePreferences(id);if(command==19)openManagement(owner);
}
void Session::options(HWND owner,POINT pt){
    auto keep = shared_from_this();
    UINT cmd = 0;
    {
        tabmenu::Menu menu(owner, host, darkMode(), language(), tabmenu::optionsRowHeight);
        tabmenu::populateOptions(menu, settings, language());
        cmd = menu.track(pt);
    }
    if (!cmd || stopped) return;
    if (const int position = tabmenu::dockPositionForCommand(cmd); position >= 0) {
        settings.position = position;
        changed();
        return;
    }
    if (cmd == tabmenu::managementCommand) {
        openManagement(owner);
        return;
    }
    if (cmd == tabmenu::sidebarEdgeRevealCommand) {
        settings.sidebarEdgeReveal=!settings.sidebarEdgeReveal;
        changed();
        return;
    }
    if (cmd == tabmenu::mixedGroupCommand) {
        if (mixed) {
            auto root = GetAncestor(owner, GA_ROOT);
            for (const auto& view : views) {
                if (view->hwnd != root) continue;
                const auto document = view->id;
                mixed->choose(*this, owner, document, pt);
                break;
            }
        }
        return;
    }

    if(cmd==1)toggleVisible();if(cmd==2)toggleGroup();if(cmd==4){settings.autoHide=!settings.autoHide;changed();}if(cmd==5){settings.doubleClose=!settings.doubleClose;changed();}
    if(cmd==8){restore(true);changed();}if(cmd==9)open();if(cmd==10)ShellExecuteW(owner,L"open",dataDir().c_str(),nullptr,nullptr,SW_SHOWNORMAL);
    if(cmd==12)widthDialog(GetAncestor(owner,GA_ROOT));if(cmd==13)showDiagnostics(GetAncestor(owner,GA_ROOT));if(cmd==14)exportDiagnostics(GetAncestor(owner,GA_ROOT));if(cmd==15)recover();if(cmd==16)create(true,owner);
    if(cmd>=20&&cmd<=22)setAppearance((int)cmd-20,settings.barStyle);
    if(cmd==23)setAppearance(settings.accentPosition,1);
    if(cmd==24||cmd==27){settings.grayPanel=cmd==27;setAppearance(settings.accentPosition,0);}
    if(cmd==25)colorDialog(GetAncestor(owner,GA_ROOT));if(cmd==26)setBarColor(L"");
    if(cmd>=30&&cmd<=33)setThemeMode((int)cmd-30);if(cmd>=40&&cmd<=42)setFrameCloseAction((int)cmd-40);
    if(cmd>=tabmenu::languageCommand&&cmd<=tabmenu::languageCommand+i18n::languageCount)
        setLanguage((int)(cmd-tabmenu::languageCommand));
    if(cmd==17)recentMenu(owner,pt);if(cmd==18)resetAllFilePreferences();
    if(cmd==11)MessageBoxW(owner,tr(L"openOfficeTab 0.4.0\n永久免费 · MIT 开源\nWord / Excel / PowerPoint\n\n浏览器圆角标签 · 原生 Office 文档与保存流程\n拖动排序，中键关闭，右键更多操作。\n\n标签锁定仅防止标签栏误关，不替代 Office 文档保护。"),tr(L"关于 openOfficeTab"),MB_OK|MB_ICONINFORMATION);
}
