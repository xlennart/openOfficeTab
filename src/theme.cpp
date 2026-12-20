#include "model.h"
#include "theme.h"
#include "tab-color.h"
#include "window-layout.h"

namespace {
COLORREF sampleWordWorkspace(HWND root,bool dark){
    windowlayout::PhysicalCoordinates coordinates;
    RECT frame{};
    if(!GetWindowRect(root,&frame))return CLR_INVALID;
    const int scale=dpi(root),innerInset=MulDiv(8,scale,96),outerInset=MulDiv(14,scale,96);
    const int upper=MulDiv(42,scale,96),lower=MulDiv(63,scale,96);
    struct Workspace {HWND view=nullptr;RECT bounds{};bool ambiguous=false;};Workspace workspace;
    EnumChildWindows(root,[](HWND child,LPARAM argument)->BOOL{
        wchar_t type[16]{};
        if(!IsWindowVisible(child)||GetWindowThreadProcessId(child,nullptr)!=GetCurrentThreadId()||
           !GetClassNameW(child,type,_countof(type))||wcscmp(type,L"_WwG"))return TRUE;
        auto& result=*reinterpret_cast<Workspace*>(argument);
        if(result.view){result.ambiguous=true;return FALSE;}
        if(GetWindowRect(child,&result.bounds))result.view=child;
        return TRUE;
    },reinterpret_cast<LPARAM>(&workspace));
    if(!workspace.view||workspace.ambiguous)return CLR_INVALID;
    RECT region{};
    if(!IntersectRect(&region,&workspace.bounds,&frame)||!EqualRect(&region,&workspace.bounds)||
       region.right-region.left<8*outerInset||region.bottom-region.top<2*lower)return CLR_INVALID;
    HDC screen=GetDC(nullptr);
    if(!screen)return CLR_INVALID;
    COLORREF color=CLR_INVALID;
    // A control near the top of the viewport can interrupt an otherwise
    // usable gutter. Try another patch along the same edge before giving up.
    for(int offsetDip:{0,40,80}){
        const int offset=MulDiv(offsetDip,scale,96);
        const int top=region.top+upper+offset,bottom=region.top+lower+offset;
        if(bottom>=region.bottom-innerInset)break;
        const POINT points[]{{region.left+innerInset,top},{region.left+outerInset,top},
                             {region.left+innerInset,bottom},{region.left+outerInset,bottom}};
        if(std::any_of(std::begin(points),std::end(points),[&](POINT point){return WindowFromPoint(point)!=workspace.view;}))
            continue;
        std::array<COLORREF,4> pixels{};
        for(size_t i=0;i<pixels.size();++i)pixels[i]=GetPixel(screen,points[i].x,points[i].y);
        color=tabcolor::workspaceColor(pixels,dark);
        if(color!=CLR_INVALID)break;
    }
    ReleaseDC(nullptr,screen);
    return GetForegroundWindow()==root?color:CLR_INVALID;
}
}

bool Session::darkMode()const{return officetheme::dark(settings.themeMode,officeTheme,systemDark);}
COLORREF Session::sampledWorkspaceColor(HWND root)const{
    if(host==Host::Word&&settings.themeMode==0&&settings.barStyle==1&&!settings.customBarColor&&(!root||root==wordWorkspaceRoot))
        return wordWorkspaceBackground;
    return CLR_INVALID;
}
COLORREF Session::surroundColor(HWND root)const{
    if(auto sampled=sampledWorkspaceColor(root);sampled!=CLR_INVALID)return sampled;
    if(darkMode()&&settings.themeMode==0&&officeTheme==3)return RGB(68,68,68);
    return tabcolor::surround(darkMode());
}
COLORREF Session::barBackground(HWND root)const{
    if(auto sampled=sampledWorkspaceColor(root);sampled!=CLR_INVALID)return sampled;
    const bool dark=darkMode(),blended=settings.barStyle==1;
    if((dark&&blended)||(!blended&&settings.grayPanel&&(dark||!settings.customBarColor)))return surroundColor(root);
    return tabcolor::background(dark,blended,settings.barColor,settings.customBarColor);
}
bool Session::pollTheme(bool force){
    auto now=GetTickCount64();if(!force&&now-lastThemePoll<500)return false;lastThemePoll=now;
    auto previous=darkMode();auto surface=surroundColor();HWND before=wordWorkspaceRoot;
    officeTheme=officetheme::office();systemDark=officetheme::windowsDark();
    auto view=host==Host::Word?find(activeId):nullptr;
    HIGHCONTRASTW contrast{sizeof(contrast)};
    if(view&&settings.themeMode==0&&settings.barStyle==1&&!settings.customBarColor&&settings.visible&&
       SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(contrast),&contrast,0)&&!(contrast.dwFlags&HCF_HIGHCONTRASTON)){
        wordWorkspaceRoot=view->hwnd;
        if(before!=wordWorkspaceRoot||previous!=darkMode())wordWorkspaceBackground=CLR_INVALID;
        if(wordWorkspaceRoot&&GetForegroundWindow()==wordWorkspaceRoot&&!windowFrameBusy())
            wordWorkspaceBackground=sampleWordWorkspace(wordWorkspaceRoot,darkMode());
    }else{
        wordWorkspaceRoot=nullptr;wordWorkspaceBackground=CLR_INVALID;
    }
    bool changed=previous!=darkMode()||surface!=surroundColor()||before!=wordWorkspaceRoot;
    if(changed)redraw();return changed;
}
bool Session::setThemeMode(int mode){if(stopped||mode<0||mode>3)return false;settings.themeMode=mode;settings.dark=mode==2;pollTheme(true);settings.save();redraw();return true;}
bool Session::setFrameCloseAction(int action){if(stopped||action<0||action>2)return false;settings.frameCloseAction=action;return settings.save();}
