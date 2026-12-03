// ResourceTool.h : main header file for the RESOURCETOOL application
//

#if !defined(AFX_RESOURCETOOL_H__F0FAAFEB_FF9D_436B_AFE5_FCD09CA342B1__INCLUDED_)
#define AFX_RESOURCETOOL_H__F0FAAFEB_FF9D_436B_AFE5_FCD09CA342B1__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#ifndef __AFXWIN_H__
	#error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"       // main symbols

/////////////////////////////////////////////////////////////////////////////
// CResourceToolApp:
// See ResourceTool.cpp for the implementation of this class
//

class CResourceToolApp : public CWinApp
{
public:
	CResourceToolApp();

	CString m_strArgumentFileName;
	int InterpriteScript( CScanner& s );
	
// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CResourceToolApp)
	public:
	virtual BOOL InitInstance();
	virtual int Run();
	//}}AFX_VIRTUAL

// Implementation
	//{{AFX_MSG(CResourceToolApp)
	afx_msg void OnAppAbout();
		// NOTE - the ClassWizard will add and remove member functions here.
		//    DO NOT EDIT what you see in these blocks of generated code !
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};


/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_RESOURCETOOL_H__F0FAAFEB_FF9D_436B_AFE5_FCD09CA342B1__INCLUDED_)
