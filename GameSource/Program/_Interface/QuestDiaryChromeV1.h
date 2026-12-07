#ifndef FV5_QUEST_DIARY_CHROME_V1_H
#define FV5_QUEST_DIARY_CHROME_V1_H
// Native two-dimensional drawing only. This skin is scoped to APP_QUEST.
namespace QuestDiaryChromeV1 {
inline DWORD Blend(DWORD a,DWORD b,int n,int d){
    if(d<=0)return a;
    DWORD result=0xff000000;
    for(int shift=0;shift<24;shift+=8)
        result|=(DWORD)((((a>>shift)&255)*(d-n)+((b>>shift)&255)*n)/d)<<shift;
    return result;
}
inline void RoundFill(C2DRender* r,CRect rc,int radius,DWORD top,DWORD bottom){
    const int w=rc.Width(),h=rc.Height();
    if(w<=0||h<=0)return;
    radius=min(radius,min(w,h)/2);
    if(radius<=0){r->RenderFillRect(rc,top,top,bottom,bottom);return;}
    const DWORD midTop=Blend(top,bottom,radius,h);
    const DWORD midBottom=Blend(top,bottom,h-radius,h);
    if(h>2*radius)r->RenderFillRect(CRect(rc.left,rc.top+radius,rc.right,rc.bottom-radius),
        midTop,midTop,midBottom,midBottom);
    for(int i=0;i<radius;++i){
        const double dy=radius-i-0.5;
        const int inset=radius-(int)sqrt((double)radius*radius-dy*dy);
        r->RenderFillRect(CRect(rc.left+inset,rc.top+i,rc.right-inset,rc.top+i+1),Blend(top,bottom,i,h));
        r->RenderFillRect(CRect(rc.left+inset,rc.bottom-i-1,rc.right-inset,rc.bottom-i),Blend(top,bottom,h-i-1,h));
    }
}
inline void Panel(C2DRender* r,CRect rc){
    RoundFill(r,rc,8,0xffa29a8d,0xffb6ada0);
    rc.DeflateRect(1,1);RoundFill(r,rc,7,0xfff6f4f0,0xffeeebe5);
    r->RenderLine(CPoint(rc.left+7,rc.top+1),CPoint(rc.right-7,rc.top+1),0xffd4cec4);
}
inline void Header(C2DRender* r,CRect rc,const char* label,int icon,const char* count=NULL){
    RoundFill(r,rc,9,0xffbed6e7,0xffc4cbd2);
    rc.DeflateRect(1,1);
    RoundFill(r,rc,8,0xff568cb9,0xff365a83);
    const int x=rc.left+10,y=rc.top+(rc.Height()-12)/2;
    if(icon==1){
        RoundFill(r,CRect(x,y,x+13,y+13),6,0xfff8fafc,0xffdbe8f4);
        r->TextOut(x+4,y-1,"i",0xff365a83);
    }else if(icon==2){
        r->RenderFillRect(CRect(x+4,y,x+10,y+3),0xffeaf3fb);
        RoundFill(r,CRect(x,y+3,x+14,y+13),2,0xfff5f9fc,0xffdbe8f4);
        r->RenderLine(CPoint(x+1,y+8),CPoint(x+12,y+8),0xff6a91b2);
    }else{
        RoundFill(r,CRect(x,y,x+12,y+13),2,0xfff5f9fc,0xffdbe8f4);
        for(int k=0;k<3;++k){
            r->RenderFillRect(CRect(x+2,y+2+k*3,x+4,y+4+k*3),0xff4a759c);
            r->RenderFillRect(CRect(x+5,y+2+k*3,x+10,y+3+k*3),0xff4a759c);
        }
    }
    const int ty=rc.top+(rc.Height()-r->GetFont()->GetMaxHeight())/2;
    r->TextOut(x+22,ty+1,label,0xff294363);
    r->TextOut(x+21,ty,label,0xfff8fafc);
    r->TextOut(x+22,ty,label,0xfff8fafc);
    if(count){
        const int tx=rc.right-12-r->GetFont()->GetTextExtent(count).cx;
        r->TextOut(tx,ty+1,count,0xff294363);
        r->TextOut(tx,ty,count,0xffffffff);
    }
}
inline void Selected(C2DRender* r,CRect rc){
    RoundFill(r,rc,5,0xffa2bce7,0xff8ca7d1);
    rc.DeflateRect(1,1);RoundFill(r,rc,4,0xffedf4ff,0xffb4c9f3);
}
}
#endif
