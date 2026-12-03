#if !defined(AFX_SERVERSELECTER_H__EBAB968C_B982_4F80_9AC8_B6DB6993ADA7__INCLUDED_)
#define AFX_SERVERSELECTER_H__EBAB968C_B982_4F80_9AC8_B6DB6993ADA7__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// ServerSelecter.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CServerSelecter dialog

class CServerSelecter : public CDialog
{
// Construction
public:
	CServerSelecter(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CServerSelecter)
	enum { IDD = IDD_SERVER };
		// NOTE: the ClassWizard will add data members here
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CServerSelecter)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CServerSelecter)
		// NOTE: the ClassWizard will add member functions here
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_SERVERSELECTER_H__EBAB968C_B982_4F80_9AC8_B6DB6993ADA7__INCLUDED_)
