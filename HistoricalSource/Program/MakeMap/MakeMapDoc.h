// MakeMapDoc.h : interface of the CMakeMapDoc class
//
/////////////////////////////////////////////////////////////////////////////

#if !defined(AFX_MAKEMAPDOC_H__2083C811_B190_46FB_AFBA_AA85F495B3AD__INCLUDED_)
#define AFX_MAKEMAPDOC_H__2083C811_B190_46FB_AFBA_AA85F495B3AD__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000


class CMakeMapDoc : public CDocument
{
protected: // create from serialization only
	CMakeMapDoc();
	DECLARE_DYNCREATE(CMakeMapDoc)

// Attributes
public:

// Operations
public:

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CMakeMapDoc)
	public:
	virtual BOOL OnNewDocument();
	virtual void Serialize(CArchive& ar);
	//}}AFX_VIRTUAL

// Implementation
public:
	virtual ~CMakeMapDoc();
#ifdef _DEBUG
	virtual void AssertValid() const;
	virtual void Dump(CDumpContext& dc) const;
#endif

protected:

// Generated message map functions
protected:
	//{{AFX_MSG(CMakeMapDoc)
		// NOTE - the ClassWizard will add and remove member functions here.
		//    DO NOT EDIT what you see in these blocks of generated code !
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_MAKEMAPDOC_H__2083C811_B190_46FB_AFBA_AA85F495B3AD__INCLUDED_)
