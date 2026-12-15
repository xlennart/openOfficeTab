#pragma once
#include "com.h"
#include <array>
namespace tabcolor {
inline COLORREF defaultBackground(){return RGB(240,240,240);}
// The blended dark strip, its rounded gutters and the ribbon seam are one
// surface. Independent panels may retain their intentional card contrast.
inline COLORREF surround(bool dark){return dark?RGB(38,38,38):RGB(237,235,233);}
inline COLORREF background(bool dark,bool blended,COLORREF custom,bool useCustom){return dark?(blended?surround(true):RGB(39,39,39)):(blended||useCustom?custom:RGB(255,255,255));}
inline COLORREF workspaceColor(const std::array<COLORREF,4>& samples,bool dark){
    std::array<int,3> minimum{255,255,255},maximum{},sum{};
    for(COLORREF sample:samples){
        if(sample==CLR_INVALID)return CLR_INVALID;
        std::array<int,3> channels{GetRValue(sample),GetGValue(sample),GetBValue(sample)};
        auto range=std::minmax_element(channels.begin(),channels.end());
        // Reject likely page white, black, saturated content and the opposite theme.
        if(*range.second-*range.first>20||*range.first<(dark?5:160)||*range.second>(dark?115:248))
            return CLR_INVALID;
        for(size_t c=0;c<channels.size();++c){
            minimum[c]=std::min(minimum[c],channels[c]);
            maximum[c]=std::max(maximum[c],channels[c]);
            sum[c]+=channels[c];
        }
    }
    for(size_t c=0;c<minimum.size();++c)if(maximum[c]-minimum[c]>5)return CLR_INVALID;
    return RGB(sum[0]/4,sum[1]/4,sum[2]/4);
}
inline bool parse(const std::wstring& value,COLORREF& color){
    size_t start=!value.empty()&&value[0]==L'#'?1:0;if(value.size()!=start+6)return false;
    unsigned rgb=0;for(size_t i=start;i<value.size();i++){wchar_t c=value[i];unsigned digit;
        if(c>=L'0'&&c<=L'9')digit=c-L'0';else if(c>=L'A'&&c<=L'F')digit=c-L'A'+10;else if(c>=L'a'&&c<=L'f')digit=c-L'a'+10;else return false;rgb=(rgb<<4)|digit;}
    color=RGB((rgb>>16)&255,(rgb>>8)&255,rgb&255);return true;
}
inline std::wstring format(COLORREF color){wchar_t text[8];swprintf_s(text,L"#%02X%02X%02X",GetRValue(color),GetGValue(color),GetBValue(color));return text;}
inline COLORREF foreground(COLORREF bg){return (299*GetRValue(bg)+587*GetGValue(bg)+114*GetBValue(bg))<140000?RGB(245,245,245):RGB(50,50,50);}
}
