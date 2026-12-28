#pragma once
#include <cstdint>

namespace visualgroups {
inline constexpr unsigned hoverToGroupMs=650;
inline bool groupingZone(int leading,int across,int length,int breadth){
    return length>0&&breadth>0&&leading*5>=length&&leading*5<length*4&&
        across*10>=breadth&&across*10<breadth*9;
}

struct GroupDropTarget {
    unsigned long long tab=0,group=0;
    bool operator==(const GroupDropTarget& other)const{return tab==other.tab&&group==other.group;}
};

class GroupDwell {
    GroupDropTarget candidate{};
    int x=0,y=0;
    std::uint64_t since=0;
    bool armed=false;
    bool nearby(int px,int py,int slop)const{
        return px>=x-slop&&px<=x+slop&&py>=y-slop&&py<=y+slop;
    }
public:
    bool observe(GroupDropTarget next,int px,int py,int slop,std::uint64_t now){
        if(next==candidate&&(!next.tab||nearby(px,py,slop)))return false;
        candidate=next;
        x=px;
        y=py;
        since=now;
        armed=false;
        return true;
    }
    void reset(){*this={};}
    bool pending()const{return candidate.tab!=0&&!armed;}
    bool mature(std::uint64_t now){
        if(!pending()||now-since<hoverToGroupMs)return false;
        armed=true;
        return true;
    }
    GroupDropTarget ready()const{return armed?candidate:GroupDropTarget{};}
    bool matches(GroupDropTarget next,int px,int py,int slop)const{
        return armed&&candidate==next&&nearby(px,py,slop);
    }
};
}
