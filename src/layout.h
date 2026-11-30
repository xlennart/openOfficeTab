#pragma once
#include <algorithm>
#include <vector>
namespace tablayout {
constexpr int minWidth=80,maxWidth=360;
constexpr int compactMinWidth=32,closeMinWidth=72;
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
}
