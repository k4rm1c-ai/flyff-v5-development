// MakeMap.h : main header file for the MAKEMAP application
//

#if !defined(AFX_MAKEMAP_H__9A799D9A_650E_4A39_89AC_DE91B3BF1F80__INCLUDED_)
#define AFX_MAKEMAP_H__9A799D9A_650E_4A39_89AC_DE91B3BF1F80__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#ifndef __AFXWIN_H__
	#error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"       // main symbols

/////////////////////////////////////////////////////////////////////////////
// CMakeMapApp:
// See MakeMap.cpp for the implementation of this class
//

class CMakeMapApp : public CWinApp
{
public:
	CMakeMapApp();

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CMakeMapApp)
	public:
	virtual BOOL InitInstance();
	//}}AFX_VIRTUAL

// Implementation
	//{{AFX_MSG(CMakeMapApp)
	afx_msg void OnAppAbout();
		// NOTE - the ClassWizard will add and remove member functions here.
		//    DO NOT EDIT what you see in these blocks of generated code !
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};


/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_MAKEMAP_H__9A799D9A_650E_4A39_89AC_DE91B3BF1F80__INCLUDED_)
