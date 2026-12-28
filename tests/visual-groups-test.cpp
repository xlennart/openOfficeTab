#include "../src/visual-groups.h"
#include "../src/visual-drag.h"
#include <cassert>

using namespace visualgroups;
int main(){
    State s;const std::vector<Id> initial{1,2,3,4,5};
    assert(s.ordered(1,initial)==initial);
    assert(s.project(1,initial).size()==5);
    auto a=s.create(1,1,L"Research");assert(a&&s.assign(1,3,a));
    auto b=s.create(1,4,L"Work");assert(b&&s.assign(1,5,b));
    assert(!s.assign(2,2,a));assert(!s.assign(1,2,999));
    auto show=s.project(1,initial);assert(show.size()==7);
    assert(show[0].tab==0&&show[0].group==a&&show[0].count==2);
    assert(show[1].tab==1&&show[2].tab==3&&show[3].tab==2);
    assert((s.ordered(1,initial)==std::vector<Id>{1,3,2,4,5}));
    assert(s.toggle(a)&&s.find(a)->collapsed);
    auto collapsed=s.project(1,initial);assert(collapsed.size()==5&&collapsed[0].tab==0&&collapsed[0].count==2);
    assert((s.ordered(1,initial)==std::vector<Id>{1,3,2,4,5})); // no document is lost
    assert(s.expand(1,3)&&!s.find(a)->collapsed);assert(!s.expand(1,3));
    assert((s.move(1,initial,b,3)==std::vector<Id>{4,5,1,3,2}));
    assert((s.move(1,initial,a,0)==std::vector<Id>{2,4,5,1,3}));
    assert((s.move(1,initial,a,3)==std::vector<Id>{1,3,2,4,5}));
    assert((s.move(1,initial,a,4,true)==std::vector<Id>{2,4,5,1,3}));
    assert(s.assign(1,3,b));assert(s.of(1,3)==b&&s.of(2,3)==0);
    assert(s.find(a)->members.size()==1);
    s.dissolve(a);assert(!s.of(1,1)&&s.project(1,initial).size()==6);
    s.retain({{1,1},{2,1},{3,2},{4,1}});assert(!s.of(1,3)&&!s.of(1,5)&&s.of(1,4)==b);
    s.remove(4);assert(!s.find(b));assert(s.project(1,initial).size()==5);
    auto c=s.create(2,3,L"Independent scope");assert(c&&s.project(1,initial).size()==5);
    assert(s.project(0,initial).size()==5);

    assert(groupingZone(50,15,100,30));
    assert(groupingZone(24,15,100,30)&&groupingZone(76,15,100,30));
    assert(!groupingZone(12,15,100,30)&&!groupingZone(80,15,100,30));
    assert(groupingZone(16,48,32,100)&&!groupingZone(16,96,32,100));
    GroupDwell hover;
    GroupDropTarget loose{2,0},member{4,b},changed{2,b};
    assert(hover.observe(loose,50,15,5,100)&&hover.pending());
    assert(!hover.mature(100+hoverToGroupMs-1)&&!hover.matches(loose,50,15,5));
    assert(!hover.observe(loose,54,13,5,230));
    assert(hover.mature(100+hoverToGroupMs)&&hover.matches(loose,54,13,5));
    assert(!hover.matches(loose,56,15,5)&&!hover.matches(changed,50,15,5));
    assert(hover.observe({},80,15,5,810)&&!hover.ready().tab);
    assert(hover.observe(member,90,15,5,950));
    assert(hover.observe(member,97,15,5,1100)&&!hover.mature(950+hoverToGroupMs));
    assert(hover.mature(1100+hoverToGroupMs)&&hover.matches(member,97,15,5));
    hover.reset();
    assert(!hover.pending()&&!hover.matches(member,97,15,5));
}
