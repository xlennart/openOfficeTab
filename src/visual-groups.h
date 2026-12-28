#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstddef>
#include <utility>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace visualgroups {
using Id = unsigned long long;
using DocumentKey = std::array<std::uint8_t,16>;
inline bool known(const DocumentKey& key){return key!=DocumentKey{};}
inline bool isTemporary(const DocumentKey& key){return (key.front()&0x80)!=0;}
enum class Pin { none, manual, startup };
struct Group {
    unsigned scope=0; // existing same-app window group, never an HWND or COM ID
    std::wstring name;
    unsigned color=0;
    bool collapsed=false;
    std::set<Id> members;
    Pin pin=Pin::none;
};
struct Entry {
    Id tab=0, group=0; // exactly one header (tab==0) or one ordinary tab
    size_t count=0;
};
class State {
    Id next=1;
    std::map<Id,Group> groups;
public:
    const std::map<Id,Group>& all()const{return groups;}
    const Group* find(Id id)const{auto i=groups.find(id);return i==groups.end()?nullptr:&i->second;}
    Group* find(Id id){auto i=groups.find(id);return i==groups.end()?nullptr:&i->second;}
    void projectMember(Id group,Id tab,const Group& details){
        auto entry=groups.try_emplace(group,details).first;
        entry->second.members.insert(tab);
    }
    Id of(unsigned scope,Id tab)const{
        if(!scope||!tab)return 0;
        for(const auto& item:groups)if(item.second.scope==scope&&item.second.members.count(tab))return item.first;
        return 0;
    }
    void remove(Id tab){
        for(auto i=groups.begin();i!=groups.end();){i->second.members.erase(tab);if(i->second.members.empty())i=groups.erase(i);else ++i;}
    }
    bool assign(unsigned scope,Id tab,Id target){
        auto g=find(target);if(!g||!scope||!tab||g->scope!=scope)return false;
        if(of(scope,tab)==target)return true;
        remove(tab);g=find(target);if(!g)return false;
        g->members.insert(tab);g->collapsed=false;return true;
    }
    Id create(unsigned scope,Id tab,std::wstring name){
        if(!scope||!tab)return 0;
        remove(tab);Id id=next++;
        Group g;g.scope=scope;g.name=std::move(name);g.color=static_cast<unsigned>((id-1)%6);g.members.insert(tab);
        groups.emplace(id,std::move(g));return id;
    }
    void dissolve(Id id){groups.erase(id);}
    bool toggle(Id id){auto g=find(id);if(!g)return false;g->collapsed=!g->collapsed;return true;}
    bool expand(unsigned scope,Id tab){
        auto g=find(of(scope,tab));if(!g||!g->collapsed)return false;g->collapsed=false;return true;
    }
    // A document that permanently leaves its original same-app group must not
    // retain membership in an unrelated span of tabs. Do not observe a
    // temporary mixed-office snapshot here; use the complete local view list.
    void retain(const std::map<Id,unsigned>& live){
        for(auto i=groups.begin();i!=groups.end();){
            auto& g=i->second;
            for(auto m=g.members.begin();m!=g.members.end();){
                auto l=live.find(*m);if(l==live.end()||l->second!=g.scope)m=g.members.erase(m);else ++m;
            }
            if(g.members.empty())i=groups.erase(i);else ++i;
        }
    }
    std::vector<Entry> project(unsigned scope,const std::vector<Id>& order,bool respectCollapse=true)const{
        std::vector<Entry> result;std::set<Id> emitted;
        for(auto tab:order){
            Id id=of(scope,tab);if(!id){result.push_back({tab,0,0});continue;}
            if(!emitted.insert(id).second)continue;
            const auto& g=*find(id);size_t count=0;
            for(auto member:order)if(g.members.count(member))++count;
            result.push_back({0,id,count});
            if(!respectCollapse||!g.collapsed)for(auto member:order)if(g.members.count(member))result.push_back({member,id,0});
        }
        return result;
    }
    std::vector<Id> ordered(unsigned scope,const std::vector<Id>& order)const{
        std::vector<Id> result;for(auto e:project(scope,order,false))if(e.tab)result.push_back(e.tab);return result;
    }
    // Move a whole visual subgroup before the destination subgroup/tab; zero
    // means after all siblings. The existing real group never changes.
    std::vector<Id> move(unsigned scope,const std::vector<Id>& order,Id moving,Id beforeTab,bool after=false)const{
        auto flat=ordered(scope,order);
        auto source=find(moving);if(!source||source->scope!=scope||source->members.count(beforeTab))return flat;
        if(beforeTab){
            auto target=of(scope,beforeTab);
            if(target){
                if(after){for(auto tab:flat)if(of(scope,tab)==target)beforeTab=tab;}
                else{for(auto tab:flat)if(of(scope,tab)==target){beforeTab=tab;break;}}
            }
            if(std::find(flat.begin(),flat.end(),beforeTab)==flat.end())return flat;
        }
        std::vector<Id> block,rest;
        for(auto tab:flat)(source->members.count(tab)?block:rest).push_back(tab);
        auto at=beforeTab?std::find(rest.begin(),rest.end(),beforeTab):rest.end();
        if(after&&at!=rest.end())++at;
        rest.insert(at,block.begin(),block.end());return rest;
    }
};
}
