#ifndef __WNDMESSENGER__H
#define __WNDMESSENGER__H

#include "WndFriendCtrl.h"
#include "WndPartyCtrl.h"
#ifdef __NEWGUILD
#include "WndGuildCtrl.h"
#endif // __NEWGUILD

class CWndMessenger : public CWndNeuz 
{ 
public: 
	CWndMessenger(); 
	~CWndMessenger(); 

	CWndMenu		m_menuState;
	CWndFriendCtrl	m_wndFriend;
	CWndPartyCtrl	m_wndParty;
#ifdef __NEWGUILD
	CWndGuildCtrl	m_wndGuild;
#endif // __NEWGUILD
	BOOL            m_bSearchOpen;
	CString			m_strTooltip;	// 접속표시 툴팁문자열 
	
	virtual void SetWndRect( CRect rectWnd, BOOL bOnSize );
	virtual void SerializeRegInfo( CAr& ar, DWORD& dwVersion );
	virtual BOOL Initialize( CWndBase* pWndParent = NULL, DWORD nType = MB_OK ); 
	virtual BOOL OnChildNotify( UINT message, UINT nID, LRESULT* pLResult ); 
	virtual void OnDraw( C2DRender* p2DRender ); 
	virtual	void OnInitialUpdate(); 
	virtual BOOL OnCommand( UINT nID, DWORD dwMessage, CWndBase* pWndBase ); 
	virtual void OnSize( UINT nType, int cx, int cy ); 
	virtual void OnLButtonUp( UINT nFlags, CPoint point ); 
	virtual void OnLButtonDown( UINT nFlags, CPoint point ); 
#ifdef __RENDER_SERVERINFO0608
	virtual void OnMouseWndSurface( CPoint point );
#endif
}; 
class CWndInstantMsg : public CWndNeuz 
{ 
public: 
	CTimer m_timer;
	CString m_strMessage;
	CWndInstantMsg(); 
	~CWndInstantMsg(); 
	
	CString m_strPlayer;
	
	void AddMessageJoin( LPCTSTR lpszJoinName );
	void AddMessage( LPCTSTR lpszFrom, LPCTSTR lpszMessage );
	
	virtual BOOL Initialize( CWndBase* pWndParent = NULL, DWORD nType = MB_OK ); 
	virtual BOOL OnChildNotify( UINT message, UINT nID, LRESULT* pLResult ); 
	virtual void OnDraw( C2DRender* p2DRender ); 
	virtual	void OnInitialUpdate(); 
	virtual BOOL OnCommand( UINT nID, DWORD dwMessage, CWndBase* pWndBase ); 
	virtual void OnSize( UINT nType, int cx, int cy ); 
	virtual void OnLButtonUp( UINT nFlags, CPoint point ); 
	virtual void OnLButtonDown( UINT nFlags, CPoint point ); 
}; 
class CWndMessage : public CWndNeuz 
{ 
	BOOL m_bMinimized;
	BOOL m_bTypingSent;
	BOOL m_bRemoteTyping;
	DWORD m_dwLastTypingSignal;
	DWORD m_dwLastTypingFocus;
	DWORD m_dwRemoteTypingUntil;
	DWORD m_dwRemoteLastFocus;
	DWORD m_dwAwaitingReplySince;
	BOOL m_bAwaitingReply;
	int m_nUnread;
	CRect m_rectExpanded;
	CString m_strExpandedTitle;
	void UpdateMessageTitle();
	void PositionMinimized();
	void SendTyping( BOOL active );
	void UpdatePresenceHint();
public: 
	CWndMessage(); 
	~CWndMessage(); 
	
	CString m_strPlayer;
	
	void InitSize( void );
	void MinimizeMessage();
	void RestoreMessage();
	void SetRemoteTyping( BOOL active );
	void SetExpandedTitle( LPCTSTR title );
	void AddMessage( LPCTSTR lpszFrom, LPCTSTR lpszMessage );
	void OnInputString();

	virtual void SetWndRect( CRect rectWnd, BOOL bOnSize );
	virtual BOOL Initialize( CWndBase* pWndParent = NULL, DWORD nType = MB_OK ); 
	virtual BOOL OnChildNotify( UINT message, UINT nID, LRESULT* pLResult ); 
	virtual void OnDraw( C2DRender* p2DRender ); 
	virtual	void OnInitialUpdate(); 
	virtual void OnDestroy();
	virtual BOOL OnCommand( UINT nID, DWORD dwMessage, CWndBase* pWndBase ); 
	virtual void OnSize( UINT nType, int cx, int cy ); 
	virtual void OnLButtonUp( UINT nFlags, CPoint point ); 
	virtual void OnLButtonDown( UINT nFlags, CPoint point ); 
}; 

class CWndMessageNote : public CWndNeuz 
{ 
public:
	TCHAR m_szName[ 64 ];
	DWORD m_dwUserId;

	CWndText* m_pWndText;
	CWndEdit* m_pEdit;
public: 
	CWndMessageNote(); 
	~CWndMessageNote(); 
	
	virtual BOOL Initialize( CWndBase* pWndParent = NULL, DWORD nType = MB_OK ); 
	virtual BOOL OnChildNotify( UINT message, UINT nID, LRESULT* pLResult ); 
	virtual void OnDraw( C2DRender* p2DRender ); 
	virtual	void OnInitialUpdate(); 
	virtual BOOL OnCommand( UINT nID, DWORD dwMessage, CWndBase* pWndBase ); 
	virtual void OnSize( UINT nType, int cx, int cy ); 
	virtual void OnLButtonUp( UINT nFlags, CPoint point ); 
	virtual void OnLButtonDown( UINT nFlags, CPoint point ); 
}; 

class CWndMessengerNote : public CWndNeuz 
{ 
public: 
	CWndMessengerNote(); 
	~CWndMessengerNote(); 
	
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
