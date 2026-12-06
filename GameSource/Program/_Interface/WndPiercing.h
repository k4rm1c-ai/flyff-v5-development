#ifndef __WNDPIERCING__H
#define __WNDPIERCING__H
#include "UpgradeAttemptV1.h"

class CWndPiercing : public CWndNeuz 
{
public: 
	CItemElem* m_pItemElem[3];
	CRect      m_Rect[3];
    OBJID m_slotId[3];
    DWORD m_slotItemId[3],m_slotSerial[3];
    UpgradeAttemptV1::State m_attempt;
    BOOL m_cardOnly,m_removeOnly;
    int m_removeSlot;
    DWORD m_removeCard,m_pendingCardNotice;
    void SetCardRemovalMode(){m_removeOnly=TRUE;}
    CRect RemovalRect(int slot) const;
    BOOL CanRemoveSelected();
    void DrawRemoval(C2DRender* render);
    void SetCardInsertionMode() { m_cardOnly=TRUE; }
	
	CWndPiercing(); 
	~CWndPiercing(); 
	
	virtual BOOL    OnDropIcon( LPSHORTCUT pShortcut, CPoint point );
	BOOL TrySetSocketCard( CItemElem* pCard );
    // TRUE means the inventory click belongs to this applet, even if rejected.
    BOOL RouteInventoryClick(CItemElem* item);
    int ClassifyItem(CItemElem* item);
    BOOL TrySetSlot(CItemElem* item,int slot);
    BOOL ValidSelection(CItemElem* target,CItemElem* material,CItemElem* protection);
    CItemElem* LiveSlot(int slot);
    void RefreshSlots();
    void OnAttemptFinished(DWORD request,BYTE outcome);
    void ClearSlot(int slot);
	
	virtual BOOL	Initialize( CWndBase* pWndParent = NULL, DWORD nType = MB_OK ); 
	virtual BOOL	OnChildNotify( UINT message, UINT nID, LRESULT* pLResult ); 
	virtual void	OnDraw( C2DRender* p2DRender ); 
	virtual	void	OnInitialUpdate(); 
	virtual BOOL	OnCommand( UINT nID, DWORD dwMessage, CWndBase* pWndBase ); 
	virtual void	OnSize( UINT nType, int cx, int cy ); 
	virtual void	OnLButtonUp( UINT nFlags, CPoint point ); 
	virtual void	OnLButtonDown( UINT nFlags, CPoint point ); 
	virtual void	OnDestroyChildWnd( CWndBase* pWndChild );
	virtual	void	OnDestroy( void );
	virtual void	OnRButtonUp( UINT nFlags, CPoint point );
    virtual void OnLButtonDblClk(UINT nFlags,CPoint point);
}; 


#endif
