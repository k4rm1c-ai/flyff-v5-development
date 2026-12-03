// MakeMapView.h : interface of the CMakeMapView class
//
/////////////////////////////////////////////////////////////////////////////

#if !defined(AFX_MAKEMAPVIEW_H__82C9B487_65AE_4B88_A795_835B3AE2A68B__INCLUDED_)
#define AFX_MAKEMAPVIEW_H__82C9B487_65AE_4B88_A795_835B3AE2A68B__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000


class CMakeMapView : public CView, public CD3DApplication
{
protected: // create from serialization only
	CMakeMapView();
	DECLARE_DYNCREATE(CMakeMapView)

// Attributes
public:
	CMakeMapDoc* GetDocument();
	CD3DFont* m_pFont;
	C2DRender m_2DRender;
	CTexture m_texture;
	CRect m_rect;
	BOOL m_bDrag;
	CString m_strFileName;
	IMAGE m_image;
	int m_nWidth;
	int m_nHeight;
	CTexture m_texSmall;
	
// Operations
public:
	HRESULT ConfirmDevice( D3DCAPS9* pCaps, DWORD dwBehavior, 
		D3DFORMAT adapterFormat, D3DFORMAT backBufferFormat );
	HRESULT OneTimeSceneInit();
	HRESULT InitDeviceObjects();
	HRESULT RestoreDeviceObjects();
	HRESULT FrameMove();
	HRESULT Render();
	HRESULT InvalidateDeviceObjects();
	HRESULT DeleteDeviceObjects();
	HRESULT FinalCleanup();
	virtual HRESULT AdjustWindowForChange();
	VOID RenderScene() { Render3DEnvironment(); }
	HRESULT CheckForLostFullscreen();
	BOOL CreateDevice() ;
	
	HWND    m_hwndRenderWindow;
	HWND    m_hwndRenderFullScreen;

	
// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CMakeMapView)
	public:
	virtual void OnDraw(CDC* pDC);  // overridden to draw this view
	virtual BOOL PreCreateWindow(CREATESTRUCT& cs);
	virtual void OnInitialUpdate();
	protected:
	virtual BOOL OnPreparePrinting(CPrintInfo* pInfo);
	virtual void OnBeginPrinting(CDC* pDC, CPrintInfo* pInfo);
	virtual void OnEndPrinting(CDC* pDC, CPrintInfo* pInfo);
	virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam);
	//}}AFX_VIRTUAL

// Implementation
public:
	virtual ~CMakeMapView();
#ifdef _DEBUG
	virtual void AssertValid() const;
	virtual void Dump(CDumpContext& dc) const;
#endif

protected:

// Generated message map functions
protected:
	//{{AFX_MSG(CMakeMapView)
	afx_msg void OnFileOpen();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

#ifndef _DEBUG  // debug version in MakeMapView.cpp
inline CMakeMapDoc* CMakeMapView::GetDocument()
   { return (CMakeMapDoc*)m_pDocument; }
#endif

/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_MAKEMAPVIEW_H__82C9B487_65AE_4B88_A795_835B3AE2A68B__INCLUDED_)
