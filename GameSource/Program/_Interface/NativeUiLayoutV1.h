#pragma once
namespace NativeUiLayoutV1 {
struct Rect{int l,t,r,b;};
inline bool VerticalOverlap(Rect a,Rect b){return a.t<b.b&&b.t<a.b;}
inline int NeighborLimit(Rect label,Rect other,int limit){
    if(!VerticalOverlap(label,other)||other.r<=label.l)return limit;
    if(other.l<label.r)return label.r; // intentional overlap: don't expand
    const int edge=other.l-4;return edge<limit?edge:limit;
}
inline int FitRight(Rect label,int requiredWidth,int limit){
    if(requiredWidth<=label.r-label.l||limit<=label.r)return label.r;
    const int wanted=label.l+requiredWidth;
    // No partial expansion. Only change the control when the full title fits.
    return wanted<=limit?wanted:label.r;
}
}
