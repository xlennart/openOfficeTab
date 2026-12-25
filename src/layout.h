#pragma once
#include <algorithm>
#include <vector>
#include <limits>
namespace tablayout {
constexpr int minWidth=80,maxWidth=360;
constexpr int compactMinWidth=32,closeMinWidth=72;
constexpr int rowHeight=32,maxRowsLimit=6;
constexpr int sidebarRowHeight=38;
constexpr int sidebarButtonSize=28;
inline bool sideDock(int position){return position==0||position==2;}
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
// Choose the smallest row count that can honor manual widths and minimum
// automatic widths. Only the final row reserves space for the action buttons.
inline int rowCount(const std::vector<int>& caps,int available,int minimum,bool shrink,bool wrap,const std::vector<bool>& manual={},int maxRows=4,int extra=0){
    if(!wrap||caps.empty()||available<minimum)return 1;
    maxRows=std::clamp(maxRows,2,maxRowsLimit);
    for(int rows=1;rows<maxRows;rows++){
        int index=0;
        for(int row=0;row<rows&&index<(int)caps.size();row++){
            int room=available+(row+1<rows?std::max(0,extra):0),used=0;
            while(index<(int)caps.size()){
                int need=std::min(room,shrink&&!isManual(manual,index)?minimum:caps[index]);
                if(used+need>room)break;
                used+=need;index++;
            }
        }
        if(index==(int)caps.size())return rows;
    }
    return maxRows;
}
// Ordered contiguous rows, with manual widths preferred over automatic widths.
// Beyond the configured limit, keep the existing wheel/document-list fallback.
inline std::vector<Slot> arrange(const std::vector<int>& caps,int available,int minimum,bool shrink,int rows,int offset=0,int firstRowExtra=0,const std::vector<bool>& manual={}){
    std::vector<Slot> result;rows=std::clamp(rows,1,maxRowsLimit);minimum=std::max(1,minimum);
    if(available<minimum||offset<0||offset>=(int)caps.size())return result;
    std::vector<int> rooms(rows,available);for(int row=0;row+1<rows;row++)rooms[row]+=std::max(0,firstRowExtra);
    if(shrink){
        int capacity=0;for(int room:rooms)capacity+=room/minimum;
        int count=std::min((int)caps.size()-offset,capacity);
        // Empty trailing rows can occur while scrolling near the end. Keep the
        // controls on the final row, and avoid inventing or reordering documents.
        int occupied=std::min(rows,count);
        std::vector<long long> prefix(count+1);for(int i=0;i<count;i++)prefix[i+1]=prefix[i]+(isManual(manual,offset+i)?caps[offset+i]:minimum);
        long double totalRoom=0;for(int row=0;row<occupied;row++)totalRoom+=rooms[row];
        const long double infinity=std::numeric_limits<long double>::max();
        std::vector<std::vector<long double>> cost(occupied+1,std::vector<long double>(count+1,infinity));
        std::vector<std::vector<int>> split(occupied+1,std::vector<int>(count+1,-1));cost[0][0]=0;
        for(int row=1;row<=occupied;row++)for(int end=row;end<=count;end++){
            int room=rooms[row-1];
            for(int begin=std::max(row-1,end-room/minimum);begin<end;begin++){
                if(cost[row-1][begin]==infinity)continue;
                long double required=static_cast<long double>(prefix[end]-prefix[begin]);
                long double excess=std::max(0.0L,required-room);
                long double balance=required*totalRoom-static_cast<long double>(prefix[count])*room;
                long double score=cost[row-1][begin]+excess*excess*1.0e12L+balance*balance;
                if(score<=cost[row][end]){cost[row][end]=score;split[row][end]=begin;}
            }
        }
        std::vector<int> boundaries(occupied+1);boundaries[occupied]=count;
        for(int row=occupied;row>0;row--)boundaries[row-1]=split[row][boundaries[row]];
        for(int row=0;row<occupied;row++){
            int start=offset+boundaries[row],end=offset+boundaries[row+1];
            std::vector<bool> fixed;for(int i=start;i<end;i++)fixed.push_back(isManual(manual,i));
            auto fit=fitPreferred(std::vector<int>(caps.begin()+start,caps.begin()+end),rooms[row],minimum,fixed);
            for(int width:fit)result.push_back({width,row});
        }
    }else{
        int row=0,used=0,room=rooms[0];
        for(int i=offset;i<(int)caps.size();i++){
            int width=std::min(caps[i],room);
            if(used+width>room&&row+1<rows){row++;used=0;room=rooms[row];width=std::min(caps[i],room);}
            if(room-used<minimum)break;
            width=std::min(width,room-used);result.push_back({width,row});used+=width;
        }
    }
    return result;
}
}
