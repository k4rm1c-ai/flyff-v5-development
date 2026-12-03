// MergeMasterDlg.h : header file
//

#if !defined(AFX_MERGEMASTERDLG_H__89011B7B_8852_4F5D_9F12_BCBD5E5E639B__INCLUDED_)
#define AFX_MERGEMASTERDLG_H__89011B7B_8852_4F5D_9F12_BCBD5E5E639B__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

/////////////////////////////////////////////////////////////////////////////
// CMergeMasterDlg dialog

class CMergeMasterDlg : public CDialog
{
// Construction
public:
	CMergeMasterDlg(CWnd* pParent = NULL);	// standard constructor

// Dialog Data
	//{{AFX_DATA(CMergeMasterDlg)
	enum { IDD = IDD_MERGEMASTER_DIALOG };
		// NOTE: the ClassWizard will add data members here
	//}}AFX_DATA

	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CMergeMasterDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV support
	//}}AFX_VIRTUAL
	CStringArray m_astrMerge;
	
// Implementation
protected:
	HICON m_hIcon;
	void DoMerge() ;
	
	// Generated message map functions
	//{{AFX_MSG(CMergeMasterDlg)
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	afx_msg void OnTimer(UINT nIDEvent);
	afx_msg void OnMerge();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_MERGEMASTERDLG_H__89011B7B_8852_4F5D_9F12_BCBD5E5E639B__INCLUDED_)
