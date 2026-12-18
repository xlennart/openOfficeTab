#include "../src/ribbon-shadow.h"
#include <cassert>
#include <iostream>

// Fake Office host: [bar, shadow, dock] (top to bottom), like the real window tree seen under Word's frame.
//   dock   "MsoCommandBarDock"  ribbon + the strip reserved for our bar, y 0..220
//   bar    our tab bar,         y 180..220
//   shadow "DropShadow"         6 px under the dock, y 220..226
namespace {
LRESULT CALLBACK plainProc(HWND window,UINT message,WPARAM wParam,LPARAM lParam){return DefWindowProcW(window,message,wParam,lParam);}
void registerClass(const wchar_t* name){
    WNDCLASSW cls{};cls.lpfnWndProc=plainProc;cls.hInstance=GetModuleHandleW(nullptr);cls.lpszClassName=name;
    RegisterClassW(&cls);
}
HWND child(HWND parent,const wchar_t* cls,int x,int y,int w,int h){
    return CreateWindowExW(0,cls,L"",WS_CHILD|WS_VISIBLE,x,y,w,h,parent,nullptr,GetModuleHandleW(nullptr),nullptr);
}
int yOf(HWND host,HWND window){RECT r{};bool ok=ribbonshadow::rectInHost(host,window,r);assert(ok);(void)ok;return r.top;}
void moveTo(HWND window,int y){SetWindowPos(window,nullptr,0,y,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);}
void resize(HWND window,int y,int height){SetWindowPos(window,nullptr,0,y,800,height,SWP_NOZORDER|SWP_NOACTIVATE);}
HWND firstChild(HWND host){return GetWindow(host,GW_CHILD);}
void toTop(HWND window){SetWindowPos(window,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);}
void toBottom(HWND window){SetWindowPos(window,HWND_BOTTOM,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);}
HWND below(HWND window){return GetWindow(window,GW_HWNDNEXT);}
}

int main(){
    registerClass(L"RibbonShadowTestHost");registerClass(ribbonshadow::dockClass);registerClass(ribbonshadow::shadowClass);registerClass(L"RibbonShadowTestBar");
    HWND host=CreateWindowExW(0,L"RibbonShadowTestHost",L"",WS_POPUP,100,100,800,600,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
    assert(host);
    HWND dock=child(host,ribbonshadow::dockClass,0,0,800,220);
    HWND shadow=child(host,ribbonshadow::shadowClass,0,220,800,6);
    HWND bar=child(host,L"RibbonShadowTestBar",0,180,800,40);
    assert(dock&&shadow&&bar);
    toBottom(dock);toTop(shadow);toTop(bar); // child windows are created at the bottom of the Z-order: set it explicitly
    assert(firstChild(host)==bar&&below(bar)==shadow&&below(shadow)==dock);

    bool wanted=true;int barTop=180;
    ribbonshadow::Controller controller;
    controller.target=[&](int& top){if(!wanted)return false;top=barTop;return true;};

    // Moved under the ribbon, above the bar
    controller.apply(host,bar);
    assert(yOf(host,shadow)==180&&firstChild(host)==shadow&&below(shadow)==bar&&controller.shadowWindow()==shadow);

    // Office puts it back under the dock: corrected on the fly, no polling involved
    moveTo(shadow,220);
    assert(yOf(host,shadow)==180);

    // Hidden: back where Office keeps it, directly under the bar again, and no longer intercepted
    wanted=false;controller.apply(host,bar);
    assert(yOf(host,shadow)==220&&below(bar)==shadow&&firstChild(host)==bar&&controller.shadowWindow()==nullptr);
    moveTo(shadow,50);assert(yOf(host,shadow)==50);moveTo(shadow,220);

    // Shown again
    wanted=true;controller.apply(host,bar);
    assert(yOf(host,shadow)==180&&firstChild(host)==shadow);

    // Ribbon collapsed: dock and bar move up, the shadow follows the bar instead of using a stale position
    resize(dock,0,100);moveTo(bar,60);barTop=60;
    controller.apply(host,bar);
    assert(yOf(host,shadow)==60);
    // ... and a restore while collapsed uses the live dock bottom, not the 220/180 seen before
    wanted=false;controller.apply(host,bar);
    assert(yOf(host,shadow)==100&&below(bar)==shadow);
    // Ribbon expanded again
    resize(dock,0,220);moveTo(bar,180);barTop=180;wanted=true;
    controller.apply(host,bar);
    assert(yOf(host,shadow)==180&&firstChild(host)==shadow);

    // Top to bottom: the dock now holds only the ribbon, the shadow is handed back at its bottom edge
    resize(dock,0,180);wanted=false;controller.apply(host,bar);
    assert(yOf(host,shadow)==180&&below(bar)==shadow);
    moveTo(shadow,300);assert(yOf(host,shadow)==300);
    resize(dock,0,220);moveTo(shadow,220);

    // Unmount: restore before the bar is destroyed, nothing keeps pointing at the controller
    wanted=true;controller.apply(host,bar);assert(yOf(host,shadow)==180);
    controller.restore();
    assert(yOf(host,shadow)==220&&below(bar)==shadow);
    DestroyWindow(bar);
    moveTo(shadow,40);assert(yOf(host,shadow)==40);moveTo(shadow,220);

    // A controller going out of scope restores as well
    HWND bar2=child(host,L"RibbonShadowTestBar",0,180,800,40);
    toTop(bar2);
    {
        ribbonshadow::Controller scoped;
        scoped.target=[&](int& top){top=180;return true;};
        scoped.apply(host,bar2);assert(yOf(host,shadow)==180);
    }
    assert(yOf(host,shadow)==220&&below(bar2)==shadow);
    moveTo(shadow,10);assert(yOf(host,shadow)==10);moveTo(shadow,220);

    // The shadow window disappears while attached: no crash, nothing left to restore
    ribbonshadow::Controller lost;
    lost.target=[&](int& top){top=180;return true;};
    lost.apply(host,bar2);assert(lost.shadowWindow()==shadow);
    DestroyWindow(shadow);
    assert(lost.shadowWindow()==nullptr);
    lost.apply(host,bar2);lost.restore();

    // No shadow window at all (other Office builds): apply does nothing
    ribbonshadow::Controller none;
    none.target=[&](int& top){top=180;return true;};
    none.apply(host,bar2);assert(none.shadowWindow()==nullptr);

    DestroyWindow(host);
    std::cout<<"ribbon shadow tests passed\n";
    return 0;
}
