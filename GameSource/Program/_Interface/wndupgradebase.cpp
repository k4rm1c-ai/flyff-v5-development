#include "stdafx.h"
#include "defineItem.h"
#include "defineText.h"
#include "AppDefine.h"
#include "WndUpgradeBase.h"
#include "UpgradeInventoryV1.h"
#include "UpgradeUiPreviewV1.h"
#include "DPClient.h"
extern CDPClient g_DPlay;
#ifdef __UPGRADEBASE
CWndUpgradeBase::CWndUpgradeBase(BOOL element):m_bElement(element){
 SetPutRegInfo(FALSE);
 for(int i=0;i<MAX_UPGRADE;++i){m_pItemElem[i]=NULL;m_slotId[i]=NULL_ID;m_slotItemId[i]=m_slotSerial[i]=0;}
 for(int i=0;i<4;++i)m_Rect[i].SetRectEmpty();
}
CWndUpgradeBase::~CWndUpgradeBase(){}
static void SetUpgradeTitleV1(CWndBase* wnd,DWORD id,LPCTSTR value){
 CWndBase* ctrl=wnd->GetDlgItem(id);if(ctrl)ctrl->SetTitle(value);
}
void CWndUpgradeBase::OnInitialUpdate(){
 CWndNeuz::OnInitialUpdate();
 SetTitle(m_bElement?"Element Upgrade":"Normal Upgrade");
 SetUpgradeTitleV1(this,WIDC_STATIC4,m_bElement?"Element Upgrade":"Normal Upgrade");
 SetUpgradeTitleV1(this,WIDC_STATIC15,m_bElement?"Material: matching elemental card":"Material: Power Dice 4, 6 or 12");
 SetUpgradeTitleV1(this,WIDC_STATIC10,"Current:");
 SetUpgradeTitleV1(this,WIDC_STATIC16,m_bElement?"Support: Guru and Krasec (auto)":"Support: Mineral and Erons (auto)");
 if(GetDlgItem(WIDC_STATIC7)) GetDlgItem(WIDC_STATIC7)->SetToolTip("Double-click or right-click to remove protection or continue without it.");
 SetUpgradeTitleV1(this,WIDC_STATIC17,"SProtect / SProtect2 (+25% rate)");
 const DWORD ids[4]={WIDC_STATIC5,WIDC_STATIC6,WIDC_STATIC7,WIDC_STATIC12};
 for(int i=0;i<4;++i){LPWNDCTRL c=GetWndCtrl(ids[i]);if(c)m_Rect[i]=c->rect;}
 CWndInventory* inventory=(CWndInventory*)g_WndMng.CreateApplet(APP_INVENTORY);
 if(!inventory)return;
 inventory->BaseMouseCursor();
 CRect rc=inventory->GetWindowRect(TRUE),self=GetWindowRect(TRUE);CPoint pos=rc.TopLeft();
 if(pos.x>m_pWndRoot->GetWndRect().Width()/2)pos.x-=self.Width();else pos.x+=rc.Width();
 Move(pos);
}
BOOL CWndUpgradeBase::Initialize(CWndBase* parent,DWORD){return CWndNeuz::InitDialog(g_Neuz.GetSafeHwnd(),APP_TEST,0,0,parent);}
CItemElem* CWndUpgradeBase::LiveSlot(int slot){
 if(slot<0||slot>=MAX_UPGRADE||!g_pPlayer||!g_pPlayer->m_Inventory.m_apItem||m_slotId[slot]==NULL_ID||m_slotId[slot]>=(DWORD)g_pPlayer->m_Inventory.GetMax())return NULL;
 CItemElem* item=g_pPlayer->m_Inventory.GetAtId(m_slotId[slot]);
 if(!item||item->IsEmpty()||item!=m_pItemElem[slot]||item->m_dwObjId!=m_slotId[slot]||
    item->m_dwItemId!=m_slotItemId[slot]||item->m_dwSerialNumber!=m_slotSerial[slot])return NULL;
 return item;
}
void CWndUpgradeBase::ClearSlot(int slot){
 CItemElem* item=LiveSlot(slot);if(item)item->m_nTrade=0;
 m_pItemElem[slot]=NULL;m_slotId[slot]=NULL_ID;m_slotItemId[slot]=m_slotSerial[slot]=0;
}
void CWndUpgradeBase::RefreshSlots(){
 for(int i=0;i<MAX_UPGRADE;++i){
  if(m_slotId[i]==NULL_ID)continue;
  CItemElem* item=LiveSlot(i);
  if(!item||!UpgradeInventoryV1::Usable(g_pPlayer->m_Inventory,item,true))ClearSlot(i);
  else item->m_nTrade=i==0?1:item->m_nItemNum;
 }
}
int CWndUpgradeBase::ClassifyItem(CItemElem* item){
 if(!item||!item->GetProp())return -1;
 const ItemProp* p=item->GetProp();
 if(UpgradeRecipeV1::Protection(p->dwID))return 2;
 if(UpgradeRecipeV1::MaterialKind(Mode(),p->dwID,p->dwItemKind3))return 1;
 if(p->dwItemKind3==IK3_SUPSTONE&&UpgradeRecipeV1::SupportKind(p->dwID))return 3;
 if(UpgradeRecipeV1::TargetKind(p->dwItemKind2,p->dwItemKind3,Mode()))return 0;
 return -1;
}
BOOL CWndUpgradeBase::GetRecipe(CItemElem* target,CItemElem* material,UpgradeRecipeV1::Recipe& recipe){
 if(!target||!material||ClassifyItem(target)!=0||ClassifyItem(material)!=1)return FALSE;
#ifdef __S1201_NEW_SM_CODE
 if(target->m_nResistSMItemId!=0)return FALSE;
#endif
 const int current=m_bElement?target->m_nResistAbilityOption:target->GetAbilityOption();
 return UpgradeRecipeV1::Resolve(Mode(),material->m_dwItemId,current,target->m_bItemResist,recipe);
}
BOOL CWndUpgradeBase::TrySetSlot(CItemElem* item,int slot){
 if(m_attempt.Pending()||IsDestroy()||!g_pPlayer||!item||slot<0||slot>=MAX_UPGRADE)return FALSE;
 RefreshSlots();
 if(m_pItemElem[slot]==item)return TRUE;
 if(!UpgradeInventoryV1::Usable(g_pPlayer->m_Inventory,item)||ClassifyItem(item)!=slot)return FALSE;
 if(slot==0){
#ifdef __S1201_NEW_SM_CODE
  if(item->m_nResistSMItemId!=0){g_WndMng.PutString(prj.GetText(TID_GAME_NOTUPGRADE));return FALSE;}
#endif
  const int current=m_bElement?item->m_nResistAbilityOption:item->GetAbilityOption();
  if(current<0||current>=10){g_WndMng.PutString("This item is already at its upgrade limit.");return FALSE;}
 }
 CItemElem* target=slot==0?item:m_pItemElem[0];
 CItemElem* material=slot==1?item:m_pItemElem[1];
 UpgradeRecipeV1::Recipe recipe;
 if(target&&material&&!GetRecipe(target,material,recipe)){
  if(slot==0) ClearSlot(1); // changing equipment may require a new material tier
  else {g_WndMng.PutString(prj.GetText(TID_UPGRADE_ERROR_WRONGUPLEVEL));return FALSE;}
 }
 ClearSlot(slot);
 m_pItemElem[slot]=item;m_slotId[slot]=item->m_dwObjId;
 m_slotItemId[slot]=item->m_dwItemId;m_slotSerial[slot]=item->m_dwSerialNumber;
 item->m_nTrade=slot==0?1:item->m_nItemNum;
 if(slot==2) m_attempt.SelectProtection();
 return TRUE;
}
BOOL CWndUpgradeBase::RouteInventoryClick(CItemElem* item){
 const int slot=ClassifyItem(item);if(slot<0)return FALSE;
 // Supports are counted from the whole bag, not selected separately.
 if(slot==3)return TRUE;
 TrySetSlot(item,slot);return TRUE;
}
BOOL CWndUpgradeBase::OnDropIcon(LPSHORTCUT shortcut,CPoint point){
 if(!shortcut||!shortcut->m_pFromWnd||!g_pPlayer||shortcut->m_dwShortcut!=SHORTCUT_ITEM||shortcut->m_dwType!=ITYPE_ITEM)return FALSE;
 CWndBase* frame=shortcut->m_pFromWnd->GetFrameWnd();
 if(!frame||frame->GetWndId()!=APP_INVENTORY)return FALSE;
 if(!g_pPlayer->m_Inventory.m_apItem||shortcut->m_dwId>=(DWORD)g_pPlayer->m_Inventory.GetMax())return FALSE;
 CItemElem* item=g_pPlayer->m_Inventory.GetAtId(shortcut->m_dwId);
 for(int i=0;i<MAX_UPGRADE;++i)if(m_Rect[i].PtInRect(point))return TrySetSlot(item,i);
 if(m_Rect[3].PtInRect(point)&&ClassifyItem(item)==3)return TRUE;
 return FALSE;
}
void CWndUpgradeBase::OnDraw(C2DRender* render){
 RefreshSlots();
 CItemElem* target=m_pItemElem[0],*material=m_pItemElem[1];
 const int current=target?(m_bElement?target->m_nResistAbilityOption:target->GetAbilityOption()):0;
 const int element=target?target->m_bItemResist:UpgradeRecipeV1::NONE;
 const DWORD preview[3]={II_WEA_SWO_WOODEN,UpgradeRecipeV1::PreviewMaterial(Mode(),current,element),II_SYS_SYS_SCR_SMELPROT};
 for(int i=0;i<MAX_UPGRADE;++i){
  CItemElem* item=m_pItemElem[i];
  if(!item){UpgradeUiPreviewV1::Draw(render,preview[i],m_Rect[i]);continue;}
  if(item->m_pTexture)item->m_pTexture->Render(render,m_Rect[i].TopLeft(),255);
  if(item->GetProp()->dwPackMax>1){
   TCHAR buf[32];_stprintf(buf,"%d",item->m_nTrade);CSize sz=render->m_pFont->GetTextExtent(buf);
   render->TextOut(m_Rect[i].right-sz.cx-1,m_Rect[i].bottom-sz.cy-1,buf,0xff1010ff);
  }
  CPoint pt=GetMousePoint();
  if(m_Rect[i].PtInRect(pt)){CRect hit=m_Rect[i];ClientToScreen(&pt);ClientToScreen(&hit);g_WndMng.PutToolTip_Item((CItemBase*)item,pt,&hit);}
 }
 UpgradeRecipeV1::Recipe recipe;
 bool hasRecipe=GetRecipe(target,material,recipe)!=FALSE;
 if(!hasRecipe&&target&&!material)
  hasRecipe=UpgradeRecipeV1::Resolve(Mode(),preview[1],current,element,recipe);
 CString cost="--",level="--";
 if(target&&current>=0&&current<=10){
  level.Format("+%d",current);
  if(current<10) cost.Format("%d",2000*(current+1));
 }
 SetUpgradeTitleV1(this,WIDC_STATIC9,cost);SetUpgradeTitleV1(this,WIDC_STATIC11,level);
 CString protectionLabel=m_attempt.requireProtection&&!m_pItemElem[2]?"Protection (refill)":"Protection";
 if(m_pItemElem[2]&&m_pItemElem[2]->m_dwItemId==II_SYS_SYS_SCR_SMELPROT2)protectionLabel="SProtect2";
 SetUpgradeTitleV1(this,WIDC_STATIC3,protectionLabel);
 CString chanceLabel="Success chance: --";
 if(hasRecipe){
  const int quarters=UpgradeRecipeV1::ChanceQuarterUnits(recipe.chance,m_pItemElem[2]?m_pItemElem[2]->m_dwItemId:0);
  static const char* decimals[]={"",".25",".5",".75"};
  if(quarters>=0)chanceLabel.Format("Success: %d%s%%",quarters/4,decimals[quarters%4]);
 }
 SetUpgradeTitleV1(this,WIDC_STATIC17,chanceLabel);
 bool ready=false;
 CRect panel=m_Rect[3];render->RenderRect(panel,0xff9a9a9a);
 if(!hasRecipe){
  recipe.support[0]=m_bElement?II_GEN_MAT_SUP_GURU:II_GEN_MAT_SUP_MINERAL;
  recipe.support[1]=m_bElement?II_GEN_MAT_SUP_KRASEC:II_GEN_MAT_SUP_ERONS;
 }
 int available[2]={0,0};
 if(g_pPlayer){
  std::vector<UpgradeRecipeV1::Stack> stacks;
  UpgradeInventoryV1::CollectSupports(g_pPlayer->m_Inventory,recipe,stacks,available);
  ready=hasRecipe&&target&&material&&available[0]>=recipe.quantity&&available[1]>=recipe.quantity&&g_pPlayer->GetGold()>=recipe.penya;
 }
 for(int i=0;i<2;++i){
  const int y=panel.top+4+i*28;
  const bool enough=hasRecipe&&available[i]>=recipe.quantity;
  UpgradeUiPreviewV1::Draw(render,recipe.support[i],CRect(panel.left+5,y,panel.left+29,y+24),!enough);
  ItemProp* prop=prj.GetItemProp(recipe.support[i]);CString line;
  if(hasRecipe)line.Format("%s: %d / %d",prop?prop->szName:"Support",available[i],recipe.quantity);
  else line.Format("%s: %d / --",prop?prop->szName:"Support",available[i]);
  render->TextOut(panel.left+36,y+5,line,!hasRecipe?0xff305c82:enough?0xff225b34:0xffa03030);
 }
 if(GetDlgItem(WIDC_OK)) GetDlgItem(WIDC_OK)->EnableWindow(ready&&m_attempt.CanBegin(m_pItemElem[2]!=NULL));
}
void CWndUpgradeBase::OnAttemptFinished(DWORD request,BYTE outcome){
 if(!m_attempt.Finish(request,outcome))return;
 RefreshSlots();
 if(m_pItemElem[0]&&m_pItemElem[1]){
  const int current=m_bElement?m_pItemElem[0]->m_nResistAbilityOption:m_pItemElem[0]->GetAbilityOption();
  UpgradeRecipeV1::Recipe recipe;
  if(current<10&&!GetRecipe(m_pItemElem[0],m_pItemElem[1],recipe))ClearSlot(1);
 }
 if(outcome==UpgradeAttemptV1::RESULT_REJECTED)g_WndMng.PutString("Upgrade not applied. Check your equipment, materials and NPC.");
 else if(m_attempt.requireProtection&&!m_pItemElem[2])g_WndMng.PutString("SProtect used up. Add more or right-click Protection to continue without it.");
}
BOOL CWndUpgradeBase::OnChildNotify(UINT message,UINT nID,LRESULT* result){
 if(nID==WIDC_OK){
  if(m_attempt.Pending()||IsDestroy())return TRUE;
  RefreshSlots();UpgradeRecipeV1::Recipe recipe;
  if(!g_pPlayer||!GetRecipe(m_pItemElem[0],m_pItemElem[1],recipe)){g_WndMng.PutString(prj.GetText(TID_UPGRADE_ERROR_WRONGUPLEVEL));return TRUE;}
  std::vector<UpgradeRecipeV1::Stack> stacks;std::vector<UpgradeRecipeV1::Allocation> plan;int available[2];
  UpgradeInventoryV1::CollectSupports(g_pPlayer->m_Inventory,recipe,stacks,available);
  if(!UpgradeRecipeV1::BuildPlan(stacks,recipe,plan)){g_WndMng.PutString(prj.GetText(TID_UPGRADE_ERROR_NOSUPSTON));return TRUE;}
  if(g_pPlayer->GetGold()<recipe.penya){g_WndMng.PutString(prj.GetText(TID_UPGRADE_ERROR_NOMONEY));return TRUE;}
  if(!m_attempt.CanBegin(m_pItemElem[2]!=NULL)){
   g_WndMng.PutString("Refill SProtect or right-click Protection to continue without it.");return TRUE;
  }
#ifdef __ONLINE
  const DWORD request=m_attempt.Begin(m_pItemElem[2]!=NULL);
  if(!request)return TRUE;
  if(GetDlgItem(WIDC_OK))GetDlgItem(WIDC_OK)->EnableWindow(FALSE);
  // One request in flight. The server receipt follows every inventory delta.
  g_DPlay.SendUpgradeBase(m_slotId[0],m_slotId[1],NULL_ID,0,NULL_ID,0,NULL_ID,0,NULL_ID,0,m_slotId[2],request);
#endif
  return TRUE;
 }
 if(nID==WIDC_CANCEL){Destroy();return TRUE;}
 return CWndNeuz::OnChildNotify(message,nID,result);
}
BOOL CWndUpgradeBase::OnCommand(UINT id,DWORD message,CWndBase* wnd){return CWndNeuz::OnCommand(id,message,wnd);}
void CWndUpgradeBase::OnSize(UINT type,int cx,int cy){CWndNeuz::OnSize(type,cx,cy);}
void CWndUpgradeBase::OnLButtonUp(UINT,CPoint){}
void CWndUpgradeBase::OnLButtonDown(UINT,CPoint){}
void CWndUpgradeBase::OnDestroyChildWnd(CWndBase*){}
void CWndUpgradeBase::OnDestroy(void){for(int i=0;i<MAX_UPGRADE;++i)ClearSlot(i);}
void CWndUpgradeBase::OnLButtonDblClk(UINT flags,CPoint pt){
 OnRButtonUp(flags,pt);
}
void CWndUpgradeBase::OnRButtonUp(UINT,CPoint pt){
 if(m_attempt.Pending())return;
 for(int i=0;i<MAX_UPGRADE;++i)if(m_Rect[i].PtInRect(pt)){
  ClearSlot(i);if(i==2)m_attempt.AllowUnprotected();return;
 }
}
#endif
