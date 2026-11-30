#pragma once
#include <algorithm>
#include <vector>
#include <limits>
namespace tablayout {
constexpr int minWidth=80,maxWidth=360;
constexpr int compactMinWidth=32,closeMinWidth=72;
constexpr int rowHeight=32;
inline bool validWidth(int width,int mode){return width>=minWidth&&width<=maxWidth&&mode>=0&&mode<=2;}
inline bool validAppearance(int accent,int style){return accent>=0&&accent<=2&&style>=0&&style<=1;}
inline int resized(int initial,int deltaPixels,int scale){
    return std::clamp(initial+static_cast<int>((static_cast<long long>(deltaPixels)*96)/std::max(1,scale)),minWidth,maxWidth);
}
inline int preferred(int width,int mode,int textWidth,int available,int count){
    width=std::clamp(width,minWidth,maxWidth);
    if(mode==1)return std::clamp(textWidth+46,minWidth,width);
    if(mode==2)return std::min(width,std::max(compactMinWidth,available/std::max(1,count)));
    return width;
}
// Fit the whole row in physical pixels, keeping manual widths as upper bounds.
// The stored 80..360 DIP preferences are never overwritten by this allocation.
inline std::vector<int> fitWidths(std::vector<int> caps,int available,int minimum){
    minimum=std::max(1,minimum);long long total=0;int high=minimum;
    for(auto& width:caps){width=std::max(minimum,width);total+=width;high=std::max(high,width);}
    if(caps.empty()||total<=available)return caps;
    if(static_cast<long long>(minimum)*static_cast<long long>(caps.size())>available)return std::vector<int>(caps.size(),minimum);
    int low=minimum;
    while(low<high){int middle=low+(high-low+1)/2;long long used=0;for(int cap:caps)used+=std::min(cap,middle);if(used<=available)low=middle;else high=middle-1;}
    auto widths=caps;int used=0;for(auto& width:widths){width=std::min(width,low);used+=width;}
    for(size_t i=0;i<widths.size()&&used<available;i++)if(widths[i]<caps[i]){widths[i]++;used++;}
    return widths;
}
struct Slot {int width=0,row=0;};
inline bool isManual(const std::vector<bool>& manual,int index){return index<(int)manual.size()&&manual[index];}
inline std::vector<int> fitPreferred(const std::vector<int>& caps,int available,int minimum,const std::vector<bool>& manual){
    std::vector<int> result(caps.size(),minimum),fixed,normal;
    for(int i=0;i<(int)caps.size();i++)(isManual(manual,i)?fixed:normal).push_back(caps[i]);
    long long fixedTotal=0;for(int width:fixed)fixedTotal+=width;
    int budget=available-(int)normal.size()*minimum;
    if(fixedTotal>budget)fixed=fitWidths(std::move(fixed),budget,minimum);
    int fixedUsed=0;for(int width:fixed)fixedUsed+=width;
    normal=fitWidths(std::move(normal),available-fixedUsed,minimum);
    size_t f=0,n=0;for(int i=0;i<(int)caps.size();i++)result[i]=isManual(manual,i)?fixed[f++]:normal[n++];
    return result;
}
inline int rowCount(const std::vector<int>& caps,int available,int minimum,bool shrink,bool wrap,const std::vector<bool>& manual={}){
    if(!wrap||caps.empty())return 1;
    long long total=0;for(int i=0;i<(int)caps.size();i++)total+=shrink&&!isManual(manual,i)?minimum:caps[i];
    return total>available?2:1;
}
// At most two rows; beyond their capacity, the existing scroll/list fallback remains.
inline std::vector<Slot> arrange(const std::vector<int>& caps,int available,int minimum,bool shrink,int rows,int offset=0,int firstRowExtra=0,const std::vector<bool>& manual={}){
    std::vector<Slot> result;rows=std::clamp(rows,1,2);
    if(available<minimum||offset<0||offset>=(int)caps.size())return result;
    int firstRoom=available+(rows==2?std::max(0,firstRowExtra):0);
    if(shrink){
        int firstCapacity=firstRoom/minimum,lastCapacity=available/minimum;
        int count=std::min((int)caps.size()-offset,firstCapacity+(rows==2?lastCapacity:0)),first=count;
        if(rows==2&&count>1){
            first=(int)((static_cast<long long>(count)*firstRoom+firstRoom+available-1)/(firstRoom+available));
            first=std::clamp(first,std::max(1,count-lastCapacity),std::min(firstCapacity,count-1));
            long long total=0,upper=0,best=std::numeric_limits<long long>::max();
            for(int i=0;i<count;i++)total+=isManual(manual,offset+i)?caps[offset+i]:minimum;
            for(int split=1;split<count;split++){
                upper+=isManual(manual,offset+split-1)?caps[offset+split-1]:minimum;
                if(split>firstCapacity||count-split>lastCapacity||upper>firstRoom||total-upper>available)continue;
                long long score=upper*available-(total-upper)*firstRoom;if(score<0)score=-score;
                if(score<=best){best=score;first=split;}
            }
        }
        for(int row=0,start=offset;row<rows&&start<offset+count;row++){
            int length=row==0?first:count-first;
            std::vector<bool> fixed;for(int i=start;i<start+length;i++)fixed.push_back(isManual(manual,i));
            auto fit=fitPreferred(std::vector<int>(caps.begin()+start,caps.begin()+start+length),row==0?firstRoom:available,minimum,fixed);
            for(int width:fit)result.push_back({width,row});start+=length;
        }
    }else{
        int row=0,used=0,room=firstRoom;
        for(int i=offset;i<(int)caps.size();i++){
            int width=std::min(caps[i],room);
            bool finalTabNeedsControls=row==0&&rows==2&&i==(int)caps.size()-1&&!result.empty()&&used+width>available;
            if((used+width>room||finalTabNeedsControls)&&row+1<rows){row++;used=0;room=available;width=std::min(caps[i],room);}
            if(room-used<minimum)break;
            width=std::min(width,room-used);result.push_back({width,row});used+=width;
        }
    }
    return result;
}
}
