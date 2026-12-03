// ResourceToolDoc.h : interface of the CResourceToolDoc class
//
/////////////////////////////////////////////////////////////////////////////

#if !defined(AFX_RESOURCETOOLDOC_H__BC0552D2_74E6_4271_AF05_59F1959646EC__INCLUDED_)
#define AFX_RESOURCETOOLDOC_H__BC0552D2_74E6_4271_AF05_59F1959646EC__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

class CResourceToolDoc : public CDocument
{
protected: // create from serialization only
	CResourceToolDoc();
	DECLARE_DYNCREATE(CResourceToolDoc)

// Attributes
public:
	friend void MergeFile( CString szFileName, bool bEncryption );
	void DeMergeFile( char *szFileName );

// Operations
public:

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CResourceToolDoc)
	public:
	virtual BOOL OnNewDocument();
	virtual void Serialize(CArchive& ar);
	//}}AFX_VIRTUAL

// Implementation
public:
	virtual ~CResourceToolDoc();
#ifdef _DEBUG
	virtual void AssertValid() const;
	virtual void Dump(CDumpContext& dc) const;
#endif

protected:

// Generated message map functions
protected:
	//{{AFX_MSG(CResourceToolDoc)
	afx_msg void OnFileOpen();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_RESOURCETOOLDOC_H__BC0552D2_74E6_4271_AF05_59F1959646EC__INCLUDED_)
