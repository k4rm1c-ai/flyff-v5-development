// SaveResource.cpp : implementation file
//

#include "stdafx.h"
#include "ResourceTool.h"
#include "SaveResource.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CSaveResource dialog


CSaveResource::CSaveResource(CWnd* pParent /*=NULL*/)
	: CDialog(CSaveResource::IDD, pParent)
{
	//{{AFX_DATA_INIT(CSaveResource)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}


void CSaveResource::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CSaveResource)
	DDX_Control(pDX, IDC_EDIT_FILE_NAME, m_strMergeFileName);
	DDX_Control(pDX, IDC_RADIO_DECRYPTION, m_btnDecryption);
	DDX_Control(pDX, IDC_RADIO_ENCRYPTION, m_btnEncryption);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CSaveResource, CDialog)
	//{{AFX_MSG_MAP(CSaveResource)
	ON_BN_CLICKED(IDC_RADIO_ENCRYPTION, OnRadioEncryption)
	ON_BN_CLICKED(IDC_RADIO_DECRYPTION, OnRadioDecryption)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CSaveResource message handlers

BOOL CSaveResource::OnInitDialog() 
{
	CDialog::OnInitDialog();
	
	// TODO: Add extra initialization here

	m_btnEncryption.SetCheck( 1 );
	m_bEncryption = TRUE;
	
	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CSaveResource::OnRadioEncryption() 
{
	// TODO: Add your control notification handler code here

	m_bEncryption = TRUE;
	m_btnEncryption.SetCheck( 1 );
	m_btnDecryption.SetCheck( 0 );
}

void CSaveResource::OnRadioDecryption() 
{
	// TODO: Add your control notification handler code here

	m_bEncryption = FALSE;
	m_btnEncryption.SetCheck( 0 );
	m_btnDecryption.SetCheck( 1 );
	
}

void CSaveResource::OnOK() 
{
	// TODO: Add extra validation here

	g_bEncryption = m_bEncryption;
	m_strMergeFileName.GetLine( 1, g_strMergeFileName.GetBuffer( MAX_PATH ), MAX_PATH );

	CDialog::OnOK();
}
