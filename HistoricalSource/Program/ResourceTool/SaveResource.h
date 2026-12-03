#if !defined(AFX_SAVERESOURCE_H__ED65FD98_BE22_4CE5_B67C_660903D6BE07__INCLUDED_)
#define AFX_SAVERESOURCE_H__ED65FD98_BE22_4CE5_B67C_660903D6BE07__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// SaveResource.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CSaveResource dialog

#include "ResourceToolDoc.h"

class CSaveResource : public CDialog
{
// Construction
public:
	CSaveResource(CWnd* pParent = NULL);   // standard constructor

	bool m_bEncryption;

// Dialog Data
	//{{AFX_DATA(CSaveResource)
	enum { IDD = IDD_SAVE_RESOURCE_FILE };
	CEdit	m_strMergeFileName;
	CButton	m_btnDecryption;
	CButton	m_btnEncryption;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CSaveResource)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CSaveResource)
	virtual BOOL OnInitDialog();
	afx_msg void OnRadioEncryption();
	afx_msg void OnRadioDecryption();
	virtual void OnOK();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_SAVERESOURCE_H__ED65FD98_BE22_4CE5_B67C_660903D6BE07__INCLUDED_)
