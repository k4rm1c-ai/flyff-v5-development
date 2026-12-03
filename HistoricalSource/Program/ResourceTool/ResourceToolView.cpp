// ResourceToolView.cpp : implementation of the CResourceToolView class
//

#include "stdafx.h"
#include "ResourceTool.h"

#include "ResourceToolDoc.h"
#include "ResourceToolView.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CResourceToolView

IMPLEMENT_DYNCREATE(CResourceToolView, CView)

BEGIN_MESSAGE_MAP(CResourceToolView, CView)
	//{{AFX_MSG_MAP(CResourceToolView)
		// NOTE - the ClassWizard will add and remove mapping macros here.
		//    DO NOT EDIT what you see in these blocks of generated code!
	//}}AFX_MSG_MAP
	// Standard printing commands
	ON_COMMAND(ID_FILE_PRINT, CView::OnFilePrint)
	ON_COMMAND(ID_FILE_PRINT_DIRECT, CView::OnFilePrint)
	ON_COMMAND(ID_FILE_PRINT_PREVIEW, CView::OnFilePrintPreview)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CResourceToolView construction/destruction

CResourceToolView::CResourceToolView()
{
	// TODO: add construction code here

}

CResourceToolView::~CResourceToolView()
{
}

BOOL CResourceToolView::PreCreateWindow(CREATESTRUCT& cs)
{
	// TODO: Modify the Window class or styles here by modifying
	//  the CREATESTRUCT cs

	return CView::PreCreateWindow(cs);
}

/////////////////////////////////////////////////////////////////////////////
// CResourceToolView drawing

void CResourceToolView::OnDraw(CDC* pDC)
{
	CResourceToolDoc* pDoc = GetDocument();
	ASSERT_VALID(pDoc);
	// TODO: add draw code for native data here
	
    pDC->SetTextColor(RGB(0,0,0));
	

	pDC->TextOut( 0, 0, "파일 머지 툴 사용법" );
	
	pDC->TextOut( 0, 40, "=== 첫번째 방법 ===" );
	pDC->TextOut( 0, 60, "1. 메뉴 -> 파일열기" );
	pDC->TextOut( 0, 80, "2. 머지할 파일들을 Shift 나 Ctrl 키를 이용하여 싱글 or 멀티 선택후 열기" );
	pDC->TextOut( 0, 100, "3. 머지할 파일명을 적고 암호화 체크 확인 후 완료" );
	
	pDC->TextOut( 0, 140, "=== 두번째 방법 ===" );
	pDC->TextOut( 0, 160, "1. 실행파일에 스크립트 파일을 Drag & Drop 한다" );


	pDC->TextOut( 0, 200, "파일 포멧" );
	pDC->TextOut( 0, 220, "암호화(1) + 헤더크기(4) + " );
	pDC->TextOut( 0, 240, "버젼(7) + 파일 개수(2) + " );
	pDC->TextOut( 0, 260, "파일 이름길이(2) + 파일 이름(파일 이름길이) + 파일크기(4) + 파일위치(4) + ... " );
	pDC->TextOut( 0, 280, "파일 + ... " );
}

/////////////////////////////////////////////////////////////////////////////
// CResourceToolView printing

BOOL CResourceToolView::OnPreparePrinting(CPrintInfo* pInfo)
{
	// default preparation
	return DoPreparePrinting(pInfo);
}

void CResourceToolView::OnBeginPrinting(CDC* /*pDC*/, CPrintInfo* /*pInfo*/)
{
	// TODO: add extra initialization before printing
}

void CResourceToolView::OnEndPrinting(CDC* /*pDC*/, CPrintInfo* /*pInfo*/)
{
	// TODO: add cleanup after printing
}

/////////////////////////////////////////////////////////////////////////////
// CResourceToolView diagnostics

#ifdef _DEBUG
void CResourceToolView::AssertValid() const
{
	CView::AssertValid();
}

void CResourceToolView::Dump(CDumpContext& dc) const
{
	CView::Dump(dc);
}

CResourceToolDoc* CResourceToolView::GetDocument() // non-debug version is inline
{
	ASSERT(m_pDocument->IsKindOf(RUNTIME_CLASS(CResourceToolDoc)));
	return (CResourceToolDoc*)m_pDocument;
}
#endif //_DEBUG

/////////////////////////////////////////////////////////////////////////////
// CResourceToolView message handlers
