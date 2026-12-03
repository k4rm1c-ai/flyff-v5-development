// ADOConvert.h: interface for the CADOConvert class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_ADOCONVERT_H__A179C55A_A72D_427F_86F2_4B6C10BD9185__INCLUDED_)
#define AFX_ADOCONVERT_H__A179C55A_A72D_427F_86F2_4B6C10BD9185__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000


#include "..\_network\objects\Obj.h"

class CADOConvert : public CMclThreadHandler
{
public:
	typedef	struct _EventItem
	{
		DWORD	pdwId[10];
		short	cb;
	}
	EventItem, *PEventItem;

	typedef struct _Convert
	{
		CString sName;
		CString sServerIndex;
		CString sIdPlayer;
		CString	sItem;
		CString	sIndex;
		CString	sObjIndex;
		CString	sEquipment;
		CString	sBank;
		CString	sBankIndex;
		CString	sBankObjIndex;
		CString	sJobSkill;
		CString sJobLv;

		void	init();
		void	Release();

		_Convert()
		{
			init();
		}
		~_Convert()
		{
			Release();
		}

	}CONVERT, *LPCONVERT;
	
public:
	sai79::CADODatabase			m_pDB;
	sai79::CADORecordset		m_pRs;

	CString						m_strConnection;
	CString						m_strQuery;

	INT							m_iStep;

	CONVERT						m_cv;
	EventItem					m_pppEventItem[MAX_JOB][3][100];
	CMover						m_mover;

	int							m_iCursor;

	CMclCritSec					m_cs;

public:
	CADOConvert();
	virtual ~CADOConvert();

	BOOL DBConnect();
	BOOL Exec();
	BOOL GetFieldValue();
	BOOL Update();
	VOID RebuildUpdateData();
	VOID ConvertOther();
	BOOL ConvertJobSkill();
	BOOL ConvertBankObjIndex();
	BOOL ConvertBankIndex();
	BOOL ConvertBank();
	BOOL ConvertEquipment();
	BOOL ConvertObjIndex();
	BOOL ConvertIndex();
	BOOL ConvertInventory();
	VOID ConvertJobLv();
	BOOL LoadScript();

	virtual unsigned ThreadHandlerProc(void);
};

#endif // !defined(AFX_ADOCONVERT_H__A179C55A_A72D_427F_86F2_4B6C10BD9185__INCLUDED_)
