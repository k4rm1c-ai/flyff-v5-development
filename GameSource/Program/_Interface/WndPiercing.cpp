#include "stdafx.h"
#include "defineitem.h"
#include "defineText.h"
#include "AppDefine.h"
#include "WndPiercing.h"
#include "SocketRemovalV1.h"
#include "PiercingUiSelectionV1.h"
#include "UpgradeRecipeV1.h"
#include "UpgradeUiPreviewV1.h"
#ifdef __SOCKET_V2_GAMEPLAY_READY
#include "SocketPolicy172.h"
#include "SocketInsertion174.h"
#endif
#include "DPClient.h"
extern	CDPClient	g_DPlay;

#ifdef __NEWGUILD
extern	CGuildMng	g_GuildMng;
#endif //__NEWGUILD

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


///////////////////////////////////////////////////////////////////////////
// CWndPiercing
//////////////////////////////////////////////////////////////////////////////

CWndPiercing::CWndPiercing()
{
	SetPutRegInfo( FALSE );
    m_cardOnly=FALSE;
    m_removeOnly=FALSE;m_removeSlot=-1;m_removeCard=0;m_pendingCardNotice=0;

	memset( &m_pItemElem, 0, sizeof(CItemBase*)*3 );
	memset( &m_Rect, 0, sizeof(CRect)*3 );
    for(int i=0;i<3;++i) { m_slotId[i]=NULL_ID; m_slotItemId[i]=m_slotSerial[i]=0; }
    // The completion state starts idle.
}

CWndPiercing::~CWndPiercing()
{
}

void CWndPiercing::OnDraw( C2DRender* p2DRender )
{
#ifdef __PIERCING_SM_TIME
    RefreshSlots();
    const DWORD previews[3]={II_ARM_M_VAG_SUIT01,II_GEN_MAT_DIE_EIGHT,II_SYS_SYS_SCR_PIEPROT};
	int i = 0;
for( i=0; i<3; i++ )
	{
        if((m_removeOnly && i!=0) || (m_cardOnly && i==2))continue;
        if(!m_pItemElem[i]) {
            if(!m_cardOnly || i==0)UpgradeUiPreviewV1::Draw(p2DRender,previews[i],m_Rect[i]);
            continue;
        }
		if( m_pItemElem[i] && m_pItemElem[i]->m_pTexture )
		{
			m_pItemElem[i]->m_pTexture->Render( p2DRender, m_Rect[i].TopLeft(), 255 );

            if(m_pItemElem[i]->GetProp() && m_pItemElem[i]->GetProp()->dwPackMax>1)
            {
                TCHAR szTemp[32];
                _stprintf(szTemp,"%d",m_pItemElem[i]->m_nTrade);
                CSize size=p2DRender->m_pFont->GetTextExtent(szTemp);
                p2DRender->TextOut(m_Rect[i].right-size.cx-1,m_Rect[i].bottom-size.cy-1,szTemp,0xff1010ff);
            }
			//*
			CRect hitrect = m_Rect[i];
			CPoint point = GetMousePoint();
			if( m_Rect[i].PtInRect( point ) )
			{
				CPoint point2 = point;
				ClientToScreen( &point2 );
				ClientToScreen( &hitrect );
				
				g_WndMng.PutToolTip_Item( (CItemBase*)m_pItemElem[i], point2, &hitrect );
			}
			/**/
		}
	}

    if(m_removeOnly){DrawRemoval(p2DRender);return;}
    CWndStatic* costCtrl=(CWndStatic*)GetDlgItem(WIDC_STATIC9);
    CString text="--";
    int fee=0;
    bool feeValid=false;
    const ItemProp* material=m_pItemElem[1]?m_pItemElem[1]->GetProp():NULL;
    const bool card=material && (material->dwItemKind3==IK3_SOCKETCARD || material->dwItemKind3==IK3_SOCKETCARD2);
    if(m_cardOnly){text="0";feeValid=true;}
    else if(m_pItemElem[0]&&m_pItemElem[0]->GetProp()) {
        if(card){text="0";feeValid=true;}
        else if(UpgradeRecipeV1::PiercingFee(m_pItemElem[0]->GetProp()->dwItemRare,m_pItemElem[0]->GetProp()->dwItemLV,
                                             m_pItemElem[0]->m_piercingInfo.nPiercedSize,fee)){
            text.Format("%d",fee);feeValid=true;
        }
    }
    if(costCtrl)costCtrl->SetTitle(text);
    CString protectionLabel=m_attempt.requireProtection&&!m_pItemElem[2]&&!card?"Protection (refill)":"Protection";
    if(m_pItemElem[2]&&m_pItemElem[2]->m_dwItemId==II_SYS_SYS_SCR_PIEPROT2)protectionLabel="GProtect2";
    if(GetDlgItem(WIDC_STATIC3))GetDlgItem(WIDC_STATIC3)->SetTitle(protectionLabel);
    CString rate=(m_cardOnly||card)?"Card insertion: 100%":"Success chance: --";
#ifdef __SOCKET_V2_GAMEPLAY_READY
    if(m_pItemElem[0] && material && !card){
        const ItemProp* target=m_pItemElem[0]->GetProp();
        if(target&&m_pItemElem[0]->m_piercingInfo.nPiercedSize>=SocketPolicy172::Capacity(
            target->dwItemKind3,target->dwHanded,target->dwParts))
            rate="Maximum slots reached";
        else if(m_pItemElem[0]->m_piercingInfo.nPiercedSize>=8&&!SocketPolicy172::LateSlotsApproved)
            rate="Slot rate awaiting approval";
        const int dice=material->dwID==II_GEN_MAT_DIE_EIGHT?8:
            material->dwID==II_GEN_MAT_DIE_TEN?10:0;
        int base=0;
        if(target && SocketPolicy172::ChanceBasisPoints(dice,SocketPolicy172::Capacity(target->dwItemKind3,target->dwHanded,target->dwParts),
                m_pItemElem[0]->m_piercingInfo.nPiercedSize,base)){
            const int q=SocketPolicy172::ProtectedUnits(base,m_pItemElem[2]&&m_pItemElem[2]->m_dwItemId==II_SYS_SYS_SCR_PIEPROT2);
            if(q>=0) {
                // Each unit is exactly 0.0025%; avoid truncating a premium
                // late-slot rate such as 0.4125% to a whole percentage.
                const int whole=q/400,fraction=(q%400)*25;
                if(!fraction)rate.Format("Success: %d%%",whole);
                else {
                    CString decimal;decimal.Format("%04d",fraction);
                    while(decimal.GetLength()>1&&decimal[decimal.GetLength()-1]=='0')decimal=decimal.Left(decimal.GetLength()-1);
                    rate.Format("Success: %d.%s%%",whole,(LPCTSTR)decimal);
                }
            }
        }
    }
#endif
    LPWNDCTRL rateRow=GetWndCtrl(WIDC_STATIC11);
    if(!m_cardOnly)
    {
        if(rateRow)p2DRender->TextOut(rateRow->rect.left,rateRow->rect.top,rate,0xff000000);
        else p2DRender->TextOut(12,270,rate,0xff000000);
        CString slots="Current slots: --";
#ifdef __SOCKET_V2_GAMEPLAY_READY
        if(m_pItemElem[0] && m_pItemElem[0]->GetProp())
        {
            const ItemProp* p=m_pItemElem[0]->GetProp();
            slots.Format("Current slots: %d/%d",m_pItemElem[0]->m_piercingInfo.nPiercedSize,
                SocketPolicy172::Capacity(p->dwItemKind3,p->dwHanded,p->dwParts));
        }
#endif
        if(GetDlgItem(WIDC_COMMER_BANNER3))GetDlgItem(WIDC_COMMER_BANNER3)->SetTitle(slots);
    }
    const bool ready=g_pPlayer&&m_pItemElem[0]&&m_pItemElem[1]&&feeValid&&
        g_pPlayer->GetGold()>=fee&&ValidSelection(m_pItemElem[0],m_pItemElem[1],m_pItemElem[2])&&
        m_attempt.CanBegin(m_pItemElem[2]!=NULL,!card);
    if(GetDlgItem(WIDC_OK))GetDlgItem(WIDC_OK)->EnableWindow(ready);
#endif //__PIERCING_SM_TIME
}

CRect CWndPiercing::RemovalRect(int slot) const
{
    const int x=16+(slot%5)*44,y=96+(slot/5)*46;
    return CRect(x,y,x+32,y+32);
}

BOOL CWndPiercing::CanRemoveSelected()
{
#ifdef __SOCKET_V2_GAMEPLAY_READY
    CItemElem* item=LiveSlot(0);
    if(!g_pPlayer || !item || !item->GetProp() || m_removeSlot<0 ||
        m_removeSlot>=MAX_PIERCING || m_attempt.Pending())return FALSE;
    const ItemProp* p=item->GetProp();
    return SocketRemovalV1::CanRemove(SocketPolicy172::Capacity(p->dwItemKind3,p->dwHanded,p->dwParts),
        MAX_PIERCING,item->m_piercingInfo.nPiercedSize,m_removeSlot,
        item->m_piercingInfo.adwItemId[m_removeSlot],m_removeCard,g_pPlayer->GetGold());
#else
    return FALSE;
#endif
}

void CWndPiercing::DrawRemoval(C2DRender* render)
{
    CItemElem* item=LiveSlot(0);
    const int opened=item?item->m_piercingInfo.nPiercedSize:0;
    if(opened>0 && opened<=MAX_PIERCING)
    {
        for(int i=0;i<opened;++i)
        {
            CRect rect=RemovalRect(i);
            const DWORD card=item->m_piercingInfo.adwItemId[i];
            CTexture* blank=m_textureMng.AddTexture(g_Neuz.m_pd3dDevice,
                MakePath(DIR_THEME,"WndElemItemBlank.tga"),0xffff00ff);
            if(blank&&blank->GetTexture())blank->Render(render,rect.TopLeft(),CPoint(32,32));
            else render->RenderFillRect(rect,0xffd5c8a7);
            // Native WndElemItemBlank frame matches weapon slot.
            if(card)
            {
                ItemProp* p=prj.GetItemProp(card);
                if(p)
                {
                    CTexture* texture=m_textureMng.AddTexture(g_Neuz.m_pd3dDevice,
                        MakePath(DIR_ITEM,p->szIcon),0xffff00ff);
                    if(texture)texture->Render(render,rect.TopLeft(),CPoint(32,32));
                    if(rect.PtInRect(GetMousePoint()))
                    {
                        CRect tip=rect;CPoint pt=GetMousePoint();
                        ClientToScreen(&tip);ClientToScreen(&pt);
                        g_toolTip.PutToolTip((DWORD_PTR)card,p->szName,tip,pt);
                    }
                }
            }
            // Empty sockets retain the blank slot.
            if(i==m_removeSlot)
            {
                render->RenderRect(rect,0xff2060d0);
                CRect inner=rect;inner.DeflateRect(1,1);
                render->RenderRect(inner,0xffffc44d);
            }
            CString label;label.Format("%d",i+1);
            render->TextOut(rect.left,rect.bottom,label,0xff000000);
        }
    }
    if(GetDlgItem(WIDC_STATIC9))GetDlgItem(WIDC_STATIC9)->SetTitle("1,000,000");
    if(GetDlgItem(WIDC_OK))GetDlgItem(WIDC_OK)->EnableWindow(CanRemoveSelected());
    LPWNDCTRL row=GetWndCtrl(WIDC_STATIC11);
    if(row)
    {
        render->TextOut(row->rect.left,row->rect.top,"Select a card to remove.",0xff202020);
        render->TextOut(row->rect.left,row->rect.top+17,"Removed card is destroyed.",0xffa02020);
    }
}

void CWndPiercing::OnInitialUpdate()
{
	CWndNeuz::OnInitialUpdate(); 

	CWndInventory* pWndInventory = (CWndInventory*)g_WndMng.CreateApplet( APP_INVENTORY );
    if(!pWndInventory) return;
    pWndInventory->BaseMouseCursor();
	
	CRect rcInventory	= pWndInventory->GetWindowRect( TRUE );
	CRect rcVendor = GetWindowRect( TRUE );
	CPoint ptInventory	= rcInventory.TopLeft();
	CPoint point;
	if( ptInventory.x > m_pWndRoot->GetWndRect().Width() / 2 )
		point	= ptInventory - CPoint( rcVendor.Width(), 0 );
	else
		point	= ptInventory + CPoint( rcInventory.Width(), 0 );

	Move( point );

	LPWNDCTRL pCustom = NULL;
	pCustom = GetWndCtrl( WIDC_STATIC5 );
	m_Rect[0] = pCustom->rect;
	pCustom = GetWndCtrl( WIDC_STATIC6 );
	m_Rect[1] = pCustom->rect;
	pCustom = GetWndCtrl( WIDC_STATIC7 );
	m_Rect[2] = pCustom->rect;
    if(GetDlgItem(WIDC_STATIC7))GetDlgItem(WIDC_STATIC7)->SetToolTip("Double-click or right-click to remove protection or continue without it.");
    if(GetDlgItem(WIDC_STATIC11))GetDlgItem(WIDC_STATIC11)->SetTitle("");
    if(m_removeOnly)
    {
        SetTitle("Remove Socket Card");
        if(GetDlgItem(WIDC_STATIC4))GetDlgItem(WIDC_STATIC4)->SetTitle("Remove Socket Card");
        if(GetDlgItem(WIDC_STATIC2))GetDlgItem(WIDC_STATIC2)->SetVisible(FALSE);
        if(GetDlgItem(WIDC_STATIC3))GetDlgItem(WIDC_STATIC3)->SetVisible(FALSE);
        if(GetDlgItem(WIDC_STATIC6))GetDlgItem(WIDC_STATIC6)->SetVisible(FALSE);
        if(GetDlgItem(WIDC_STATIC7))GetDlgItem(WIDC_STATIC7)->SetVisible(FALSE);
        if(GetDlgItem(WIDC_COMMER_BANNER3))GetDlgItem(WIDC_COMMER_BANNER3)->SetVisible(FALSE);
        if(GetDlgItem(WIDC_OK))GetDlgItem(WIDC_OK)->EnableWindow(FALSE);
    }
    else if(m_cardOnly)
    {
        SetTitle("Socket Card Insertion");
        const DWORD hidden[]={WIDC_STATIC4,WIDC_STATIC3,WIDC_STATIC7,WIDC_STATIC8,
            WIDC_STATIC9,WIDC_COMMER_BANNER3,WIDC_STATIC11};
        for(unsigned i=0;i<_countof(hidden);++i)
            if(GetDlgItem(hidden[i]))GetDlgItem(hidden[i])->SetVisible(FALSE);
        CRect self=GetWndRect();self.bottom=self.top+164;SetWndRect(self);
        const DWORD controls[]={WIDC_STATIC1,WIDC_STATIC5,WIDC_STATIC2,WIDC_STATIC6,WIDC_OK,WIDC_CANCEL};
        const CRect positions[]={CRect(16,20,160,38),CRect(198,12,230,44),
            CRect(16,60,160,78),CRect(198,52,230,84),
            CRect(28,102,100,122),CRect(146,102,218,122)};
        for(unsigned i=0;i<_countof(controls);++i)
            if(GetDlgItem(controls[i]))GetDlgItem(controls[i])->SetWndRect(positions[i]);
        m_Rect[0]=positions[1];m_Rect[1]=positions[3];m_Rect[2].SetRectEmpty();
        if(GetDlgItem(WIDC_STATIC2))GetDlgItem(WIDC_STATIC2)->SetTitle("Socket Card");
    }
    else
    {
        SetTitle("Gear Piercing");
        if(GetDlgItem(WIDC_STATIC4))GetDlgItem(WIDC_STATIC4)->SetTitle("Gear Piercing");
    }
} 

BOOL CWndPiercing::Initialize( CWndBase* pWndParent, DWORD dwWndId ) 
{
#ifdef __PIERCING_SM_TIME
	return CWndNeuz::InitDialog( g_Neuz.GetSafeHwnd(), APP_PIERCING, 0, 0, pWndParent );
#else
	return TRUE;
#endif //__PIERCING_SM_TIME
}

BOOL CWndPiercing::OnCommand( UINT nID, DWORD dwMessage, CWndBase* pWndBase ) 
{
	return CWndNeuz::OnCommand( nID, dwMessage, pWndBase );
}

void CWndPiercing::OnSize( UINT nType, int cx, int cy )
{
	CWndNeuz::OnSize( nType, cx, cy );
}

void CWndPiercing::OnLButtonUp( UINT nFlags, CPoint point ) 
{

}

void CWndPiercing::OnLButtonDown( UINT nFlags, CPoint point )
{
    if(!m_removeOnly || m_attempt.Pending())return;
    RefreshSlots();CItemElem* item=LiveSlot(0);
    if(!item)return;
    const int count=item->m_piercingInfo.nPiercedSize;
    if(count<=0 || count>MAX_PIERCING)return;
    for(int i=0;i<count;++i)if(RemovalRect(i).PtInRect(point))
    {
        m_removeCard=item->m_piercingInfo.adwItemId[i];
        m_removeSlot=m_removeCard?i:-1;return;
    }
}
// Resolve selected stacks by current inventory identity, not stale pointers.
CItemElem* CWndPiercing::LiveSlot(int slot)
{
    if(slot<0 || slot>=3 || !g_pPlayer || !g_pPlayer->m_Inventory.m_apItem || m_slotId[slot]==NULL_ID || m_slotId[slot]>=(DWORD)g_pPlayer->m_Inventory.GetMax()) return NULL;
    CItemElem* item=g_pPlayer->m_Inventory.GetAtId(m_slotId[slot]);
    if(!item || item->IsEmpty() || item!=m_pItemElem[slot] ||
       item->m_dwObjId!=m_slotId[slot] || item->m_dwItemId!=m_slotItemId[slot] ||
       item->m_dwSerialNumber!=m_slotSerial[slot]) return NULL;
    return item;
}

void CWndPiercing::ClearSlot(int slot)
{
    CItemElem* item=LiveSlot(slot);
    if(item) item->m_nTrade=0;
    m_pItemElem[slot]=NULL; m_slotId[slot]=NULL_ID;
    m_slotItemId[slot]=m_slotSerial[slot]=0;
    if(slot==0){m_removeSlot=-1;m_removeCard=0;}
}

void CWndPiercing::RefreshSlots()
{
    for(int i=0;i<3;++i)
    {
        if(m_slotId[i]==NULL_ID) continue;
        CItemElem* item=LiveSlot(i);
        if(!item || !item->GetProp() || item->m_nItemNum<=0 ||
           g_pPlayer->m_Inventory.IsEquip(m_slotId[i]) || item->m_nVend || item->m_bRepair)
            ClearSlot(i);
        else
            item->m_nTrade=PiercingUiSelectionV1::ReserveCount(i,item->m_nItemNum);
    }
}

int CWndPiercing::ClassifyItem(CItemElem* item)
{
    if(!item || !item->GetProp()) return PiercingUiSelectionV1::INVALID;
    const ItemProp* p=item->GetProp();
    const bool dice=p->dwID==II_GEN_MAT_DIE_EIGHT || p->dwID==II_GEN_MAT_DIE_TEN;
    const bool protection=UpgradeRecipeV1::PiercingProtection(p->dwID);
#ifdef __SOCKET_V2_GAMEPLAY_READY
    const bool card=p->dwItemKind3==IK3_SOCKETCARD || p->dwItemKind3==IK3_SOCKETCARD2;
    const int capacity=SocketPolicy172::Capacity(p->dwItemKind3,p->dwHanded,p->dwParts);
#else
    const bool card=false;
    const int capacity=p->dwItemKind3==IK3_SUIT ? 4 : 0;
#endif
    if(m_removeOnly)return !dice && !card && !protection && capacity>0 ? PiercingUiSelectionV1::ITEM : PiercingUiSelectionV1::INVALID;
    return PiercingUiSelectionV1::Classify(dice,card,protection,capacity,m_cardOnly!=FALSE);
}

BOOL CWndPiercing::ValidSelection(CItemElem* target,CItemElem* material,CItemElem* protection)
{
#ifdef __PIERCING_SM_TIME
    const ItemProp* tp=target ? target->GetProp() : NULL;
    const ItemProp* mp=material ? material->GetProp() : NULL;
    if(target && (!tp || ClassifyItem(target)!=0)) return FALSE;
    if(material && (!mp || ClassifyItem(material)!=1)) return FALSE;
    if(protection && ClassifyItem(protection)!=2) return FALSE;
    const bool card=mp && (mp->dwItemKind3==IK3_SOCKETCARD || mp->dwItemKind3==IK3_SOCKETCARD2);
    if((card && protection) || (m_cardOnly && (protection || (mp && !card))) || (m_removeOnly && (material || protection))) return FALSE;
    if(tp)
    {
#ifdef __SOCKET_V2_GAMEPLAY_READY
        const int capacity=SocketPolicy172::Capacity(tp->dwItemKind3,tp->dwHanded,tp->dwParts);
#else
        const int capacity=tp->dwItemKind3==IK3_SUIT ? 4 : 0;
#endif
        const int opened=target->m_piercingInfo.nPiercedSize;
        if(capacity<=0 || capacity>MAX_PIERCING || opened<0 || opened>capacity) return FALSE;
        if(m_removeOnly)
        {
            bool filled=false;
            for(int i=0;i<opened;++i)if(target->m_piercingInfo.adwItemId[i]){filled=true;break;}
            if(!filled)return FALSE;
        }
        if(mp)
        {
#ifdef __SOCKET_V2_GAMEPLAY_READY
            if(card)
            {
                if(!SocketInsertion174::Accept(tp->dwItemKind3,tp->dwHanded,tp->dwParts,
                                              mp->dwItemKind3,opened,MAX_PIERCING)) return FALSE;
                bool empty=false;
                for(int i=0;i<opened;++i) if(!target->m_piercingInfo.adwItemId[i]) { empty=true; break; }
                if(!empty) return FALSE;
            }
            else
            {
                const int dice=mp->dwID==II_GEN_MAT_DIE_EIGHT?8:
                    mp->dwID==II_GEN_MAT_DIE_TEN?10:0;
                int chance=0;
                if(!SocketPolicy172::ChanceBasisPoints(dice,capacity,opened,chance))return FALSE;
            }
#else
            if(opened>=capacity)return FALSE;
#endif
        }
    }
    return TRUE;
#else
    return FALSE;
#endif
}

BOOL CWndPiercing::TrySetSlot(CItemElem* item,int slot)
{
#ifdef __PIERCING_SM_TIME
    if(m_attempt.Pending() || IsDestroy() || !g_pPlayer || !item || slot<0 || slot>=3) return FALSE;
    RefreshSlots();
    if(item->IsEmpty() || !item->GetProp() || item->m_nItemNum<=0 ||
       g_pPlayer->m_Inventory.GetAtId(item->m_dwObjId)!=item ||
       g_pPlayer->m_Inventory.IsEquip(item->m_dwObjId) || item->m_nVend || item->m_bRepair)
        return FALSE;
    if(ClassifyItem(item)!=slot)
    {
        g_WndMng.PutString(prj.GetText(TID_SBEVE_NOTUSEITEM));
        return FALSE;
    }
    if(m_pItemElem[slot]==item) return TRUE;
    if(item->m_nTrade) return FALSE;
    CItemElem* candidate[3]={m_pItemElem[0],m_pItemElem[1],m_pItemElem[2]};
    candidate[slot]=item;
    if(!ValidSelection(candidate[0],candidate[1],candidate[2]))
    {
        if(m_removeOnly)
            g_WndMng.PutString("Select an item containing at least one socket card.",NULL,0xffff0000);
        else
        {
            const ItemProp* selected=candidate[1]?candidate[1]->GetProp():NULL;
            const ItemProp* target=candidate[0]?candidate[0]->GetProp():NULL;
            if(selected && target && selected->dwItemKind3==IK3_SOCKETCARD && target->dwItemKind3!=IK3_SUIT)
                g_WndMng.PutString("This card can only be inserted into suits.",NULL,0xffff0000);
            else if(selected && target && selected->dwItemKind3==IK3_SOCKETCARD2 && target->dwItemKind3==IK3_SUIT)
                g_WndMng.PutString("This card can only be inserted into weapons or shields.",NULL,0xffff0000);
            else
                g_WndMng.PutString("Select eligible equipment and compatible material with an available socket.",NULL,0xffff0000);
        }
        return FALSE;
    }
    // Release the replaced stack only after the new selection passes checks.
    ClearSlot(slot);
    m_pItemElem[slot]=item; m_slotId[slot]=item->m_dwObjId;
    m_slotItemId[slot]=item->m_dwItemId; m_slotSerial[slot]=item->m_dwSerialNumber;
    item->m_nTrade=PiercingUiSelectionV1::ReserveCount(slot,item->m_nItemNum);
    if(slot==2)m_attempt.SelectProtection();
    return TRUE;
#else
    return FALSE;
#endif
}

BOOL CWndPiercing::RouteInventoryClick(CItemElem* item)
{
    const int slot=ClassifyItem(item);
    if(slot<0) return FALSE;
    TrySetSlot(item,slot);
    return TRUE;
}

BOOL CWndPiercing::TrySetSocketCard(CItemElem* card)
{
    if(!card || !card->GetProp()) return FALSE;
    const DWORD kind=card->GetProp()->dwItemKind3;
    return (kind==IK3_SOCKETCARD || kind==IK3_SOCKETCARD2) && TrySetSlot(card,1);
}

BOOL CWndPiercing::OnDropIcon(LPSHORTCUT pShortcut,CPoint point)
{
#ifdef __PIERCING_SM_TIME
    if(!pShortcut || !pShortcut->m_pFromWnd || !g_pPlayer ||
       pShortcut->m_dwShortcut!=SHORTCUT_ITEM || pShortcut->m_dwType!=ITYPE_ITEM) return FALSE;
    CWndBase* frame=pShortcut->m_pFromWnd->GetFrameWnd();
    if(!frame || frame->GetWndId()!=APP_INVENTORY) return FALSE;
    if(!g_pPlayer->m_Inventory.m_apItem || pShortcut->m_dwId>=(DWORD)g_pPlayer->m_Inventory.GetMax())return FALSE;
    CItemElem* item=g_pPlayer->m_Inventory.GetAtId(pShortcut->m_dwId);
    for(int i=0;i<3;++i)
        if(m_Rect[i].PtInRect(point)) return TrySetSlot(item,i);
#endif
    return FALSE;
}

BOOL CWndPiercing::OnChildNotify(UINT message,UINT nID,LRESULT* pLResult)
{
#ifdef __PIERCING_SM_TIME
    if(message==WNM_CLICKED && nID==WIDC_OK)
    {
        if(m_attempt.Pending() || IsDestroy()) return TRUE;
        RefreshSlots();
        if(m_removeOnly)
        {
            if(!CanRemoveSelected())return TRUE;
#ifdef __ONLINE
            const DWORD request=m_attempt.Begin(false,false);
            if(!request)return TRUE;
            if(GetDlgItem(WIDC_OK))GetDlgItem(WIDC_OK)->EnableWindow(FALSE);
            g_DPlay.SendPiercingRemoveV1(m_slotId[0],m_slotItemId[0],m_slotSerial[0],
                m_removeSlot,m_removeCard,request);
#endif
            return TRUE;
        }
        if(!m_pItemElem[0] || !m_pItemElem[1] ||
           !ValidSelection(m_pItemElem[0],m_pItemElem[1],m_pItemElem[2]))
        {
            g_WndMng.PutString(prj.GetText(TID_SBEVE_NOTUSEITEM));
            return TRUE;
        }
        const OBJID target=m_slotId[0],material=m_slotId[1],protection=m_slotId[2];
        const DWORD kind=m_pItemElem[1]->GetProp()->dwItemKind3;
        if(kind!=IK3_SOCKETCARD && kind!=IK3_SOCKETCARD2) {
            int fee=0;
            if(!UpgradeRecipeV1::PiercingFee(m_pItemElem[0]->GetProp()->dwItemRare,m_pItemElem[0]->GetProp()->dwItemLV,m_pItemElem[0]->m_piercingInfo.nPiercedSize,fee)) {
                g_WndMng.PutString("No valid piercing fee for this item or socket level.");return TRUE;
            }
            if(!g_pPlayer || g_pPlayer->GetGold()<fee) {
                g_WndMng.PutString(prj.GetText(TID_UPGRADE_ERROR_NOMONEY));return TRUE;
            }
        }
        const bool card=kind==IK3_SOCKETCARD || kind==IK3_SOCKETCARD2;
        if(!m_attempt.CanBegin(m_pItemElem[2]!=NULL,!card)){
            g_WndMng.PutString("Refill GProtect or right-click Protection to continue without it.");return TRUE;
        }
#ifdef __ONLINE
        const DWORD request=m_attempt.Begin(m_pItemElem[2]!=NULL,!card);
        if(!request)return TRUE;
        if(GetDlgItem(WIDC_OK))GetDlgItem(WIDC_OK)->EnableWindow(FALSE);
#ifdef __SOCKET_V2_GAMEPLAY_READY
        if(card){m_pendingCardNotice=m_slotItemId[1];g_DPlay.SendPiercing(target,material,request);}
        else
#endif
            g_DPlay.SendPiercingSize(target,material,protection,request);
#endif
        return TRUE;
    }
#endif
    if(message==WNM_CLICKED && nID==WIDC_CANCEL) { Destroy(); return TRUE; }
    return CWndNeuz::OnChildNotify(message,nID,pLResult);
}

void CWndPiercing::OnAttemptFinished(DWORD request,BYTE outcome)
{
    if(!m_attempt.Finish(request,outcome))return;
    const DWORD inserted=m_pendingCardNotice;
    m_pendingCardNotice=0;
    if(inserted && outcome==UpgradeAttemptV1::RESULT_SUCCESS)
    {
        ItemProp* card=prj.GetItemProp(inserted);
        if(card)
        {
            CString text;
            text.Format("%s added successfully.",card->szName);
            g_WndMng.PutString((LPCTSTR)text,NULL,0xff00ff00);
        }
    }
    RefreshSlots();
    if(m_removeOnly)
    {
        m_removeSlot=-1;m_removeCard=0;
        g_WndMng.PutString(outcome==UpgradeAttemptV1::RESULT_SUCCESS?
            "Socket card removed.": "Card not removed. Check Boboko, equipment, socket and penya.");
        return;
    }
    if(outcome==UpgradeAttemptV1::RESULT_REJECTED)
        g_WndMng.PutString(m_cardOnly?"Card not inserted. Check equipment, card and open socket.":
            "Piercing not applied. Check your equipment, materials and NPC.");
    else if(m_attempt.requireProtection&&!m_pItemElem[2])
        g_WndMng.PutString("GProtect used up. Add more or right-click Protection to continue without it.");
}

void CWndPiercing::OnDestroyChildWnd( CWndBase* pWndChild )
{
}

void CWndPiercing::OnDestroy(void)
{
    for(int i=0;i<3;++i) ClearSlot(i);
}

void CWndPiercing::OnLButtonDblClk(UINT nFlags,CPoint point)
{
    if(m_removeOnly && !m_Rect[0].PtInRect(point)){OnLButtonDown(nFlags,point);return;}
    OnRButtonUp(nFlags,point);
}

void CWndPiercing::OnRButtonUp(UINT nFlags,CPoint point)
{
    if(m_attempt.Pending())return;
    if(m_removeOnly){if(m_Rect[0].PtInRect(point))ClearSlot(0);return;}
    for(int i=0;i<3;++i)
        if(m_Rect[i].PtInRect(point)) { ClearSlot(i); if(i==2)m_attempt.AllowUnprotected(); return; }
}
