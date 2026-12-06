#ifndef __WNDUPGRADEBASE__H
#define __WNDUPGRADEBASE__H
#ifdef __UPGRADEBASE
#include "UpgradeRecipeV1.h"
#include "UpgradeAttemptV1.h"
#define MAX_UPGRADE 3
class CWndUpgradeBase : public CWndNeuz {
public:
 CItemElem* m_pItemElem[MAX_UPGRADE];
 CRect m_Rect[4];
 OBJID m_slotId[MAX_UPGRADE];
 DWORD m_slotItemId[MAX_UPGRADE],m_slotSerial[MAX_UPGRADE];
 BOOL m_bElement;
 UpgradeAttemptV1::State m_attempt;
 explicit CWndUpgradeBase(BOOL element=FALSE);
 ~CWndUpgradeBase();
 int Mode() const{return m_bElement?UpgradeRecipeV1::ELEMENT:UpgradeRecipeV1::NORMAL;}
 int ClassifyItem(CItemElem* item);
 CItemElem* LiveSlot(int slot);
 void ClearSlot(int slot);
 void RefreshSlots();
    void OnAttemptFinished(DWORD request,BYTE outcome);
 BOOL GetRecipe(CItemElem* target,CItemElem* material,UpgradeRecipeV1::Recipe& recipe);
 BOOL TrySetSlot(CItemElem* item,int slot);
 BOOL RouteInventoryClick(CItemElem* item);
 virtual BOOL OnDropIcon(LPSHORTCUT shortcut,CPoint point);
 virtual BOOL Initialize(CWndBase* parent=NULL,DWORD type=MB_OK);
 virtual BOOL OnChildNotify(UINT message,UINT id,LRESULT* result);
 virtual void OnDraw(C2DRender* render);
 virtual void OnInitialUpdate();
 virtual BOOL OnCommand(UINT id,DWORD message,CWndBase* wnd);
 virtual void OnSize(UINT type,int cx,int cy);
 virtual void OnLButtonUp(UINT flags,CPoint point);
 virtual void OnLButtonDown(UINT flags,CPoint point);
 virtual void OnDestroyChildWnd(CWndBase* wnd);
 virtual void OnDestroy(void);
 virtual void OnRButtonUp(UINT flags,CPoint point);
 virtual void OnLButtonDblClk(UINT flags,CPoint point);
};
#endif
#endif
