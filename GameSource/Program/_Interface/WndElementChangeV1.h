#pragma once
#include "WndNeuz.h"
#include "DPClient.h"
#include "ElementChangeV1.h"
#include "UpgradeUiPreviewV1.h"
#include "WndWorld.h"
extern CDPClient g_DPlay;
class CWndElementChangeV1:public CWndNeuz
{
    enum { App=0x7f30, Text=0x7f31, Confirm=0x7f52 };
    DWORD m_owner,m_scroll,m_scrollSerial,m_target,m_targetItem,m_targetSerial;
    int m_old,m_level,m_desired;
    bool m_sent;
    CTexture* m_slotTexture;
    CWndText m_text;
    CWndButton m_ok;
    // Exact V15 APP_CHANGE_ATTRIBUTE dimensions and child rectangles.
    static CRect GearRect(){return CRect(132,24,164,56);}
    static CRect AttrRect(int e){
        int x=28+(e-1)*54;
        return CRect(x,188,x+24,212);
    }
    bool Ready() const{
        if(!IsValidObj(g_pPlayer)||g_pPlayer->m_idPlayer!=m_owner||!g_pPlayer->GetWorld()||
           !g_DPlay.m_fConn||g_pPlayer->IsDie()||!g_pPlayer->m_Inventory.m_apItem||
           m_scroll>=(DWORD)g_pPlayer->m_Inventory.GetMax())return false;
        CItemElem* item=g_pPlayer->m_Inventory.GetAtId(m_scroll);
        return UpgradeInventoryV1::Usable(g_pPlayer->m_Inventory,item)&&
            item->m_dwItemId==II_SYS_SYS_SCR_SOKCHANG&&item->m_dwSerialNumber==m_scrollSerial;
    }
    CItemElem* Current() const{
        if(!Ready()||m_target>=(DWORD)g_pPlayer->m_Inventory.GetMax())return NULL;
        CItemElem* item=g_pPlayer->m_Inventory.GetAtId(m_target);
        if(!UpgradeInventoryV1::Usable(g_pPlayer->m_Inventory,item)||
           item->m_dwItemId!=m_targetItem||item->m_dwSerialNumber!=m_targetSerial||
           item->m_bItemResist!=m_old||item->m_nResistAbilityOption!=m_level)return NULL;
        return item;
    }
    void Clear(){m_target=NULL_ID;m_targetItem=0;m_targetSerial=0;m_old=0;m_level=0;m_desired=0;}
    bool Select(CItemElem* item){
        if(!Ready()||!item||item->m_dwObjId==m_scroll)return false;
        bool valid=false;
        for(int e=1;e<=5;++e)if(ElementChangeV1::Eligible(g_pPlayer,item,-1,e))valid=true;
        if(!valid){g_WndMng.PutString("Place an unequipped item with an existing elemental upgrade in the slot.");return false;}
        m_target=item->m_dwObjId;m_targetItem=item->m_dwItemId;m_targetSerial=item->m_dwSerialNumber;
        m_old=item->m_bItemResist;m_level=item->m_nResistAbilityOption;m_desired=0;return true;
    }
    bool CanConfirm() const{
        CItemElem* item=Current();
        return !m_sent&&item&&ElementChangeV1::Eligible(g_pPlayer,item,-1,m_desired);
    }
public:
    CWndElementChangeV1(CItemElem* scroll):
        m_owner(g_pPlayer->m_idPlayer),m_scroll(scroll->m_dwObjId),m_scrollSerial(scroll->m_dwSerialNumber),
        m_target(NULL_ID),m_targetItem(0),m_targetSerial(0),m_old(0),m_level(0),m_desired(0),m_sent(false),m_slotTexture(NULL){
        SetAutoFree(TRUE);SetPutRegInfo(FALSE);
    }
    static void Open(CItemElem* item){
        if(!g_pPlayer||!UpgradeInventoryV1::Usable(g_pPlayer->m_Inventory,item))return;
        if(CWndBase* old=g_WndMng.GetWndBase(App)){old->SetFocus();return;}
        CWndElementChangeV1* wnd=new CWndElementChangeV1(item);
        if(!wnd->Initialize(&g_WndMng,App))delete wnd;
    }
    virtual BOOL Initialize(CWndBase* parent=NULL,DWORD=0){
        SetTitle("Element Change");
        return CWndNeuz::Create(WBS_THICKFRAME|WBS_MOVE|WBS_SOUND|WBS_CAPTION,
            CRect(0,0,304,288),parent,App);
    }
    virtual void OnInitialUpdate(){
        CWndNeuz::OnInitialUpdate();SetTitle("Element Change");MoveParentCenter();
        m_slotTexture=CWndBase::m_textureMng.AddTexture(g_Neuz.m_pd3dDevice,MakePath(DIR_THEME,"WndChgElemItem.bmp"),0xffff00ff);
        m_text.Create(WBS_NODRAWFRAME,CRect(8,74,290,172),this,Text);
        m_text.SetAutoFree(FALSE);
        m_text.SetString("Scroll of Element Change\n\nPlace an unequipped elemental item in the slot above. Select one of the five elements, then click OK.",0xff202020);
        m_text.ResetString();
        m_ok.Create("OK",0,CRect(114,228,186,248),this,Confirm);
        m_ok.SetAutoFree(FALSE);
        m_ok.SetTexture(g_Neuz.m_pd3dDevice,MakePath(DIR_THEME,"ButOk2.bmp"));
        m_ok.EnableWindow(FALSE);
    }
    virtual void OnDraw(C2DRender* render){
        CWndNeuz::OnDraw(render);
        if(!Ready())return;
        CItemElem* gear=Current();
        const CRect a=GearRect();
        if(m_slotTexture)m_slotTexture->Render(render,a.TopLeft());
        if(gear)UpgradeUiPreviewV1::Draw(render,gear->m_dwItemId,a,false);
        CWndWorld* world=(CWndWorld*)g_WndMng.GetWndBase(APP_WORLD);
        for(int e=1;e<=5;++e){
            CRect rc=AttrRect(e);
            if(world)world->m_texAttrIcon.Render(render,rc.TopLeft(),e-1,255,1.5f,1.5f);
            else render->TextOut(rc.left,rc.top,ScrollPortV1::ElementName(e),0xff404040);
            if(m_desired==e)render->RenderRect(rc,0xffbb00ff);
        }
        CPoint mouse=GetMousePoint();
        if(a.PtInRect(mouse)&&gear){
            CRect rc=a;ClientToScreen(&rc);CPoint pt=mouse;ClientToScreen(&pt);g_WndMng.PutToolTip_Item(gear,pt,&rc);
        }
        m_ok.EnableWindow(CanConfirm());
    }
    virtual BOOL OnDropIcon(LPSHORTCUT shortcut,CPoint point){
        if(m_sent||!Ready()||!shortcut||!shortcut->m_pFromWnd||shortcut->m_dwShortcut!=SHORTCUT_ITEM||
           shortcut->m_dwType!=ITYPE_ITEM||!GearRect().PtInRect(point))return FALSE;
        CWndBase* frame=shortcut->m_pFromWnd->GetFrameWnd();
        if(!frame||frame->GetWndId()!=APP_INVENTORY||shortcut->m_dwId>=(DWORD)g_pPlayer->m_Inventory.GetMax())return FALSE;
        return Select(g_pPlayer->m_Inventory.GetAtId(shortcut->m_dwId));
    }
    virtual void OnLButtonDblClk(UINT,CPoint point){if(!m_sent&&GearRect().PtInRect(point))Clear();}
    virtual void OnRButtonUp(UINT,CPoint point){if(!m_sent&&GearRect().PtInRect(point))Clear();}
    virtual void OnLButtonUp(UINT flags,CPoint point){
        if(m_sent||!Ready())return;
        for(int e=1;e<=5;++e)if(AttrRect(e).PtInRect(point)){m_desired=e;return;}
        CWndNeuz::OnLButtonUp(flags,point);
    }
    virtual BOOL OnChildNotify(UINT message,UINT id,LRESULT* result){
        if(id==Confirm&&message==WNM_CLICKED){
            if(!CanConfirm())return TRUE;
#ifdef __ONLINE
            m_sent=true;
            m_ok.EnableWindow(FALSE);
            g_DPlay.SendElementChangeV1(m_scroll,m_scrollSerial,m_target,m_targetItem,m_targetSerial,-1,m_old,m_level,m_desired);
            Destroy();
#endif
            return TRUE;
        }
        return CWndNeuz::OnChildNotify(message,id,result);
    }
};
