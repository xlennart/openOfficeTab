#include "model.h"
#include "tab-menu.h"
#include <limits>

namespace {
using namespace visualgroups;
using Views=std::vector<std::shared_ptr<View>>;
constexpr UINT newGroup=6000,leaveGroup=6001,groupSettings=6003,firstGroup=6010,lastGroup=6509;

std::wstring menuName(const std::wstring& name){
    std::wstring result;
    for(auto character:name){result+=character;if(character==L'&')result+=character;}
    return result;
}

auto item(const Views& tabs,Id id){
    return std::find_if(tabs.begin(),tabs.end(),[id](const auto& view){return view->id==id;});
}
State projection(const Views& tabs,const Workspace& workspace){
    State result;
    for(const auto& view:tabs){
        auto group=workspace.group(view->visualKey);
        if(auto details=workspace.find(group))result.projectMember(group,view->id,*details);
    }
    return result;
}
std::vector<Id> projectedOrder(const Views& tabs,const Workspace& workspace,const State& groups){
    auto ranked=tabs;
    auto position=[&](const auto& view){
        auto rank=workspace.position(view->visualKey);
        return rank?rank:std::numeric_limits<Id>::max();
    };
    std::stable_sort(ranked.begin(),ranked.end(),[&](const auto& a,const auto& b){return position(a)<position(b);});
    std::vector<Id> ids;
    for(const auto& view:ranked)ids.push_back(view->id);
    return groups.ordered(projectedScope,ids);
}
std::vector<DocumentKey> documentOrder(const Views& tabs,const std::vector<Id>& order){
    std::map<Id,DocumentKey> keys;
    for(const auto& view:tabs)keys.emplace(view->id,view->visualKey);
    std::vector<DocumentKey> result;
    for(auto id:order)result.push_back(keys.at(id));
    return result;
}

bool chooseGroupFolder(Session& session,HWND owner,std::wstring& folder,bool& move){
    Ptr<IFileOpenDialog> dialog;
    Ptr<IFileDialogCustomize> picker;
    FILEOPENDIALOGOPTIONS options{};
    constexpr DWORD modeList=100,copyOption=1,moveOption=2;
    if(FAILED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(dialog.out())))||
        !(picker=dialog.as<IFileDialogCustomize>())||FAILED(dialog->GetOptions(&options))||
        FAILED(dialog->SetOptions(options|FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM|FOS_PATHMUSTEXIST|FOS_NOCHANGEDIR))||
        FAILED(dialog->SetTitle(session.tr(L"将文档置于同一文件夹")))||
        FAILED(picker->AddRadioButtonList(modeList))||
        FAILED(picker->AddControlItem(modeList,copyOption,session.tr(L"复制文件")))||
        FAILED(picker->AddControlItem(modeList,moveOption,session.tr(L"移动原文件")))||
        FAILED(picker->SetSelectedControlItem(modeList,copyOption))||FAILED(dialog->Show(owner)))return false;
    Ptr<IShellItem> selected;
    PWSTR path=nullptr;
    DWORD mode=0;
    if(FAILED(picker->GetSelectedControlItem(modeList,&mode))||
        FAILED(dialog->GetResult(selected.out()))||FAILED(selected->GetDisplayName(SIGDN_FILESYSPATH,&path)))return false;
    folder=path;
    CoTaskMemFree(path);
    move=mode==moveOption;
    return storage::localFile(folder)&&(mode==copyOption||move);
}

std::wstring volumeRoot(const std::wstring& path){
    wchar_t root[MAX_PATH]{};
    if(!GetVolumePathNameW(path.c_str(),root,_countof(root)))return {};
    return storage::normalize(root);
}

bool readyGroupFile(const View& view,const std::wstring& path,bool move){
    if(view.path!=path||!view.document||!storage::localFile(path)||view.mixedGroup)return false;
    const auto attributes=GetFileAttributesW(path.c_str());
    if(attributes==INVALID_FILE_ATTRIBUTES||(attributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)))return false;
    try{
        if(call(view.document.get(),L"FullName").str()!=path||!call(view.document.get(),L"Saved").boolean())return false;
        if(!move)return true;
        if(view.locked||view.readOnly||(attributes&FILE_ATTRIBUTE_READONLY)||
            call(view.document.get(),L"ReadOnly").boolean())return false;
        auto windows=call(view.document.get(),L"Windows").disp();
        return call(windows.get(),L"Count").number()==1;
    }catch(const ComError&){return false;}
}
}

visualgroups::State Session::visualProjection(const std::vector<std::shared_ptr<View>>& tabs)const{
    return projection(tabs,visualGroups);
}
std::vector<std::shared_ptr<View>> Session::tabViews(HWND root)const{
    auto result=rawTabViews(root);
    if(!root)return result;
    const auto groups=visualProjection(result);
    if(groups.all().empty()&&std::none_of(result.begin(),result.end(),[&](const auto& view){
        return visualGroups.position(view->visualKey)!=0;
    }))return result;
    auto order=projectedOrder(result,visualGroups,groups);
    std::map<Id,std::shared_ptr<View>> byId;
    for(auto& tab:result)byId.emplace(tab->id,std::move(tab));
    for(size_t i=0;i<order.size();i++)result[i]=std::move(byId.at(order[i]));
    return result;
}
void Session::initializeVisualKey(View& view,const std::wstring& oldPath){
    if(view.path==oldPath&&known(view.visualKey))return;
    auto key=documentKey(static_cast<unsigned>(host),view.path);
    if(!known(key)){
        if(known(view.visualKey))return;
        key=newTemporaryKey();
    }
    if(known(view.visualKey)&&key!=view.visualKey){
        view.previousVisualKey=view.visualKey;
        view.previousVisualTemporary=isTemporary(view.visualKey);
    }
    view.visualKey=key;
}
void Session::pollVisualGroups(){
    auto now=GetTickCount64();
    if(now-lastVisualPoll<250)return;
    lastVisualPoll=now;
    storage::Store store(storageRoot);
    bool changed=visualGroups.refresh(store);
    for(auto& view:views)if(known(view->previousVisualKey)){
        const auto previous=view->previousVisualKey;
        if(!visualGroups.group(previous)&&!visualGroups.position(previous)){
            view->previousVisualKey={};
            continue;
        }
        if(visualGroups.commit(store,[&](Workspace& workspace){
            return workspace.propagate(previous,view->visualKey,view->previousVisualTemporary);
        })){
            view->previousVisualKey={};
            changed=true;
        }
    }
    if(std::any_of(views.begin(),views.end(),[&](const auto& view){return visualGroups.needsPinnedFile(view->visualKey,view->path);})){
        const auto appHost=static_cast<unsigned>(host);
        changed=visualGroups.commit(store,[&](Workspace& workspace){
            bool added=false;
            for(const auto& view:views)if(workspace.rememberPinnedFile(view->visualKey,appHost,view->path))added=true;
            return added;
        })||changed;
    }
    if(changed){redraw();defer();}
}
bool Session::editVisualGroups(HWND owner,const std::function<bool(Workspace&)>& edit,bool notify){
    if(stopped||executing||refreshing||excelEditing())return false;
    if(!visualGroups.commit(storage::Store(storageRoot),edit)){
        if(notify&&IsWindow(owner))MessageBoxW(owner,tr(L"无法保存标签组设置，请重试。"),tr(L"视觉标签组"),MB_OK|MB_ICONWARNING);
        return false;
    }
    redraw();
    defer();
    return true;
}
void Session::expandVisualTab(const View& view){
    auto id=visualGroups.group(view.visualKey);
    auto details=visualGroups.find(id);
    if(!details||!details->collapsed||view.independent)return;
    editVisualGroups(view.hwnd,[&](Workspace& workspace){
        auto group=workspace.editDetails(workspace.group(view.visualKey));
        if(!group||!group->collapsed)return false;
        group->collapsed=false;
        return true;
    },false);
}
void Session::toggleVisualGroup(HWND root,Id id){
    auto tabs=rawTabViews(root);
    if(std::none_of(tabs.begin(),tabs.end(),[&](const auto& view){return visualGroups.group(view->visualKey)==id;}))return;
    editVisualGroups(root,[&](Workspace& workspace){
        auto details=workspace.editDetails(id);
        if(!details)return false;
        details->collapsed=!details->collapsed;
        return true;
    });
}
void Session::editVisualGroupName(HWND root,Id id){
    for(auto& pane:panes){
        auto view=find(pane.viewId);
        if(view&&view->hwnd==root&&pane.control){
            auto control=pane.control;
            if(control->BeginVisualGroupName(id))return;
        }
    }
}
void Session::renameVisualGroup(HWND root,Id id,const std::wstring& name){
    auto first=name.find_first_not_of(L" \t");
    if(first==std::wstring::npos||name.size()>48)return;
    auto trimmed=name.substr(first,name.find_last_not_of(L" \t")-first+1);
    auto details=visualGroups.find(id);
    if(!details||details->name==trimmed)return;
    const auto original=details->name;
    editVisualGroups(root,[&](Workspace& workspace){
        auto group=workspace.editDetails(id);
        if(!group||group->name!=original)return false;
        group->name=trimmed;
        return true;
    });
}
void Session::moveVisualTab(HWND root,Id id,Id destination,Id target,bool after){
    if(id==target)return;
    auto tabs=rawTabViews(root);
    auto view=item(tabs,id);
    if(view==tabs.end()||!known((*view)->visualKey)||(target&&item(tabs,target)==tabs.end()))return;
    const auto key=(*view)->visualKey;
    editVisualGroups(root,[&](Workspace& workspace){
        auto groups=projection(tabs,workspace);
        auto previous=workspace.group(key);
        if(destination&&!groups.find(destination))return false;
        auto order=projectedOrder(tabs,workspace,groups);
        order.erase(std::remove(order.begin(),order.end(),id),order.end());
        if(!destination&&target){
            const auto adjacent=groups.of(projectedScope,target);
            if(adjacent&&adjacent!=previous)for(auto tab:order){
                if(groups.of(projectedScope,tab)!=adjacent)continue;
                target=tab;
                if(!after)break;
            }
        }
        if(!target&&destination){
            for(auto candidate:order)if(groups.of(projectedScope,candidate)==destination)target=candidate;
            if(!target&&destination==previous)return true;
            after=true;
        }
        auto position=std::find(order.begin(),order.end(),target);
        if(after&&position!=order.end())++position;
        order.insert(position,id);
        if(previous!=destination&&!workspace.assign(key,destination))return false;
        if(auto group=workspace.editDetails(destination))group->collapsed=false;
        workspace.order(documentOrder(tabs,order));
        return true;
    });
}
void Session::joinVisualTabs(HWND root,Id from,Id target,Id expectedGroup){
    auto tabs=rawTabViews(root);
    auto source=item(tabs,from),anchor=item(tabs,target);
    if(source==tabs.end()||anchor==tabs.end()||(*source)->visualKey==(*anchor)->visualKey)return;
    auto sourceKey=(*source)->visualKey,anchorKey=(*anchor)->visualKey;
    if(!known(sourceKey)||!known(anchorKey))return;
    editVisualGroups(root,[&](Workspace& workspace){
        auto destination=workspace.group(anchorKey);
        if(destination!=expectedGroup||(destination&&workspace.group(sourceKey)==destination))return false;
        auto groups=projection(tabs,workspace);
        auto order=projectedOrder(tabs,workspace,groups);
        order.erase(std::remove(order.begin(),order.end(),from),order.end());
        auto at=std::find(order.begin(),order.end(),target);
        if(at==order.end())return false;
        order.insert(at+1,from);
        if(!destination){
            if(!workspace.create(anchorKey,tr(L"新标签组")))return false;
            destination=workspace.group(anchorKey);
        }
        if(!workspace.assign(sourceKey,destination))return false;
        workspace.order(documentOrder(tabs,order));
        return true;
    });
}
void Session::moveVisualGroup(HWND root,Id id,Id target,bool after){
    auto tabs=rawTabViews(root);
    const auto current=visualProjection(tabs);
    if(!current.find(id))return;
    if(target&&current.of(projectedScope,target)==id)return;
    editVisualGroups(root,[&](Workspace& workspace){
        auto groups=projection(tabs,workspace);
        if(!groups.find(id))return false;
        const auto order=projectedOrder(tabs,workspace,groups);
        workspace.order(documentOrder(tabs,groups.move(projectedScope,order,id,target,after)));
        return true;
    });
}
void Session::populateVisualMenu(tabmenu::Menu& menu,VisualMenu& visual,HWND root,Id id)const{
    auto tabs=tabViews(root);
    auto view=item(tabs,id);
    if(view==tabs.end()||!known((*view)->visualKey))return;
    auto branch=menu.submenu(menu.handle(),6002,tr(L"视觉标签组"),tabmenu::Glyph::stack);
    if(!branch)return;
    const auto current=visualGroups.group((*view)->visualKey);
    menu.add(branch,newGroup,tr(L"加入新标签组…"));
    if(current){
        menu.add(branch,groupSettings,tr(L"标签组设置…"));
        menu.add(branch,leaveGroup,tr(L"移出标签组"));
    }
    auto groups=visualProjection(tabs);
    for(const auto& [group,details]:groups.all()){
        if(group==current||visual.choices.size()>lastGroup-firstGroup)continue;
        menu.add(branch,firstGroup+static_cast<UINT>(visual.choices.size()),menuName(details.name).c_str());
        visual.choices.push_back(group);
    }
}
bool Session::visualMenuCommand(const VisualMenu& visual,HWND owner,Id id,UINT command){
    if(command<newGroup||command>lastGroup)return false;
    auto root=GetAncestor(owner,GA_ROOT);
    auto tabs=rawTabViews(root);
    auto view=item(tabs,id);
    if(view==tabs.end()||stopped)return true;
    auto key=(*view)->visualKey;
    if(command==newGroup){
        if(editVisualGroups(root,[&](Workspace& workspace){return workspace.create(key,tr(L"新标签组"));}))
            editVisualGroupName(root,visualGroups.group(key));
    }else if(command==leaveGroup){
        editVisualGroups(root,[&](Workspace& workspace){return workspace.assign(key,0);});
    }else if(command==groupSettings){
        POINT point{};
        GetCursorPos(&point);
        visualGroupMenu(owner,root,visualGroups.group(key),point);
    }else if(command>=firstGroup&&command-firstGroup<visual.choices.size()){
        moveVisualTab(root,id,visual.choices[command-firstGroup]);
    }
    return true;
}
void Session::visualGroupMenu(HWND owner,HWND root,Id id,POINT point){
    auto keep=shared_from_this();
    const auto tabs=rawTabViews(root);
    const auto projected=visualProjection(tabs);
    const auto details=projected.find(id);
    if(!details)return;
    constexpr UINT renameGroup=1,toggleGroup=2,dissolveGroup=3,closeGroup=4,
        createDocument=5,pinGroup=6,startupGroup=7,collectFiles=8,colorFirst=10;
    const bool mixedRoot=mixed&&mixed->contains(root);
    UINT command=0;
    {
        tabmenu::Menu menu(owner,host,darkMode(),language());
        auto popup=menu.handle();
        menu.add(popup,renameGroup,tr(L"重命名标签组…"),tabmenu::Glyph::rename);
        auto colors=menu.submenu(popup,20,tr(L"标签组颜色"),tabmenu::Glyph::none);
        constexpr const wchar_t* names[]={L"蓝色",L"绿色",L"黄色",L"紫色",L"红色",L"灰色"};
        if(colors)for(unsigned i=0;i<6;i++)menu.addSwatch(colors,colorFirst+i,tr(names[i]),groupColor(i,darkMode()),details->color==i);
        menu.add(popup,toggleGroup,tr(details->collapsed?L"展开标签组":L"折叠标签组"));
        menu.add(popup,createDocument,tr(L"在组中新建文档"),tabmenu::Glyph::file);
        menu.add(popup,collectFiles,tr(L"将文档置于同一文件夹…"),tabmenu::Glyph::folder);
        menu.separator();
        menu.add(popup,pinGroup,tr(details->pin==Pin::none?L"固定标签组":L"取消固定标签组"),tabmenu::Glyph::none);
        menu.add(popup,startupGroup,tr(L"启动 Office 时打开"),tabmenu::Glyph::none,true,details->pin==Pin::startup);
        menu.separator();
        menu.add(popup,dissolveGroup,tr(L"解散标签组（保留文档）"));
        if(!mixedRoot)menu.add(popup,closeGroup,tr(L"关闭组内文档"),tabmenu::Glyph::close);
        command=menu.track(point);
    }
    if(!command||stopped||!IsWindow(root)||!visualProjection(rawTabViews(root)).find(id))return;
    if(command==renameGroup){editVisualGroupName(root,id);return;}
    if(command==createDocument){create(false,root,id);return;}
    if(command==collectFiles){collectVisualGroupFiles(root,id);return;}
    if(command==pinGroup||command==startupGroup){
        auto current=visualGroups.find(id);
        if(current)setVisualPin(root,id,command==pinGroup?(current->pin==Pin::none?Pin::manual:Pin::none):
            (current->pin==Pin::startup?Pin::manual:Pin::startup));
        return;
    }
    if(command==toggleGroup){toggleVisualGroup(root,id);return;}
    if(command==closeGroup){
        if(mixed&&mixed->contains(root))return;
        std::vector<Id> members;
        for(const auto& tab:tabViews(root))if(!tab->locked&&visualGroups.group(tab->visualKey)==id)members.push_back(tab->id);
        batchClose(std::move(members));
        return;
    }
    editVisualGroups(root,[&](Workspace& workspace){
        if(command==dissolveGroup)return workspace.dissolve(id);
        auto group=workspace.editDetails(id);
        if(!group)return false;
        if(command>=colorFirst&&command<colorFirst+6)group->color=command-colorFirst;
        else return false;
        return true;
    });
}

void Session::collectVisualGroupFiles(HWND root,Id id){
    auto keep=shared_from_this();
    const auto title=L"将文档置于同一文件夹";
    const auto notify=[&](const std::wstring& message,UINT flags){
        auto active=find(activeId);
        auto owner=active&&IsWindow(active->hwnd)?active->hwnd:(IsWindow(root)?root:nullptr);
        return MessageBoxW(owner,message.c_str(),tr(title),flags);
    };
    if(stopped||executing||refreshing||excelEditing()||!IsWindow(root))return;
    if(mixed&&mixed->contains(root)){
        notify(tr(L"此操作仅适用于同一 Office 应用中的标签组。"),MB_OK|MB_ICONINFORMATION);
        return;
    }
    std::wstring folder;
    bool move=false;
    if(!chooseGroupFolder(*this,root,folder,move)||stopped||!IsWindow(root))return;
    const auto destinationVolume=move?volumeRoot(folder):std::wstring{};
    if(folder.back()!=L'\\')folder+=L'\\';

    struct FileAction {Id id;std::wstring source,destination;};
    std::vector<FileAction> files;
    std::set<std::wstring> destinations;
    for(const auto& view:tabViews(root)){
        if(visualGroups.group(view->visualKey)!=id)continue;
        const auto target=folder+documentrename::leaf(view->path);
        if(!view->path.empty()&&storage::normalize(view->path)==storage::normalize(target))continue;
        if(!readyGroupFile(*view,view->path,move)){
            notify(std::wstring(tr(move?L"请先保存组内文档，并确认要移动的文档可写、未锁定且只打开了一个窗口。":
                L"请先将组内文档保存到文件系统。"))+L"\n\n"+view->title,MB_OK|MB_ICONWARNING);
            return;
        }
        if(move&&(destinationVolume.empty()||destinationVolume!=volumeRoot(view->path))){
            notify(tr(L"移动时请选择与源文件在同一磁盘上的文件夹。也可以选择复制。"),MB_OK|MB_ICONWARNING);
            return;
        }
        if(!destinations.insert(storage::normalize(target)).second||
            GetFileAttributesW(target.c_str())!=INVALID_FILE_ATTRIBUTES||GetLastError()!=ERROR_FILE_NOT_FOUND){
            notify(std::wstring(tr(L"目标文件名冲突或不可用。请选择其他文件夹。"))+L"\n\n"+target,MB_OK|MB_ICONWARNING);
            return;
        }
        files.push_back({view->id,view->path,target});
    }
    if(files.empty()){
        notify(tr(L"组内文档已位于所选文件夹。"),MB_OK|MB_ICONINFORMATION);
        return;
    }
    if(move&&notify(std::wstring(tr(L"将文件移到以下文件夹？Office 会重新打开这些文件，原路径的链接可能失效。"))+
        L"\n\n"+folder,MB_YESNO|MB_DEFBUTTON2|MB_ICONWARNING)!=IDYES)return;

    const auto selected=find(activeId);
    std::wstring selectedPath=selected?selected->path:L"";
    std::wstring failure;
    size_t completed=0;
    for(const auto& file:files){
        auto view=find(file.id);
        if(stopped||executing||refreshing||excelEditing()||!view||
            visualGroups.group(view->visualKey)!=id||!readyGroupFile(*view,file.source,move)){
            failure=file.source;
            break;
        }
        if(move){
            using documentrename::Result;
            const auto result=relocateDocument(file.id,file.source,file.destination,id);
            if(result==Result::failed){failure=file.source;break;}
            if(selectedPath==file.source)selectedPath=file.destination;
            ++completed;
            if(result!=Result::renamed){failure=file.destination;break;}
        }else{
            if(!CopyFileW(file.source.c_str(),file.destination.c_str(),TRUE)){failure=file.source;break;}
            ++completed;
        }
    }
    if(move&&!selectedPath.empty())for(const auto& view:views)if(view->path==selectedPath){activate(view->id,nullptr);break;}
    const auto summary=std::wstring(tr(move?L"已移动文档数":L"已复制文档数"))+L"  "+std::to_wstring(completed)+
        L" / "+std::to_wstring(files.size())+L"\n\n"+folder;
    if(failure.empty())notify(summary,MB_OK|MB_ICONINFORMATION);
    else notify(std::wstring(tr(L"操作已停止。请核对目标文件夹和以下文档。"))+L"\n\n"+failure+L"\n\n"+summary,
        MB_OK|MB_ICONWARNING);
}

void Session::setVisualPin(HWND owner,Id id,Pin mode){
    const auto appHost=static_cast<unsigned>(host);
    checkedPinnedStartup=true;
    editVisualGroups(owner,[&](Workspace& workspace){
        if(!workspace.setPin(id,mode))return false;
        if(mode!=Pin::none)for(const auto& view:views)
            workspace.rememberPinnedFile(view->visualKey,appHost,view->path);
        return true;
    });
}
void Session::pinnedVisualMenu(HWND owner,POINT point){
    auto keep=shared_from_this();
    DWORD ownerPid=0;
    GetWindowThreadProcessId(owner,&ownerPid);
    if(stopped||executing||excelEditing()||ownerPid!=GetCurrentProcessId())return;
    pollVisualGroups();
    struct Selection {Id group;Pin mode;bool open;};
    std::vector<Selection> choices;
    std::vector<Id> ids;
    UINT command=0;
    {
        tabmenu::Menu menu(owner,host,darkMode(),language());
        const auto top=menu.handle();
        const auto appHost=static_cast<unsigned>(host);
        for(const auto& [id,group]:visualGroups.all()){
            if(group.pin==Pin::none)continue;
            const auto files=visualGroups.pinnedFiles(id,appHost);
            const bool haveLive=std::any_of(views.begin(),views.end(),[&](const auto& view){return visualGroups.group(view->visualKey)==id;});
            const auto label=menuName(group.name);
            menu.addSwatch(top,static_cast<UINT>(choices.size()+1),label.c_str(),groupColor(group.color,darkMode()),false);
            if(files.empty()&&!haveLive)EnableMenuItem(top,static_cast<UINT>(choices.size()+1),MF_BYCOMMAND|MF_GRAYED);
            choices.push_back({id,Pin::none,true});
            ids.push_back(id);
        }
        if(ids.empty())menu.add(top,0,tr(L"还没有固定的标签组"),tabmenu::Glyph::none,false);
        else{
            menu.separator();
            if(auto manage=menu.submenu(top,10000,tr(L"管理固定标签组"),tabmenu::Glyph::stack)){
                UINT submenuId=10001;
                for(auto id:ids){
                    const auto group=visualGroups.find(id);
                    auto actions=menu.submenu(manage,submenuId++,menuName(group->name).c_str(),tabmenu::Glyph::none);
                    if(!actions)continue;
                    menu.add(actions,static_cast<UINT>(choices.size()+1),tr(L"启动 Office 时打开"),tabmenu::Glyph::none,true,group->pin==Pin::startup);
                    choices.push_back({id,group->pin==Pin::startup?Pin::manual:Pin::startup,false});
                    menu.add(actions,static_cast<UINT>(choices.size()+1),tr(L"取消固定标签组"));
                    choices.push_back({id,Pin::none,false});
                }
            }
        }
        command=menu.track(point);
    }
    if(!command||command>choices.size()||stopped||!IsWindow(owner))return;
    const auto choice=choices[command-1];
    pollVisualGroups();
    const auto details=visualGroups.find(choice.group);
    if(!details||details->pin==Pin::none)return;
    if(choice.open)openVisualGroup(owner,choice.group,false);
    else setVisualPin(owner,choice.group,choice.mode);
}
void Session::openVisualGroup(HWND owner,Id id,bool startup){
    const auto details=visualGroups.find(id);
    if(!details||details->pin==Pin::none||excelEditing()||executing||refreshing)return;
    const auto files=visualGroups.pinnedFiles(id,static_cast<unsigned>(host));
    unsigned skipped=0;
    for(const auto& file:files){
        if(stopped||excelEditing())return;
        const auto key=documentKey(static_cast<unsigned>(host),file);
        if(visualGroups.group(key)!=id)continue;
        if(std::any_of(views.begin(),views.end(),[&](const auto& view){return view->visualKey==key;}))continue;
        if(!reopenPath(file,false))++skipped;
    }
    if(!startup&&!stopped){
        const auto target=std::find_if(views.begin(),views.end(),[&](const auto& view){return visualGroups.group(view->visualKey)==id;});
        if(target!=views.end()){
            auto view=*target;
            expandVisualTab(*view);
            activate(view->id);
        }
        if(skipped&&IsWindow(owner))MessageBoxW(owner,tr(L"部分组内文件已移动、删除或无法打开。"),
            tr(L"固定标签组"),MB_OK|MB_ICONINFORMATION);
    }
}
void Session::processVisualSession(){
    if(stopped||executing||refreshing||excelEditing())return;
    if(pendingVisualDocument){
        if(GetTickCount64()-pendingVisualSince>5000)pendingVisualDocument.reset();
        else{
            auto result=std::find_if(views.begin(),views.end(),[&](const auto& view){
                return view->document.as<IUnknown>().get()==pendingVisualDocument.get();
            });
            if(result!=views.end()&&IsWindow((*result)->hwnd)){
                auto view=*result;
                const auto anchor=find(pendingVisualRoot);
                const auto group=pendingVisualGroup;
                if(!visualGroups.find(group))pendingVisualDocument.reset();
                else{
                    if(anchor&&pendingVisualMixed&&anchor->mixedGroup==pendingVisualMixed&&mixed&&
                        view->mixedGroup!=pendingVisualMixed&&!mixed->joinInto(*this,view->id,anchor->hwnd))return;
                    if(editVisualGroups(view->hwnd,[&](Workspace& workspace){return workspace.assign(view->visualKey,group);},false))
                        pendingVisualDocument.reset();
                }
            }
        }
    }
    if(checkedPinnedStartup||!timer)return;
    const auto root=GetAncestor(GetForegroundWindow(),GA_ROOT);
    DWORD pid=0;
    GetWindowThreadProcessId(root,&pid);
    if(pid!=GetCurrentProcessId()||!IsWindowEnabled(root))return;
    wchar_t windowClass[24]{};
    GetClassNameW(root,windowClass,24);
    const wchar_t* appClass=host==Host::Word?L"OpusApp":host==Host::Excel?L"XLMAIN":L"PPTFrameClass";
    if(_wcsicmp(windowClass,appClass)!=0)return;
    checkedPinnedStartup=true;
    std::vector<Id> open;
    for(const auto& [id,group]:visualGroups.all())if(group.pin==Pin::startup)open.push_back(id);
    for(auto group:open)openVisualGroup(root,group,true);
}
