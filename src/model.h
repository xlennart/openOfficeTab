#pragma once
#include "com.h"
#include "diagnostic-trace.h"
#include "storage.h"
#include "visual-workspace.h"
#include "localization.h"
#include "rename.h"
#include "mixed-office.h"
enum class Host {Word,Excel,PowerPoint};
struct View {
    unsigned long long id=0;
    HWND hwnd=nullptr;
    Ptr<IDispatch> window,document;
    Ptr<IUnknown> identity;
    std::wstring title,path;
    visualgroups::DocumentKey visualKey{},previousVisualKey{};
    bool previousVisualTemporary=false;
    bool saved=true,readOnly=false,locked=false,independent=false;
    unsigned groupId=1,lastGroupId=1;
    int manualTabWidth=0; // DIP, remembered by saved file; 0 uses the shared width policy.
    WINDOWPLACEMENT original{sizeof(WINDOWPLACEMENT)},applied{sizeof(WINDOWPLACEMENT)};
    RECT originalBounds{},appliedBounds{};
    bool moved=false,taskbarRemoved=false;
    bool remote=false,mixedWasIndependent=false,autoMixedExcluded=false;
    unsigned mixedPreviousGroup=0;
    unsigned long long mixedGroup=0;
    unsigned mixedOriginalGroup=0;
    bool mixedOriginalIndependent=false;
    int tabHost=-1;
};
class PaneChrome;
class RootObserver;
class WindowInputObserver;
class WindowMask;
namespace tabsearch { struct Popup; }
struct GroupSlot {WINDOWPLACEMENT placement{sizeof(WINDOWPLACEMENT)};RECT bounds{};bool minimized=false;};
struct FrameCloseChoice {int action=0;bool remember=false;}; // 0 cancel, 1 current, 2 group
struct Pane {unsigned long long viewId=0;Ptr<IDispatch> office;Ptr<ITabBinding> control;std::shared_ptr<PaneChrome> chrome;unsigned initAttempts=0;long requestedExtent=0;int dockPosition=-1;bool sidebarOpening=false;};
struct Settings {
    bool visible=true,group=true,dark=false,autoHide=false,doubleClose=false,boldActiveTab=false,sidebarEdgeReveal=false,autoMixedGroup=false;
    int themeMode=0,frameCloseAction=0,language=0; // Windows / Chinese / English / French
    int shortcutNext=0,shortcutPrevious=0,shortcutToggle=0,shortcutSidebar=0; // Encoded chords; 0 is disabled.
    int shortcutSearch=0;
    int position=1; // msoCTPDockPositionTop
    int tabWidth=120,sidebarWidth=120,widthMode=2; // DIP; fixed, title, shrink
    bool wrapTabs=true;
    int maxTabRows=4; // Automatic wrapping is bounded to preserve the document area.
    int accentPosition=1,barStyle=1; // 0 bottom / 1 top / 2 none; 0 panel / 1 blended
    bool grayPanel=false,accentHover=false;
    COLORREF barColor=RGB(240,240,240);
    bool customBarColor=false;
    std::wstring root;
    mutable storage::Section baseline;
    mutable bool savePending=false;
    bool load();bool save()const;bool synchronize();
};
class EventSink;
namespace tabmenu {class Menu;}
struct VisualMenu {std::vector<visualgroups::Id> choices;};
class Session : public std::enable_shared_from_this<Session> {
public:
    Ptr<IDispatch> app,factory;
    Ptr<IDispatch> ribbon;
    Host host=Host::Word;
    HWND timer=nullptr;
    Settings settings;
    std::wstring storageRoot;
    unsigned long long settingsStamp=0;
    ULONGLONG lastSettingsPoll=0;
    std::map<std::wstring,storage::FilePreference> pendingPreferences;
    std::vector<std::wstring> pendingRecent;
    std::vector<std::shared_ptr<View>> views;
    visualgroups::Workspace visualGroups;
    ULONGLONG lastVisualPoll=0;
    std::vector<Pane> panes;
    std::shared_ptr<tabsearch::Popup> tabSearch;
    bool sidebarCollapsed=false;
    HWND sidebarRevealRoot=nullptr,sidebarHoverRoot=nullptr;
    ULONGLONG sidebarHoverSince=0;
    int sidebarResizeWidth=0;
    bool sidebarLayoutPending=false;
    std::unique_ptr<mixedoffice::Client> mixed;
    unsigned long long nextId=1,activeId=0,groupActiveId=0;
    unsigned nextGroupId=2,newDocumentGroup=1;
    std::map<unsigned,unsigned long long> groupActives;
    bool pendingNewDocument=false;
    bool queuedNewDocument=false;
    unsigned queuedNewGroup=1;
    visualgroups::Id queuedVisualGroup=0,pendingVisualGroup=0;
    unsigned long long queuedVisualRoot=0,pendingVisualRoot=0,pendingVisualMixed=0;
    Ptr<IUnknown> pendingVisualDocument;
    ULONGLONG pendingVisualSince=0;
    bool checkedPinnedStartup=false;
    ULONGLONG pendingNewSince=0;
    unsigned long long pendingCloseId=0;
    bool pendingCloseAccepted=false;
    ULONGLONG pendingCloseUntil=0;
    std::vector<unsigned long long> pendingBatch;
    HRESULT lastError=S_OK;
    std::wstring lastOperation=L"startup";
    Ptr<IConnectionPoint> connection;
    Ptr<EventSink> sink;
    DWORD cookie=0;
    Ptr<ITaskbarList> taskbar;
    std::map<HWND,std::shared_ptr<RootObserver>> rootObservers;
    std::shared_ptr<WindowInputObserver> inputObserver;
    std::map<unsigned,GroupSlot> groupSlots;
    bool coordinatingWindows=false,frameDialogActive=false,frameBatch=false;
    HWND pendingFrameClose=nullptr,operatingRoot=nullptr;
    HWND sizingRoot=nullptr,queuedLayoutRoot=nullptr;
    unsigned nativeFrameDepth=0;
    bool queuedLayoutCommand=false,queuedLayoutMinimize=false;
    long long queuedLayoutId=0,queuedLayoutTrace=0;
    diagnostic::Gate layoutDiagnosticGate,snapshotDiagnosticGate;
    std::map<HWND,std::shared_ptr<WindowMask>> windowMasks;
    std::map<HWND,std::shared_ptr<WindowMask>> mixedMasks;
    void mixedPresentation(HWND root,bool conceal);void restoreMixedPresentation();
    HWND maskSource=nullptr;
    ULONGLONG maskActivity=0;
    int officeTheme=-1;bool systemDark=false;ULONGLONG lastThemePoll=0;
    struct WorkspacePalette {
        COLORREF color=CLR_INVALID;
        int theme=-1;
        bool dark=false,transparency=true;
        ULONGLONG attemptedAt=0;
        bool matches(int office,bool isDark)const{return color!=CLR_INVALID&&theme==office&&dark==isDark;}
    };
    std::map<HMONITOR,WorkspacePalette> wordWorkspacePalettes;
    HMONITOR activeWorkspaceMonitor=nullptr;
    bool workspaceTransparency=true;
    int lastLanguage=0;
    std::function<FrameCloseChoice(HWND,size_t)> frameClosePrompt;
    bool refreshing=false,executing=false,creating=false,stopped=false,refreshPending=false;
    int failures=0;
    bool lastActiveWindowQuerySucceeded=false;
    int activeWindowMatchesNative=-1; // -1: no mapped native active root to compare.
    Session(IDispatch* application,const std::wstring& root=L"");
    ~Session();
    void start();void stop();void defer();bool refresh();
    void processCreate();
    void bindFactory(IDispatch* f);
    void event(DISPID id,DISPPARAMS* params);
    void syncPanes();void redraw();int tabRows(HWND root,int width)const;
    bool inputTraceAvailable()const;
    std::shared_ptr<View> find(unsigned long long id)const;
    unsigned groupForWindow(HWND root)const;
    unsigned currentGroup()const;
    std::vector<std::shared_ptr<View>> tabViews(HWND root=nullptr)const;
    unsigned long long activeTabId(HWND root=nullptr)const;
    unsigned long long displayedTabId(HWND root)const;
    void setActiveView(unsigned long long id);
    void diagnosticSnapshot(int reason);
    void cancelLayoutDiagnostic(int reason);
    bool showTabs(HWND root)const;
    bool setIndependent(unsigned long long id,bool independent);
    bool moveToGroup(unsigned long long id,unsigned group);
    bool newTabGroup(unsigned long long id,const POINT* position=nullptr);
    bool drop(unsigned long long id,POINT screen);
    void chooseGroup(HWND owner,unsigned long long id);
    void activate(unsigned long long id,HWND owner=nullptr);
    bool excelEditing()const;
    bool close(unsigned long long id,bool fromFrame=false);
    bool save(unsigned long long id,bool saveAs=false);
    documentrename::Result renameFile(unsigned long long id,const std::wstring& name);
    documentrename::Result relocateDocument(unsigned long long id,const std::wstring& oldPath,
        const std::wstring& newPath,visualgroups::Id visualGroup=0);
    void renameDialog(HWND owner,unsigned long long id);
    void create(bool independent=false,HWND owner=nullptr,visualgroups::Id group=0);void open();void quitIfEmpty();void finishClose();void nativeClose();
    void batchClose(std::vector<unsigned long long> ids,bool fromFrame=false);
    void saveAll(HWND owner=nullptr);void reorder(unsigned long long from,unsigned long long to,int edge=0);
    void sortTabsByName(unsigned long long id,HWND owner=nullptr);
    void toggleGroup();void restore(bool suspendAutomaticMixing=false);void toggleVisible();void toggleSidebar();void changed();
    void updateSidebarHover();
    int currentSidebarWidth()const{return sidebarResizeWidth?sidebarResizeWidth:settings.sidebarWidth;}
    void requestSidebarLayout();
    void align(const std::shared_ptr<View>& target,const std::shared_ptr<View>& source);
    void updateTaskbar();void restoreView(View&);
    void syncWindowObservers();void detachWindowObservers();void rootLayoutChanged(HWND root);
    bool queueTabShortcut(HWND root,int shortcut,bool repeated);
    void processTabShortcut(HWND root,int shortcut);
    void reconcileWindowSelection(const std::shared_ptr<View>& source,bool minimized);
    void requestWindowLayout(HWND root,bool commanded=false,bool minimize=false);void processWindowLayout();
    void beginWindowTransition(HWND root);void restoreWindowMasks();
    bool windowFrameBusy()const{return nativeFrameDepth!=0||sizingRoot!=nullptr;}
    bool queueFrameClose(HWND root);void processFrameClose();
    bool darkMode()const;COLORREF surroundColor(HWND root=nullptr)const;COLORREF barBackground(HWND root=nullptr)const;bool pollTheme(bool force=false);bool setThemeMode(int mode);bool setFrameCloseAction(int action);
    COLORREF sampledWorkspaceColor(HWND root)const;
    void refreshWordWorkspace();
    int language()const{return i18n::resolve(settings.language);}
    const wchar_t* tr(const wchar_t* key)const{return i18n::text(language(),key);}
    bool setLanguage(int mode);void refreshLanguage();
    std::wstring state()const;
    std::wstring diagnostics()const;
    bool recover();bool setTabWidth(int width,int mode);
    bool setAppearance(int accent,int style);
    bool setBarColor(const std::wstring& color);void colorDialog(HWND owner);
    bool setViewWidth(unsigned long long id,int width);
    void widthDialog(HWND owner);void showDiagnostics(HWND owner);void exportDiagnostics(HWND owner);
    void menu(HWND owner,unsigned long long id,POINT pt);
    std::vector<std::shared_ptr<View>> rawTabViews(HWND root)const;
    visualgroups::State visualProjection(const std::vector<std::shared_ptr<View>>& tabs)const;
    void initializeVisualKey(View& view,const std::wstring& oldPath);
    void pollVisualGroups();
    void populateVisualMenu(tabmenu::Menu& menu,VisualMenu& visual,HWND root,visualgroups::Id id)const;
    bool visualMenuCommand(const VisualMenu& menu,HWND owner,visualgroups::Id id,UINT command);
    void visualGroupMenu(HWND owner,HWND root,visualgroups::Id id,POINT pt);
    void collectVisualGroupFiles(HWND root,visualgroups::Id id);
    void editVisualGroupName(HWND root,visualgroups::Id id);
    void renameVisualGroup(HWND root,visualgroups::Id id,const std::wstring& name);
    void pinnedVisualMenu(HWND owner,POINT point);
    void setVisualPin(HWND owner,visualgroups::Id id,visualgroups::Pin mode);
    void openVisualGroup(HWND owner,visualgroups::Id id,bool startup);
    void processVisualSession();
    bool editVisualGroups(HWND owner,const std::function<bool(visualgroups::Workspace&)>& edit,bool notify=true);
    void expandVisualTab(const View& view);
    void toggleVisualGroup(HWND root,visualgroups::Id id);
    void moveVisualGroup(HWND root,visualgroups::Id id,visualgroups::Id target,bool after);
    void moveVisualTab(HWND root,visualgroups::Id id,visualgroups::Id destination,visualgroups::Id target=0,bool after=false);
    void joinVisualTabs(HWND root,visualgroups::Id from,visualgroups::Id target,visualgroups::Id expectedGroup);
    void options(HWND owner,POINT pt);
    bool searchTabs(HWND owner);
    bool queueTabSearchEnter(HWND control);
    void closeTabSearch();
    HWND tabSearchWindow()const;
    bool openManagement(HWND owner,const wchar_t* page=L"overview");
    void report(const ComError& e);
    void persistView(const View& view);void initializePreference(View& view,bool isNew,const std::wstring& oldPath);
    void pollPersistence();void flushPersistence(unsigned milliseconds=0);bool resetFilePreferences(unsigned long long id);bool resetAllFilePreferences();
    std::vector<std::wstring> recentlyClosed()const;bool reopenClosed(unsigned index);bool reopenPath(const std::wstring& path,bool notifyMissing=true);bool clearRecentlyClosed();
    void rememberClosed(const std::wstring& path);void recentMenu(HWND owner,POINT point);
};
class EventSink:public IDispatch {
    ULONG refs=1;Session* session;IID eventId;
public:
    EventSink(Session* s,IID i):session(s),eventId(i){objects++;}
    ~EventSink(){objects--;}
    void detach(){session=nullptr;}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID i,void** p)override{if(!p)return E_POINTER;*p=nullptr;if(i==IID_IUnknown||i==IID_IDispatch||i==eventId){*p=static_cast<IDispatch*>(this);AddRef();return S_OK;}return E_NOINTERFACE;}
    ULONG STDMETHODCALLTYPE AddRef()override{return ++refs;}
    ULONG STDMETHODCALLTYPE Release()override{ULONG r=--refs;if(!r)delete this;return r;}
    DISPATCH_STUBS
    HRESULT STDMETHODCALLTYPE GetIDsOfNames(REFIID,LPOLESTR*,UINT,LCID,DISPID*)override{return E_NOTIMPL;}
    HRESULT STDMETHODCALLTYPE Invoke(DISPID id,REFIID,LCID,WORD,DISPPARAMS* params,VARIANT*,EXCEPINFO*,UINT*)override{if(session)try{session->event(id,params);}catch(...){log(L"event.rejected",E_FAIL);session->defer();}return S_OK;}
};
