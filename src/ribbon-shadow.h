#pragma once
#include <windows.h>
#include <commctrl.h>
#include <functional>

// Office draws the ribbon's drop shadow in a "DropShadow" child window that sits under the whole top dock. With a top tab
// bar, that dock also holds the strip reserved for our bar, so the ribbon's bottom edge and shadow end up under the bar.
// Controller keeps that window at the top edge of our bar instead (above the bar in the Z-order), and puts it back where
// Office keeps it as soon as it is no longer wanted. There is no timer: the window is subclassed and the position Office
// gives it (WM_WINDOWPOSCHANGING) is corrected as it is being set.
namespace ribbonshadow {

inline constexpr wchar_t shadowClass[]=L"DropShadow";
inline constexpr wchar_t dockClass[]=L"MsoCommandBarDock";
inline constexpr UINT_PTR subclassId=0x4F53;

inline bool rectInHost(HWND host,HWND window,RECT& rect){
    if(!host||!window||!IsWindow(host)||!IsWindow(window)||!GetWindowRect(window,&rect))return false;
    MapWindowPoints(nullptr,host,reinterpret_cast<POINT*>(&rect),2);
    return true;
}

// Bottom edge of the top dock in host client coordinates: where Office itself places the shadow. Always read live, so a
// ribbon that was resized, collapsed or expanded since we moved the shadow is taken into account.
inline bool dockBottom(HWND host,int& bottom){
    bool found=false;int topMost=0;
    for(HWND dock=FindWindowExW(host,nullptr,dockClass,nullptr);dock;dock=FindWindowExW(host,dock,dockClass,nullptr)){
        RECT rect{};
        if(!(GetWindowLongPtrW(dock,GWL_STYLE)&WS_VISIBLE)||!rectInHost(host,dock,rect)||rect.bottom<=rect.top)continue;
        if(!found||rect.top<topMost){found=true;topMost=rect.top;bottom=rect.bottom;}
    }
    return found;
}

class Controller{
public:
    // True while the bar is a visible top bar; top is then the bar's top edge in host client coordinates.
    std::function<bool(int&)> target;
    Controller()=default;
    Controller(const Controller&)=delete;
    Controller& operator=(const Controller&)=delete;
    ~Controller(){restore();}

    HWND shadowWindow()const{return shadow;}

    void apply(HWND hostWindow,HWND barWindow){
        int top=0;
        if(!hostWindow||!barWindow||!target||!target(top)){restore();return;}
        if(host!=hostWindow)restore();
        host=hostWindow;bar=barWindow;
        if(!shadow||!IsWindow(shadow)){
            shadow=FindWindowExW(host,nullptr,shadowClass,nullptr);
            if(!shadow)return;
            if(!SetWindowSubclass(shadow,proc,subclassId,reinterpret_cast<DWORD_PTR>(this))){shadow=nullptr;return;}
        }
        RECT rect{};
        if(!rectInHost(host,shadow,rect))return;
        bool first=GetWindow(host,GW_CHILD)==shadow;
        if(rect.top==top&&first)return;
        raised=raised||!first;
        SetWindowPos(shadow,first?nullptr:HWND_TOP,rect.left,top,0,0,SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOOWNERZORDER|(first?SWP_NOZORDER:0));
    }

    // Undo everything: stop correcting the position, put the shadow back at the bottom of the top dock (read now, not saved
    // earlier) and, if we raised it, back directly under our bar, which is where it was in the Z-order.
    void restore(){
        HWND window=shadow,owner=host,above=bar;bool wasRaised=raised;
        shadow=nullptr;host=nullptr;bar=nullptr;raised=false;
        if(!window||!IsWindow(window))return;
        RemoveWindowSubclass(window,proc,subclassId);
        if(!owner||!IsWindow(owner))return;
        RECT rect{};int bottom=0;
        bool move=dockBottom(owner,bottom)&&rectInHost(owner,window,rect);
        bool reorder=wasRaised&&above&&IsWindow(above)&&GetParent(above)==owner;
        UINT flags=SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOOWNERZORDER|(move?0:SWP_NOMOVE)|(reorder?0:SWP_NOZORDER);
        if(!move&&!reorder)return;
        SetWindowPos(window,reorder?above:nullptr,move?rect.left:0,move?bottom:0,0,0,flags);
    }

private:
    HWND host=nullptr,shadow=nullptr,bar=nullptr;
    bool raised=false;

    static LRESULT CALLBACK proc(HWND window,UINT message,WPARAM wParam,LPARAM lParam,UINT_PTR id,DWORD_PTR data){
        auto* self=reinterpret_cast<Controller*>(data);
        if(message==WM_NCDESTROY){
            RemoveWindowSubclass(window,proc,id);
            if(self&&self->shadow==window){self->shadow=nullptr;self->raised=false;}
        }else if(message==WM_WINDOWPOSCHANGING&&self&&self->target&&lParam){
            auto* position=reinterpret_cast<WINDOWPOS*>(lParam);int top=0;
            if(!(position->flags&SWP_NOMOVE)&&self->target(top))position->y=top;
        }
        return DefSubclassProc(window,message,wParam,lParam);
    }
};

}
