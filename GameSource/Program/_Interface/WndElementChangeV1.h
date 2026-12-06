#pragma once
#include "WndNeuz.h"
#include "DPClient.h"
#include "ElementChangeV1.h"
#include "UpgradeUiPreviewV1.h"
#include "WndWorld.h"
extern CDPClient g_DPlay;
class CWndElementChangeV1:public CWndNeuz
{
    enum { App=0x7f30, Combo=0x7f31, Close=0x7f52 };
    DWORD m_owner,m_scroll,m_scrollSerial,m_target,m_targetItem,m_targetSerial,m_sentTick;
    int m_part,m_old,m_level;
    CTexture* m_slotTexture;
    CWndComboBox m_combo;
    static CRect GearRect(){return CRect(40,13,72,45);}
    static CRect ScrollRect(){return CRect(126,13,158,45);}
    // V15 native icon atlas: fire, water, electric, wind, earth; display fire first.
    static CRect AttrRect(int e){
        static const int x[]={48,10,166,88,128};
        return CRect(x[e-1],55,x[e-1]+24,79);
    }
    bool Ready() const{
        if(!IsValidObj(g_pPlayer)||g_pPlayer->m_idPlayer!=m_owner||!g_pPlayer->GetWorld()||
           !g_DPlay.m_fConn||g_pPlayer->IsDie()||!g_pPlayer->m_Inventory.m_apItem||
           m_scroll>=(DWORD)g_pPlayer->m_Inventory.GetMax())return false;
        CItemElem* item=g_pPlayer->m_Inventory.GetAtId(m_scroll);
        return UpgradeInventoryV1::Usable(g_pPlayer->m_Inventory,item)&&
            item->m_dwItemId==II_SYS_SYS_SCR_SOKCHANG&&item->m_dwSerialNumber==m_scrollSerial;
    }
    int SelectedPart() {
        switch(m_combo.GetCurSel()){
        case 0:return PARTS_RWEAPON;
        case 1:return g_pPlayer && g_pPlayer->GetEquipItem(PARTS_LWEAPON)?PARTS_LWEAPON:PARTS_SHIELD;
        case 2:return PARTS_UPPER_BODY;
        default:return -1;
        }
    }
    CItemElem* Current() const {
        if(!Ready()||!ElementChangeV1::Part(m_part)||m_target>=(DWORD)g_pPlayer->m_Inventory.GetMax())return NULL;
        CItemElem* item=g_pPlayer->m_Inventory.GetAtId(m_target);
        if(!item||item->m_dwItemId!=m_targetItem||item->m_dwSerialNumber!=m_targetSerial||
            item->m_bItemResist!=m_old||item->m_nResistAbilityOption!=m_level||
            item!=g_pPlayer->GetEquipItem(m_part))return NULL;
        return item;
    }
    void SelectCurrent(){
        if(!Ready())return;
        const int part=SelectedPart();
        CItemElem* item=ElementChangeV1::Part(part)?g_pPlayer->GetEquipItem(part):NULL;
        m_part=-1;m_target=NULL_ID;
        if(!item)return;
        bool valid=false;
        for(int e=1;e<=5;++e)if(ElementChangeV1::Eligible(g_pPlayer,item,part,e))valid=true;
        if(!valid)return;
        m_part=part;m_target=item->m_dwObjId;m_targetItem=item->m_dwItemId;m_targetSerial=item->m_dwSerialNumber;
        m_old=item->m_bItemResist;m_level=item->m_nResistAbilityOption;
    }
public:
    CWndElementChangeV1(CItemElem* scroll):
        m_owner(g_pPlayer->m_idPlayer),m_scroll(scroll->m_dwObjId),m_scrollSerial(scroll->m_dwSerialNumber),
        m_target(NULL_ID),m_targetItem(0),m_targetSerial(0),m_sentTick(0),m_part(-1),m_old(0),m_level(0),m_slotTexture(NULL){
        SetAutoFree(TRUE);SetPutRegInfo(FALSE);
    }
    static void Open(CItemElem* item) {
        if(!g_pPlayer||!UpgradeInventoryV1::Usable(g_pPlayer->m_Inventory,item))return;
        if(CWndBase* old=g_WndMng.GetWndBase(App)){old->SetFocus();return;}
        CWndElementChangeV1* wnd=new CWndElementChangeV1(item);
        if(!wnd->Initialize(&g_WndMng,App))delete wnd;
    }
    virtual BOOL Initialize(CWndBase* parent=NULL,DWORD=0){
        SetTitle("Element Change");
        return CWndNeuz::Create(WBS_THICKFRAME|WBS_MOVE|WBS_SOUND|WBS_CAPTION,
            CRect(0,0,208,142),parent,App);
    }
    virtual void OnInitialUpdate(){
        CWndNeuz::OnInitialUpdate();SetTitle("Element Change");MoveParentCenter();
        m_slotTexture=CWndBase::m_textureMng.AddTexture(g_Neuz.m_pd3dDevice,MakePath(DIR_THEME,"WndChgElemItem.bmp"),0xffff00ff);
        m_combo.Create(0x20000|EBS_READONLY,CRect(10,86,194,105),this,Combo);
        m_combo.SetAutoFree(FALSE);
        m_combo.AddString("Right weapon");m_combo.AddString("Left weapon / Shield");m_combo.AddString("Suit");m_combo.SetCurSel(0);
        SelectCurrent();
    }
    virtual void OnDraw(C2DRender* render){
        CWndNeuz::OnDraw(render);
        if(!Ready())return;
        SelectCurrent();
        CItemElem* gear=Current();
        CItemElem* scroll=g_pPlayer->m_Inventory.GetAtId(m_scroll);
        const CRect a=GearRect(),b=ScrollRect();
        if(m_slotTexture){m_slotTexture->Render(render,a.TopLeft());m_slotTexture->Render(render,b.TopLeft());}
        if(gear)UpgradeUiPreviewV1::Draw(render,gear->m_dwItemId,a,false);
        if(scroll)UpgradeUiPreviewV1::Draw(render,scroll->m_dwItemId,b,false);
        CWndWorld* world=(CWndWorld*)g_WndMng.GetWndBase(APP_WORLD);
        for(int e=1;e<=5;++e){
            CRect rc=AttrRect(e);
            if(world)world->m_texAttrIcon.Render(render,rc.TopLeft(),e-1,gear?255:90,1.5f,1.5f);
            else render->TextOut(rc.left,rc.top,ScrollPortV1::ElementName(e),0xff404040);
            if(gear&&m_old==e)render->RenderRect(rc,0xffc23fdf);
        }
        if(scroll&&scroll->m_nItemNum>1){
            CString n;n.Format("%d",scroll->m_nItemNum);
            render->TextOut(b.right-render->m_pFont->GetTextExtent(n).cx,b.bottom-13,n,0xffffffff,0xff000000);
        }
        CPoint mouse=GetMousePoint();
        if(a.PtInRect(mouse)&&gear){CRect rc=a;ClientToScreen(&rc);CPoint pt=mouse;ClientToScreen(&pt);g_WndMng.PutToolTip_Item(gear,pt,&rc);}
        else if(b.PtInRect(mouse)&&scroll){CRect rc=b;ClientToScreen(&rc);CPoint pt=mouse;ClientToScreen(&pt);g_WndMng.PutToolTip_Item(scroll,pt,&rc);}
    }
    virtual void OnLButtonUp(UINT flags,CPoint point){
        if(!Ready())return;
        if(m_part!=SelectedPart())return;
        CItemElem* item=Current();
        const DWORD now=GetTickCount();
        if(!item||(m_sentTick&&DWORD(now-m_sentTick)<750))return;
        for(int e=1;e<=5;++e)if(AttrRect(e).PtInRect(point)){
            if(!ElementChangeV1::Eligible(g_pPlayer,item,m_part,e))return;
#ifdef __ONLINE
            m_sentTick=now?now:1;
            g_DPlay.SendElementChangeV1(m_scroll,m_scrollSerial,m_target,m_targetItem,m_targetSerial,m_part,m_old,m_level,e);
#endif
            return;
        }
        CWndNeuz::OnLButtonUp(flags,point);
    }
    virtual BOOL OnChildNotify(UINT message,UINT id,LRESULT* result){
        if(id==Combo&&message==WNM_SELCHANGE){SelectCurrent();return TRUE;}
        return CWndNeuz::OnChildNotify(message,id,result);
    }
};
