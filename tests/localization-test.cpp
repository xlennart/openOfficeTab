#include "../src/model.h"
#include "../src/tab-menu.h"
#include <olectl.h>
#include <cassert>
#include <iostream>
#include <set>

extern "C" HRESULT WINAPI DllGetClassObject(REFCLSID,REFIID,void**);
class LanguageDispatch final:public IDispatch {
    ULONG refs=1;
public:
    int invalidations=0;
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** out)override{if(!out)return E_POINTER;*out=nullptr;if(id!=IID_IUnknown&&id!=IID_IDispatch)return E_NOINTERFACE;*out=this;AddRef();return S_OK;}
    ULONG STDMETHODCALLTYPE AddRef()override{return ++refs;}ULONG STDMETHODCALLTYPE Release()override{auto n=--refs;if(!n)delete this;return n;}
    DISPATCH_STUBS
    HRESULT STDMETHODCALLTYPE GetIDsOfNames(REFIID,LPOLESTR* names,UINT,LCID,DISPID* ids)override{if(!wcscmp(*names,L"Name")){*ids=1;return S_OK;}if(!wcscmp(*names,L"Invalidate")){*ids=2;return S_OK;}return DISP_E_UNKNOWNNAME;}
    HRESULT STDMETHODCALLTYPE Invoke(DISPID id,REFIID,LCID,WORD,DISPPARAMS*,VARIANT* result,EXCEPINFO*,UINT*)override{
        if(id==1){if(result){VariantInit(result);result->vt=VT_BSTR;result->bstrVal=SysAllocString(L"Word");}return S_OK;}
        if(id==2){invalidations++;return S_OK;}return DISP_E_MEMBERNOTFOUND;
    }
};
class RibbonControlDispatch final:public IDispatch {
    ULONG refs=1;
    std::wstring name;
public:
    explicit RibbonControlDispatch(const wchar_t* id):name(id){}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** out)override{if(!out)return E_POINTER;*out=nullptr;if(id!=IID_IUnknown&&id!=IID_IDispatch)return E_NOINTERFACE;*out=this;AddRef();return S_OK;}
    ULONG STDMETHODCALLTYPE AddRef()override{return ++refs;}
    ULONG STDMETHODCALLTYPE Release()override{auto count=--refs;if(!count)delete this;return count;}
    DISPATCH_STUBS
    HRESULT STDMETHODCALLTYPE GetIDsOfNames(REFIID,LPOLESTR* names,UINT,LCID,DISPID* ids)override{if(!wcscmp(*names,L"Id")){*ids=1;return S_OK;}return DISP_E_UNKNOWNNAME;}
    HRESULT STDMETHODCALLTYPE Invoke(DISPID id,REFIID,LCID,WORD,DISPPARAMS*,VARIANT* result,EXCEPINFO*,UINT*)override{if(id!=1)return DISP_E_MEMBERNOTFOUND;if(!result)return E_POINTER;VariantInit(result);result->vt=VT_BSTR;result->bstrVal=SysAllocString(name.c_str());return S_OK;}
};
int wmain(){
    // Match the host's bounded retries for nonblocking persistence writes.
    auto persisted=[](const std::function<bool()>& write){for(int i=0;i<100;i++){if(write())return true;Sleep(10);}return false;};
    assert(SUCCEEDED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)));
    constexpr LANGID displayLanguages[]={0x0804,0x0409,0x040c,0x0419,0x0407,0x0411,0x0412,0x0c0a,0x0404,0x0416};
    static_assert(sizeof(displayLanguages)/sizeof(displayLanguages[0])==i18n::languageCount);
    for(int mode=1;mode<=i18n::languageCount;++mode){
        assert(i18n::valid(mode)&&i18n::resolve(mode,0x0409)==mode);
        assert(i18n::resolve(0,displayLanguages[mode-1])==mode);
    }
    assert(i18n::resolve(0,0x1004)==1&&i18n::resolve(0,0x0809)==2&&i18n::resolve(0,0x0c0c)==3);
    assert(i18n::resolve(0,0x0c04)==9&&i18n::resolve(0,0x1404)==9&&i18n::resolve(0,0x7c04)==9);
    assert(i18n::resolve(0,0x080a)==8&&i18n::resolve(0,0x0816)==10);
    assert(i18n::resolve(0,0x0410)==2&&!i18n::valid(11)&&!i18n::valid(-1));
    std::set<std::wstring> keys;
    for(const auto& entry:i18n::entries){
        assert(keys.insert(entry.words[0]).second);
        for(int mode=1;mode<=i18n::languageCount;++mode){
            assert(entry.words[mode-1]&&*entry.words[mode-1]);
            assert(!wcscmp(i18n::text(mode,entry.words[0]),entry.words[mode-1]));
        }
    }
    for(int mode=1;mode<=i18n::languageCount;++mode){
        const wchar_t* filter=i18n::text(mode,L"JSON 诊断文件\0*.json\0\0");
        const wchar_t* pattern=filter+wcslen(filter)+1;
        assert(!wcscmp(pattern,L"*.json")&&!pattern[7]);
    }
    assert(!wcscmp(i18n::text(2,L"Unknown product name"),L"Unknown product name"));
    assert(i18n::groupLabel(2,3,12)==L"Group 3 (12 windows)");
    assert(i18n::closeSummary(2,2)==L"This tab group contains 2 documents.");
    {
        tabmenu::Menu menu(nullptr, Host::Word, false, 2, tabmenu::optionsRowHeight);
        Settings settings;
        settings.position = 2;
        tabmenu::populateOptions(menu, settings, 2);
        std::set<UINT> commands;
        const auto collect = [&](const auto& self, HMENU branch) -> void {
            for (int index = 0; index < GetMenuItemCount(branch); ++index) {
                if (const auto submenu = GetSubMenu(branch, index)) {
                    self(self, submenu);
                } else {
                    MENUITEMINFOW item{sizeof(item), MIIM_FTYPE | MIIM_ID};
                    assert(GetMenuItemInfoW(branch, index, TRUE, &item));
                    if (!(item.fType & MFT_SEPARATOR)) assert(commands.insert(item.wID).second);
                }
            }
        };
        collect(collect, menu.handle());
        assert(GetMenuItemID(menu.handle(), 0) == tabmenu::managementCommand);
        assert(GetMenuItemID(menu.handle(), 1) == tabmenu::mixedGroupCommand);
        assert(tabmenu::dockPositionForCommand(tabmenu::managementCommand) == -1);
        assert(tabmenu::dockPositionForCommand(tabmenu::mixedGroupCommand) == -1);
        const auto directSubmenu = [](HMENU parent, UINT id) -> HMENU {
            for (int index = 0; index < GetMenuItemCount(parent); ++index) {
                MENUITEMINFOW item{sizeof(item), MIIM_ID | MIIM_SUBMENU};
                if (GetMenuItemInfoW(parent, index, TRUE, &item) && item.wID == id) return item.hSubMenu;
            }
            return nullptr;
        };
        const auto preferences = directSubmenu(menu.handle(), tabmenu::tabSettingsMenu);
        assert(preferences);
        const auto positions = directSubmenu(preferences, tabmenu::tabPositionMenu);
        const UINT directions[] = {tabmenu::dockTopCommand, tabmenu::dockBottomCommand,
            tabmenu::dockLeftCommand, tabmenu::dockRightCommand};
        constexpr int positionCount = static_cast<int>(_countof(directions));
        assert(positions && GetMenuItemCount(positions) == positionCount);
        for (int index = 0; index < positionCount; ++index) {
            MENUITEMINFOW direction{sizeof(direction), MIIM_ID | MIIM_STATE};
            assert(GetMenuItemInfoW(positions, index, TRUE, &direction));
            const auto command = directions[index];
            assert(direction.wID == command);
            assert(((direction.fState & MFS_CHECKED) != 0) == (command == tabmenu::dockRightCommand));
            assert(commands.count(command) == 1);
        }
        assert(tabmenu::dockPositionForCommand(tabmenu::dockLeftCommand) == 0);
        assert(tabmenu::dockPositionForCommand(tabmenu::dockTopCommand) == 1);
        assert(tabmenu::dockPositionForCommand(tabmenu::dockRightCommand) == 2);
        assert(tabmenu::dockPositionForCommand(tabmenu::dockBottomCommand) == 3);
    }
    assert(i18n::groupLabel(1,3,12)==L"标签组 3（12 个窗口）");
    for(const auto& entry:i18n::ribbonLabels){assert(keys.count(entry.key));assert(wcscmp(i18n::ribbonLabel(2,entry.id),entry.key));}
    Ptr<IClassFactory> factory;assert(SUCCEEDED(DllGetClassObject(CLSID_Addin,IID_IClassFactory,(void**)factory.out())));
    Ptr<IRibbon> ribbon;assert(SUCCEEDED(factory->CreateInstance(nullptr,__uuidof(IRibbon),(void**)ribbon.out())));
    BSTR xml=nullptr;assert(SUCCEEDED(ribbon->GetCustomUI(nullptr,&xml)));std::wstring markup(xml);SysFreeString(xml);
    assert(markup.find(L"onLoad=\"RibbonLoaded\"")!=std::wstring::npos);
    for(const auto& entry:i18n::ribbonLabels){
        auto control=L"id=\""+std::wstring(entry.id)+L"\"";auto position=markup.find(control);assert(position!=std::wstring::npos);
        auto start=markup.rfind(L'<',position),end=markup.find(L'>',position);assert(start!=std::wstring::npos&&end!=std::wstring::npos);
        auto element=markup.substr(start,end-start);assert(element.find(L"getLabel=\"GetLabel\"")!=std::wstring::npos);
        if(element.find(L"<button ")==0){
            assert(element.find(L"imageMso=\"")!=std::wstring::npos||element.find(L"getImage=\"GetImage\"")!=std::wstring::npos);
            auto action=element.find(L"onAction=\"");assert(action!=std::wstring::npos);action+=10;
            auto finish=element.find(L'"',action);assert(finish!=std::wstring::npos);
            auto callback=element.substr(action,finish-action);LPOLESTR name=callback.data();DISPID id=DISPID_UNKNOWN;
            auto dispatch=ribbon.as<IDispatch>();assert(SUCCEEDED(dispatch->GetIDsOfNames(IID_NULL,&name,1,0,&id))&&id>0);
        }
    }
    auto api=ribbon.as<IDispatch>();for(auto entry:{std::pair<const wchar_t*,DISPID>{L"SetLanguage",44},{L"GetLabel",45},{L"RibbonLoaded",46}}){LPOLESTR name=const_cast<LPOLESTR>(entry.first);DISPID id=0;assert(SUCCEEDED(api->GetIDsOfNames(IID_NULL,&name,1,0,&id))&&id==entry.second);}
    LPOLESTR imageName=const_cast<LPOLESTR>(L"GetImage");DISPID imageId=0;
    assert(SUCCEEDED(api->GetIDsOfNames(IID_NULL,&imageName,1,0,&imageId))&&imageId==52);
    for(auto id:{L"ootGroup",L"ootMixed",L"ootRestore",L"ootRecover",L"ootPinnedGroups"}){
        Ptr<RibbonControlDispatch> control(new RibbonControlDispatch(id),false);
        Var argument(static_cast<IDispatch*>(control.get())),picture;
        DISPPARAMS args{&argument.v,nullptr,1,0};
        // The callback must work before OnConnection and own the returned bitmap.
        assert(SUCCEEDED(api->Invoke(imageId,IID_NULL,0,DISPATCH_METHOD,&args,&picture.v,nullptr,nullptr)));
        assert(picture.v.vt==VT_DISPATCH&&picture.v.pdispVal);
        auto dispatch=picture.disp();auto image=dispatch.as<IPicture>();
        SHORT type=0;OLE_HANDLE handle=0;LONG width=0,height=0;
        assert(image&&SUCCEEDED(image->get_Type(&type))&&type==PICTYPE_BITMAP);
        assert(SUCCEEDED(image->get_Handle(&handle))&&handle);
        assert(SUCCEEDED(image->get_Width(&width))&&width>0&&SUCCEEDED(image->get_Height(&height))&&height>0);
        BITMAP bitmap{};assert(GetObjectW((HGDIOBJ)(UINT_PTR)handle,sizeof(bitmap),&bitmap)==sizeof(bitmap)&&bitmap.bmWidth==32&&bitmap.bmHeight==32);
    }
    assert(api->Invoke(imageId,IID_NULL,0,DISPATCH_METHOD,nullptr,nullptr,nullptr,nullptr)==E_POINTER);
    wchar_t current[32768];GetCurrentDirectoryW(32768,current);std::wstring root=std::wstring(current)+L"\\localization-test-"+std::to_wstring(GetCurrentProcessId());CreateDirectoryW(root.c_str(),nullptr);
    Settings a,b;a.root=b.root=root;assert(a.load()&&b.load()&&a.language==0);
    a.language=2;assert(persisted([&]{return a.save();}));b.tabWidth=177;assert(persisted([&]{return b.save();}));assert(b.synchronize()&&b.language==2);
    Settings reopened;reopened.root=root;assert(reopened.load()&&reopened.language==2&&reopened.tabWidth==177);
    storage::Store store(root);assert(persisted([&]{return store.update(L"settings.ini",[](storage::Ini& ini){ini[L"openOfficetab"][L"language"]=L"99";});}));assert(reopened.load()&&reopened.language==0);
    Ptr<LanguageDispatch> app(new LanguageDispatch(),false),ui(new LanguageDispatch(),false);
    auto session=std::make_shared<Session>(app.get(),root);session->ribbon=Ptr<IDispatch>(ui.get());
    auto view=std::make_shared<View>();view->id=8;view->title=L"授课计划.xlsx";view->manualTabWidth=211;session->views.push_back(view);
    assert(persisted([&]{return session->setLanguage(2);})&&session->language()==2&&ui->invalidations==1);
    assert(!wcscmp(session->tr(L"保存"),L"Save")&&session->views[0]==view&&view->title==L"授课计划.xlsx"&&view->manualTabWidth==211);
    assert(persisted([&]{return session->setLanguage(1);})&&session->language()==1&&ui->invalidations==2);
    assert(!session->setLanguage(11)&&session->settings.language==1&&ui->invalidations==2);
    assert(persisted([&]{return session->setLanguage(3);})&&session->language()==3&&ui->invalidations==3);
    assert(!wcscmp(session->tr(L"保存"),L"Enregistrer")&&session->views[0]==view&&view->title==L"授课计划.xlsx");
    Settings remote;remote.root=root;assert(remote.load());remote.language=2;assert(persisted([&]{return remote.save();}));session->lastSettingsPoll=0;session->pollPersistence();assert(session->language()==2&&ui->invalidations==4);
    for(int mode=4;mode<=i18n::languageCount;++mode){
        assert(persisted([&]{return session->setLanguage(mode);})&&session->language()==mode);
        assert(reopened.load()&&reopened.language==mode&&session->views[0]==view&&view->title==L"授课计划.xlsx");
    }
    assert(persisted([&]{return session->setLanguage(0);})&&session->settings.language==0);
    session.reset();assert(reopened.load()&&reopened.language==0);DeleteFileW(store.path(L"settings.ini").c_str());assert(RemoveDirectoryW(root.c_str()));
    ribbon.reset();api.reset();factory.reset();app.reset();ui.reset();CoUninitialize();
    std::cout<<"Language fallback, translation coverage, Ribbon labels/API, live invalidation, persistence and stale-writer merge passed.\n";
}
