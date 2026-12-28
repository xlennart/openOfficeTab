#include "visual-workspace.h"
#include <bcrypt.h>
#include <cstring>
#include <ctime>
#include <limits>

#pragma comment(lib,"bcrypt.lib")

namespace visualgroups {
namespace {
constexpr wchar_t fileName[]=L"visual-groups.ini";
constexpr size_t groupLimit=2048,documentLimit=12000;
constexpr unsigned temporaryAge=30;
constexpr size_t maxPinnedPath=1024,pinnedPathBudget=128*1024;
unsigned day(){return static_cast<unsigned>(std::time(nullptr)/86400);}

std::wstring hex(const DocumentKey& key){
    constexpr wchar_t digits[]=L"0123456789abcdef";
    std::wstring result;
    for(auto byte:key){
        result+=digits[byte>>4];
        result+=digits[byte&15];
    }
    return result;
}
DocumentKey fromHex(const std::wstring& value){
    DocumentKey key{};
    if(value.size()!=2*key.size())return {};
    for(size_t i=0;i<value.size();i++){
        auto c=value[i];
        if(!(c>=L'0'&&c<=L'9')&&!(c>=L'a'&&c<=L'f'))return {};
        auto nibble=static_cast<unsigned>(c<=L'9'?c-L'0':c-L'a'+10);
        key[i/2]=static_cast<uint8_t>((key[i/2]<<4)|nibble);
    }
    return key;
}
Id id(const std::wstring& raw){
    Id result=0;
    for(auto c:raw){
        if(c<L'0'||c>L'9'||result>(std::numeric_limits<Id>::max()-9)/10)return 0;
        result=result*10+static_cast<unsigned>(c-L'0');
    }
    return result;
}
struct RejectedEdit{};
}

DocumentKey documentKey(unsigned host,const std::wstring& path){
    auto local=storage::localFile(path);
    if(!local&&path.rfind(L"https://",0)!=0)return {};
    auto canonical=std::to_wstring(host)+L":"+(local?storage::normalize(path):path);
    BCRYPT_ALG_HANDLE algorithm=nullptr;
    if(BCryptOpenAlgorithmProvider(&algorithm,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)return {};
    std::array<unsigned char,32> digest{};
    auto result=BCryptHash(algorithm,nullptr,0,reinterpret_cast<PUCHAR>(canonical.data()),
        static_cast<ULONG>(canonical.size()*sizeof(wchar_t)),digest.data(),static_cast<ULONG>(digest.size()));
    BCryptCloseAlgorithmProvider(algorithm,0);
    DocumentKey key{};
    if(result<0)return key;
    std::copy_n(digest.begin(),key.size(),key.begin());
    key.front()&=0x7f;
    return key;
}
DocumentKey newTemporaryKey(){
    GUID identity{};
    if(FAILED(CoCreateGuid(&identity)))return {};
    DocumentKey key{};
    static_assert(sizeof(identity)==sizeof(key));
    std::memcpy(key.data(),&identity,sizeof(identity));
    key.front()|=0x80;
    return key;
}
COLORREF groupColor(unsigned color,bool dark){
    constexpr COLORREF light[]={RGB(60,110,190),RGB(38,132,78),RGB(157,108,20),RGB(128,77,180),RGB(185,68,67),RGB(104,116,125)};
    constexpr COLORREF night[]={RGB(117,167,241),RGB(105,192,139),RGB(236,190,95),RGB(190,148,225),RGB(240,138,133),RGB(166,180,192)};
    return (dark?night:light)[color%6];
}
Id Workspace::group(const DocumentKey& key)const{
    auto value=placements.find(key);
    return value==placements.end()?0:value->second.group;
}
Id Workspace::position(const DocumentKey& key)const{
    auto value=placements.find(key);
    return value==placements.end()?0:value->second.position;
}
const Group* Workspace::find(Id key)const{
    auto value=groups.find(key);
    return value==groups.end()?nullptr:&value->second;
}
Group* Workspace::editDetails(Id key){
    auto value=groups.find(key);
    return value==groups.end()?nullptr:&value->second;
}
bool Workspace::create(const DocumentKey& key,std::wstring name){
    if(!known(key)||name.empty()||name.size()>48||groups.size()>=groupLimit||!next||next==std::numeric_limits<Id>::max())return false;
    const auto groupId=next++;
    groups.emplace(groupId,Group{projectedScope,std::move(name),static_cast<unsigned>((groupId-1)%6),false,{}});
    return assign(key,groupId);
}
bool Workspace::assign(const DocumentKey& key,Id groupId){
    if(!known(key)||(groupId&&!find(groupId)))return false;
    auto& placement=placements[key];
    placement.group=groupId;
    placement.touched=day();
    auto details=editDetails(groupId);
    if(!details||details->pin==Pin::none)placement.pinnedPath.clear();
    if(details)details->collapsed=false;
    return true;
}
bool Workspace::dissolve(Id groupId){
    if(!groups.erase(groupId))return false;
    for(auto& entry:placements)if(entry.second.group==groupId){entry.second.group=0;entry.second.pinnedPath.clear();}
    return true;
}
void Workspace::order(const std::vector<DocumentKey>& keys){
    std::set<DocumentKey> placed;
    Id index=1;
    for(const auto& key:keys)if(known(key)&&placed.insert(key).second){
        auto& placement=placements[key];
        placement.position=index++;
        placement.touched=day();
    }
}
void Workspace::resetOrder(const std::vector<DocumentKey>& keys){
    for(const auto& key:keys){
        auto location=placements.find(key);
        if(location!=placements.end())location->second.position=0;
    }
}
bool Workspace::propagate(const DocumentKey& previous,const DocumentKey& current,bool move){
    auto old=placements.find(previous);
    if(old==placements.end()||!known(current)||previous==current)return false;
    auto copy=old->second;
    copy.touched=day();
    copy.pinnedPath.clear();
    placements[current]=copy;
    if(move)placements.erase(old);
    return true;
}
bool Workspace::setPin(Id groupId,Pin mode){
    auto group=editDetails(groupId);
    if(!group)return false;
    group->pin=mode;
    if(mode==Pin::none)for(auto& [key,placement]:placements)
        if(placement.group==groupId)placement.pinnedPath.clear();
    return true;
}
bool Workspace::needsPinnedFile(const DocumentKey& key,const std::wstring& path)const{
    if(path.size()>maxPinnedPath||!storage::localFile(path)||isTemporary(key))return false;
    auto item=placements.find(key);
    if(item==placements.end())return false;
    auto group=find(item->second.group);
    return group&&group->pin!=Pin::none&&item->second.pinnedPath!=path;
}
bool Workspace::rememberPinnedFile(const DocumentKey& key,unsigned host,const std::wstring& path){
    if(host>2||!needsPinnedFile(key,path)||documentKey(host,path)!=key)return false;
    auto item=placements.find(key);
    item->second.host=host;
    item->second.pinnedPath=path;
    return true;
}
std::vector<std::wstring> Workspace::pinnedFiles(Id id,unsigned host)const{
    auto details=find(id);
    if(!details||details->pin==Pin::none)return {};
    std::vector<const Placement*> members;
    for(const auto& [key,item]:placements)
        if(item.group==id&&item.host==host&&!item.pinnedPath.empty())members.push_back(&item);
    std::stable_sort(members.begin(),members.end(),[](const auto* a,const auto* b){
        if(!a->position)return false;
        return !b->position||a->position<b->position;
    });
    std::vector<std::wstring> files;
    for(const auto* item:members)files.push_back(item->pinnedPath);
    return files;
}
void Workspace::compact(){
    std::set<Id> used;
    const auto today=day();
    for(auto entry=placements.begin();entry!=placements.end();){
        const auto& item=entry->second;
        if((!item.group&&!item.position)||(isTemporary(entry->first)&&today>item.touched&&today-item.touched>temporaryAge)){
            entry=placements.erase(entry);
        }else{
            if(item.group)used.insert(item.group);
            ++entry;
        }
    }
    for(auto entry=groups.begin();entry!=groups.end();){
        if(entry->second.pin==Pin::none&&!used.count(entry->first))entry=groups.erase(entry);else ++entry;
    }
}
bool Workspace::decode(const storage::Ini& input,Workspace& value){
    if(input.empty())return true;
    auto meta=input.find(L"metadata");
    if(meta==input.end()||storage::value(meta->second,L"schemaVersion")!=L"1")return false;
    value.next=std::max<Id>(1,id(storage::value(meta->second,L"next")));
    value.revision=static_cast<unsigned>(id(storage::value(meta->second,L"revision")));
    for(const auto& [section,fields]:input){
        if(section.rfind(L"group.",0)!=0)continue;
        auto groupId=id(section.substr(6));
        auto name=storage::decode(storage::value(fields,L"name"));
        const auto color=storage::number(fields,L"color",-1);
        if(!groupId||groupId>=value.next||name.empty()||name.size()>48||color<0||color>=6)return false;
        auto pin=storage::number(fields,L"pin",0);
        if(pin<0||pin>static_cast<long>(Pin::startup))return false;
        value.groups.emplace(groupId,Group{projectedScope,std::move(name),static_cast<unsigned>(color),
            storage::number(fields,L"collapsed",0)!=0,{},static_cast<Pin>(pin)});
    }
    for(const auto& [section,fields]:input){
        if(section.rfind(L"document.",0)!=0)continue;
        auto key=fromHex(section.substr(9));
        auto groupId=id(storage::value(fields,L"group"));
        if(!known(key)||(groupId&&!value.find(groupId)))return false;
        value.placements.emplace(key,Placement{groupId,id(storage::value(fields,L"position")),
            static_cast<unsigned>(id(storage::value(fields,L"touched"))),0,{}});
        auto path=storage::decode(storage::value(fields,L"pinnedPath"));
        auto host=storage::number(fields,L"host",-1);
        if(!path.empty()&&host>=0&&host<=2)value.rememberPinnedFile(key,static_cast<unsigned>(host),path);
    }
    return value.groups.size()<=groupLimit&&value.placements.size()<=documentLimit;
}
storage::Ini Workspace::encode()const{
    storage::Ini result;
    result[L"metadata"]={{L"schemaVersion",L"1"},{L"next",std::to_wstring(next)},{L"revision",std::to_wstring(revision)}};
    for(const auto& [groupId,g]:groups){
        result[L"group."+std::to_wstring(groupId)]={{L"name",storage::encode(g.name)},{L"color",std::to_wstring(g.color)},
            {L"collapsed",g.collapsed?L"1":L"0"},{L"pin",std::to_wstring(static_cast<unsigned>(g.pin))}};
    }
    for(const auto& [key,item]:placements){
        auto& fields=result[L"document."+hex(key)];
        fields={{L"group",std::to_wstring(item.group)},{L"position",std::to_wstring(item.position)},
            {L"touched",std::to_wstring(item.touched)}};
        if(!item.pinnedPath.empty()){
            fields[L"host"]=std::to_wstring(item.host);
            fields[L"pinnedPath"]=storage::encode(item.pinnedPath);
        }
    }
    return result;
}
bool Workspace::refresh(const storage::Store& store){
    bool read=false;
    auto ini=store.read(fileName,&read);
    if(!read)return false;
    const auto meta=ini.find(L"metadata");
    if(meta==ini.end()||static_cast<unsigned>(id(storage::value(meta->second,L"revision")))==revision)return false;
    Workspace incoming;
    if(!decode(ini,incoming))return false;
    *this=std::move(incoming);
    return true;
}
bool Workspace::commit(const storage::Store& store,const std::function<bool(Workspace&)>& edit){
    Workspace incoming;
    try{
        if(!store.update(fileName,[&](storage::Ini& ini){
            if(!decode(ini,incoming)||!edit(incoming))throw RejectedEdit{};
            incoming.compact();
            if(incoming.placements.size()>documentLimit)throw RejectedEdit{};
            size_t pathBytes=0;
            for(const auto& entry:incoming.placements)pathBytes+=entry.second.pinnedPath.size();
            if(pathBytes>pinnedPathBudget)throw RejectedEdit{};
            if(!++incoming.revision)++incoming.revision;
            ini=incoming.encode();
        }))return false;
    }catch(const RejectedEdit&){return false;}
    *this=std::move(incoming);
    return true;
}
}
