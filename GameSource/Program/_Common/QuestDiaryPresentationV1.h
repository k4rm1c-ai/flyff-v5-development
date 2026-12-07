#ifndef FV5_QUEST_DIARY_PRESENTATION_V1_H
#define FV5_QUEST_DIARY_PRESENTATION_V1_H
#include <stdint.h>
#include <stddef.h>
#include <vector>
namespace QuestDiaryPresentationV1 {
enum MarkerMode { Hidden=0, SameMap=1, OtherMap=2 };
inline MarkerMode BoxMode(bool active,uint32_t owner,uint32_t viewer,uint32_t world,uint32_t current) {
    if(!active||!owner||owner!=viewer||!world||!current||world==UINT32_MAX||current==UINT32_MAX)return Hidden;
    return world==current?SameMap:OtherMap;
}
// Offsets refer to parsed text bytes, never to formatting markup. Keep
// complete multibyte glyphs and hard line breaks; split long tokens only
// when they cannot fit by themselves.
struct Glyph {unsigned offset;int width;bool space,hardBreak;};
inline std::vector<unsigned> Wrap(const std::vector<Glyph>& glyphs,int width) {
    std::vector<unsigned> lines;
    if(width<=0||glyphs.empty())return lines;
    size_t start=0;
    while(start<glyphs.size()){
        lines.push_back(glyphs[start].offset);
        size_t i=start,lastBreak=start;
        int used=0;
        bool nonSpace=false;
        while(i<glyphs.size()){
            const Glyph& g=glyphs[i];
            if(g.hardBreak){++i;break;}
            const int w=g.width>0?g.width:0;
            if(i>start&&w>width-used){
                if(g.space){++i;break;}
                if(lastBreak>start)i=lastBreak;
                break;
            }
            if(w>width-used)used=width;else used+=w;
            ++i;
            if(g.space&&nonSpace)lastBreak=i;
            else if(!g.space)nonSpace=true;
        }
        if(i<=start)i=start+1;
        start=i;
    }
    return lines;
}
}
#endif
