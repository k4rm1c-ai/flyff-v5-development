// MakeMapDoc.cpp : implementation of the CMakeMapDoc class
//

#include "stdafx.h"
#include "MakeMap.h"

#include "MakeMapDoc.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CMakeMapDoc

IMPLEMENT_DYNCREATE(CMakeMapDoc, CDocument)

BEGIN_MESSAGE_MAP(CMakeMapDoc, CDocument)
	//{{AFX_MSG_MAP(CMakeMapDoc)
		// NOTE - the ClassWizard will add and remove mapping macros here.
		//    DO NOT EDIT what you see in these blocks of generated code!
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CMakeMapDoc construction/destruction

CMakeMapDoc::CMakeMapDoc()
{
	// TODO: add one-time construction code here

}

CMakeMapDoc::~CMakeMapDoc()
{
}

BOOL CMakeMapDoc::OnNewDocument()
{
	if (!CDocument::OnNewDocument())
		return FALSE;

	// TODO: add reinitialization code here
	// (SDI documents will reuse this document)

	return TRUE;
}



/////////////////////////////////////////////////////////////////////////////
// CMakeMapDoc serialization

void CMakeMapDoc::Serialize(CArchive& ar)
{
	if (ar.IsStoring())
	{
		// TODO: add storing code here
	}
	else
	{
		// TODO: add loading code here
	}
}

/////////////////////////////////////////////////////////////////////////////
// CMakeMapDoc diagnostics

#ifdef _DEBUG
void CMakeMapDoc::AssertValid() const
{
	CDocument::AssertValid();
}

void CMakeMapDoc::Dump(CDumpContext& dc) const
{
	CDocument::Dump(dc);
}
#endif //_DEBUG

/////////////////////////////////////////////////////////////////////////////
// CMakeMapDoc commands
