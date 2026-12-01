#include "../src/layout.h"
#include <cassert>
#include <iostream>
int main(){
    using namespace tablayout;
    assert(!validWidth(79,0)&&!validWidth(361,0)&&!validWidth(120,-1)&&!validWidth(120,3));
    assert(validWidth(80,0)&&validWidth(360,2));
    assert(preferred(200,0,500,100,30)==200);
    assert(preferred(200,1,10,500,1)==80);
    assert(preferred(200,1,100,500,1)==146);
    assert(preferred(200,1,500,500,1)==200);
    assert(preferred(200,2,500,500,5)==100);
    assert(preferred(200,2,500,60,50)==compactMinWidth);
    assert(preferred(120,2,100,1000,0)==120);
    for(int accent=0;accent<=2;accent++)for(int style=0;style<=1;style++)assert(validAppearance(accent,style));
    assert(!validAppearance(-1,0)&&!validAppearance(3,1)&&!validAppearance(1,2));
    assert(resized(120,60,96)==180&&resized(120,120,192)==180);
    assert(resized(120,-1000,96)==minWidth&&resized(120,1000,96)==maxWidth);
    assert(resized(120,0,192)==120);
    for(int width=80;width<=360;width++)for(int mode=0;mode<3;mode++)for(int count=1;count<=50;count++){
        int value=preferred(width,mode,count*20,800,count);assert(value>=(mode==2?compactMinWidth:minWidth)&&value<=width);
    }
    auto total=[](const std::vector<int>& values){int sum=0;for(int value:values)sum+=value;return sum;};
    // Thirty documents must fit a desktop row, including previously manual widths.
    std::vector<int> caps(30,120);caps[0]=360;caps[1]=80;
    for(int scale:{96,120,144,192,288}){
        auto physical=caps;for(auto& cap:physical)cap=cap*scale/96;
        int budget=1318*scale/96,minimum=compactMinWidth*scale/96;
        auto fit=fitWidths(physical,budget,minimum);assert(fit.size()==30&&total(fit)==budget);
        for(size_t i=0;i<fit.size();i++)assert(fit[i]>=minimum&&fit[i]<=physical[i]);
        assert(fitWidths(physical,20000,minimum)==physical);
    }
    assert(fitWidths({360,120,120,120,120},800,32)==std::vector<int>({320,120,120,120,120}));
    assert(fitWidths({},0,32).empty());
    assert(fitWidths({120,120},10,32)==std::vector<int>({32,32}));
    assert(fitWidths({120,120},-1,32)==std::vector<int>({32,32}));
    for(int count=1;count<=100;count++)for(int budget=32*count;budget<=32*count+450;budget+=17){
        std::vector<int> preferredWidths(count,120);auto fit=fitWidths(preferredWidths,budget,32);
        assert(total(fit)==std::min(120*count,budget));
    }
    for(int scale:{96,120,144,192,288}){
        std::vector<int> many(30,120*scale/96);int room=678*scale/96,minimum=32*scale/96;
        assert(rowCount(many,room,minimum,true,true)==2);
        assert(rowCount(many,room,minimum,true,false)==1);
        assert(rowCount(many,1318*scale/96,minimum,true,true)==1);
        auto wrapped=arrange(many,room,minimum,true,2);assert(wrapped.size()==30);
        int used[2]{};for(size_t i=0;i<wrapped.size();i++){auto slot=wrapped[i];assert(slot.width>=minimum&&slot.width<=many[i]);assert(slot.row==(i<15?0:1));used[slot.row]+=slot.width;}
        assert(used[0]<=room&&used[1]<=room);
        auto reclaimed=arrange(many,room,minimum,true,2,0,90*scale/96);int counts[2]{},lengths[2]{};
        for(auto slot:reclaimed){counts[slot.row]++;lengths[slot.row]+=slot.width;}
        assert(counts[0]==16&&counts[1]==14&&lengths[0]==room+90*scale/96&&lengths[1]==room);
        assert(arrange(many,room,minimum,true,1).size()<30);
        many.resize(90,120*scale/96);auto overflow=arrange(many,room,minimum,true,2);assert(overflow.size()==(size_t)(room/minimum*2));
        assert(arrange(many,room,minimum,true,2,0,90*scale/96).size()==(size_t)((room+90*scale/96)/minimum+room/minimum));
        assert(arrange(many,room,minimum,true,2,89).size()==1);
    }
    auto fixed=arrange({120,120,120,120,120},320,80,false,2);assert(fixed.size()==5&&fixed[2].row==1&&fixed[4].width==80);
    assert(arrange({120},10,32,true,2).empty());
    assert(fitPreferred({320,120,120},500,32,{true,false,false})==std::vector<int>({320,90,90}));
    assert(fitPreferred({320,120,120},200,32,{true,false,false})==std::vector<int>({136,32,32}));
    assert(rowCount({320,120,120,120,120},400,32,true,true,{true,false,false,false,false})==2);
    std::vector<int> custom(30,120);custom[0]=320;custom[1]=80;std::vector<bool> manual(30,false);manual[0]=manual[1]=true;
    auto preferredManual=arrange(custom,678,32,true,2,0,90,manual);
    assert(preferredManual.size()==30&&preferredManual[0].width==320&&preferredManual[1].width==80&&preferredManual.back().row==1);
    for(int count=1;count<=150;count++)for(int limit=2;limit<=6;limit++){
        std::vector<int> many(count,120);int rows=rowCount(many,280,32,true,true,{},limit,90);
        assert(rows>=1&&rows<=limit);
        auto slots=arrange(many,280,32,true,rows,0,90);int used[6]{},last=-1;
        for(auto slot:slots){assert(slot.row>=last&&slot.row<rows);last=slot.row;used[slot.row]+=slot.width;assert(slot.width>=32);}
        for(int row=0;row<rows;row++)assert(used[row]<=280+(row+1<rows?90:0));
        int capacity=(rows-1)*(370/32)+280/32;assert(slots.size()==(size_t)std::min(count,capacity));
    }
    assert(rowCount(std::vector<int>(30,120),280,32,true,true,{},4,90)==3);
    assert(rowCount(std::vector<int>(40,120),280,32,true,true,{},4,90)==4);
    assert(rowCount(std::vector<int>(100,120),280,32,true,true,{},4,90)==4);
    auto multiManual=arrange(custom,280,32,true,4,0,90,manual);assert(multiManual.size()==30&&multiManual[0].width==320&&multiManual[1].width==80);
    std::cout<<"Width bounds, dense compression, multi-row capacity and DPI layout passed.\n";
}
