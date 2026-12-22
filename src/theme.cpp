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
    const int left=region.left+innerInset,first=region.top+upper;
    const int width=outerInset-innerInset+1;
    const int last=std::min<int>(region.bottom-innerInset-1,region.top+lower+MulDiv(80,scale,96));
    HDC screen=GetDC(nullptr);
    if(!screen)return CLR_INVALID;
    HDC patch=CreateCompatibleDC(screen);
    HBITMAP pixels=patch?CreateCompatibleBitmap(screen,width,last-first+1):nullptr;
    HGDIOBJ original=pixels?SelectObject(patch,pixels):nullptr;
    const bool copied=original&&original!=HGDI_ERROR&&BitBlt(patch,0,0,width,last-first+1,screen,left,first,SRCCOPY);
    ReleaseDC(nullptr,screen);
    COLORREF color=CLR_INVALID;
    // A control near the top of the viewport can interrupt an otherwise
    // usable gutter. Try another patch along the same edge before giving up.
    if(copied)for(int offsetDip:{0,40,80}){
        const int offset=MulDiv(offsetDip,scale,96);
        const int top=region.top+upper+offset,bottom=region.top+lower+offset;
        if(bottom>last)break;
        const POINT points[]{{region.left+innerInset,top},{region.left+outerInset,top},
                             {region.left+innerInset,bottom},{region.left+outerInset,bottom}};
        if(std::any_of(std::begin(points),std::end(points),[&](POINT point){return WindowFromPoint(point)!=workspace.view;}))
            continue;
        std::array<COLORREF,4> colors{};
        for(size_t i=0;i<colors.size();++i)colors[i]=GetPixel(patch,points[i].x-left,points[i].y-first);
        color=tabcolor::workspaceColor(colors,dark);
        if(color!=CLR_INVALID)break;
    }
    if(original&&original!=HGDI_ERROR)SelectObject(patch,original);
    if(pixels)DeleteObject(pixels);
    if(patch)DeleteDC(patch);
    return GetForegroundWindow()==root?color:CLR_INVALID;
}
bool matchesWorkspace(const Settings& settings){
    return settings.themeMode==0&&(settings.barStyle==1||settings.grayPanel)&&!settings.customBarColor;
}
}

bool Session::darkMode()const{return officetheme::dark(settings.themeMode,officeTheme,systemDark);}
COLORREF Session::sampledWorkspaceColor(HWND root)const{
    if(host!=Host::Word||!matchesWorkspace(settings))return CLR_INVALID;
    const HMONITOR monitor=root?MonitorFromWindow(root,MONITOR_DEFAULTTONULL):activeWorkspaceMonitor;
    const auto found=wordWorkspacePalettes.find(monitor);
    return found!=wordWorkspacePalettes.end()&&found->second.matches(officeTheme,darkMode())?found->second.color:CLR_INVALID;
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
    auto previous=darkMode();auto surface=surroundColor();
    officeTheme=officetheme::office();systemDark=officetheme::windowsDark();
    if(host==Host::Word)
        workspaceTransparency=officetheme::read(L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",L"EnableTransparency",1)!=0;
    bool changed=previous!=darkMode()||surface!=surroundColor();
    if(changed)redraw();return changed;
}
void Session::refreshWordWorkspace(){
    if(host!=Host::Word||!matchesWorkspace(settings)||!settings.visible||windowFrameBusy()||GetCapture())return;
    const auto view=find(activeId);
    if(!view||!view->hwnd||GetForegroundWindow()!=view->hwnd)return;
    const HMONITOR monitor=MonitorFromWindow(view->hwnd,MONITOR_DEFAULTTONULL);
    if(!monitor)return;
    activeWorkspaceMonitor=monitor;
    const bool dark=darkMode();
    auto& palette=wordWorkspacePalettes[monitor];
    // A document switch exposes another viewport, but its surrounding material
    // comes from the same Office theme and monitor. Keep its color across tabs.
    if(palette.matches(officeTheme,dark)&&palette.transparency==workspaceTransparency)return;
    const auto now=GetTickCount64();
    if(palette.attemptedAt&&now-palette.attemptedAt<500)return;
    HIGHCONTRASTW contrast{sizeof(contrast)};
    if(!SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(contrast),&contrast,0)||(contrast.dwFlags&HCF_HIGHCONTRASTON))return;
    palette.attemptedAt=now;
    const auto color=sampleWordWorkspace(view->hwnd,dark);
    // Occlusion and transient Word layout can invalidate a sample. Retain the
    // last valid color until a fresh sample for the same theme succeeds.
    if(color==CLR_INVALID)return;
    const auto previous=surroundColor(view->hwnd);
    palette={color,officeTheme,dark,workspaceTransparency,now};
    if(color!=previous)redraw();
}
bool Session::setThemeMode(int mode){if(stopped||mode<0||mode>3)return false;settings.themeMode=mode;settings.dark=mode==2;pollTheme(true);settings.save();redraw();return true;}
bool Session::setFrameCloseAction(int action){if(stopped||action<0||action>2)return false;settings.frameCloseAction=action;return settings.save();}
