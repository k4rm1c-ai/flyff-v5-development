#ifndef __WNDBANK__H
#define __WNDBANK__H

class CWndBank : public CWndNeuz 
{ 
public: 
//#ifdef __SSVRBANK
	CWndGold     m_wndGold[3];
	CWndItemCtrl m_wndItemCtrl[3];
	CRect RectItemCtrl[3];
	CRect RectGold[3];
	CWndStatic* pCost[3];
	BOOL  bUse[3];
//#else // __SSVRBANK
//	CWndGold     m_wndGold;
//	CWndItemCtrl m_wndItemCtrl;
//#endif // __SVRBANK
//	CWndItemCtrl m_wndCardCtrl;
//	CWndItemCtrl m_wndCubeCtrl;
#ifdef __YSBANK_IMAGE1014	
	CTexture*    m_pTexture;
#endif
	
	CWndBank(); 
	~CWndBank(); 
	
#ifdef __SSVRBANK
	void ReSetBank( void );
#endif // __SSVRBANK

	virtual BOOL Initialize( CWndBase* pWndParent = NULL, DWORD nType = MB_OK ); 
	virtual BOOL OnChildNotify( UINT message, UINT nID, LRESULT* pLResult ); 
	virtual void OnDraw( C2DRender* p2DRender ); 
	virtual	void OnInitialUpdate(); 
	virtual BOOL OnCommand( UINT nID, DWORD dwMessage, CWndBase* pWndBase ); 
	virtual void OnSize( UINT nType, int cx, int cy ); 
	virtual void OnLButtonUp( UINT nFlags, CPoint point ); 
	virtual void OnLButtonDown( UINT nFlags, CPoint point ); 
}; 

class CWndConfirmBank : public CWndNeuz 
{ 
public: 
	CWndConfirmBank(); 
	~CWndConfirmBank(); 
	
	virtual BOOL Initialize( CWndBase* pWndParent = NULL, DWORD nType = MB_OK ); 
	virtual BOOL OnChildNotify( UINT message, UINT nID, LRESULT* pLResult ); 
	virtual void OnDraw( C2DRender* p2DRender ); 
	virtual	void OnInitialUpdate(); 
	virtual BOOL OnCommand( UINT nID, DWORD dwMessage, CWndBase* pWndBase ); 
	virtual void OnSize( UINT nType, int cx, int cy ); 
	virtual void OnLButtonUp( UINT nFlags, CPoint point ); 
	virtual void OnLButtonDown( UINT nFlags, CPoint point ); 
}; 

class CWndBankPassword : public CWndNeuz 
{ 
public:
	int m_nFlags;
public: 
	CWndBankPassword(); 
	~CWndBankPassword(); 
	
	void SetBankPassword( int nFlags );	
	virtual BOOL Initialize( CWndBase* pWndParent = NULL, DWORD nType = MB_OK ); 
	virtual BOOL OnChildNotify( UINT message, UINT nID, LRESULT* pLResult ); 
	virtual void OnDraw( C2DRender* p2DRender ); 
	virtual	void OnInitialUpdate(); 
	virtual BOOL OnCommand( UINT nID, DWORD dwMessage, CWndBase* pWndBase ); 
	virtual void OnSize( UINT nType, int cx, int cy ); 
	virtual void OnLButtonUp( UINT nFlags, CPoint point ); 
	virtual void OnLButtonDown( UINT nFlags, CPoint point ); 
}; 


#endif
