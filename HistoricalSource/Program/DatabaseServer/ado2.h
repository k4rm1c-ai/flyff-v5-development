#if !defined(AFX_ADO2_H_INCLUDED_)
#define AFX_ADO2_H_INCLUDED_

#if _MSC_VER >= 1000
#pragma once
#endif // _MSC_VER >= 1000

//*****************************************************************************
//*                                                                           *
//*                                                                           *
//*             Hwang ChiHwan's DB Classes based on ATL version 6.0           *
//*             ActiveX Data Object 2.0 wrapper Classes header file           *
//*                                                                           *
//*                                                                           *
//*    ado2.h: Interface for the ado class.                                   *
//*                                                                           *
//*                                                                           *
//*                                                                           *
//*                                                                           *
//*  This Program is programmed by Hwang ChiHwan. (C)sai79	                  *
//*  Tab Size of this text is 4. It is edited with Visual C++ 6.0 Enviroment  *
//*                                                                           *
//*                                                                           *
//*                                                                           *
//*****************************************************************************



#pragma warning (disable: 4146)

//#pragma message ("TODO: Add the path to <Oledb32.dll>, and <Msado15.dll> via Tools->Options->Directories->Include Files. This is usually <C:\\Program Files\\Common Files\\system\\ole db\\>, and <C:\\Program Files\\Common Files\\system\\ado\\>, respectively.")
// CG : In order to use this code against a different version of ADO, the appropriate
// ADO library needs to be used in the #import statement
//#import "C:\Program Files\Common Files\System\ADO\msado15.dll" rename("EOF", "EndOfFile")
#import <Msado15.dll>	rename("EOF", "EndOfFile")
//#import "C:\Program Files\Common Files\System\ado\MSJRO.DLL" no_namespace
#import <MSJRO.DLL>		no_namespace
//#import <Msado15.dll>  rename("EOF", "adoEOF") rename("BOF", "adoBOF")
#import <Oledb32.dll>	raw_interfaces_only exclude("IDBPromptInitialize", "IDataInitialize") no_auto_exclude

#pragma warning (default: 4146)

namespace sai79 
{

#include "adoint.h"
#include "icrsint.h"



//using namespace ADODB;

//*****************************************************************************
//*                                                                           *
//*                               Definitions                                 *
//*                                                                           *
//*  Definition for Global use of Application                                 *
//*                                                                           *
//*****************************************************************************

class CJetEngine;
class CADORecordset;
class CADOCommand;
class CADODatabase;
class CADOException;
class CADOParameter;



//*
//*****************************************************************************
//*                                                                           *
//*                             Class CADOConnectionEvents                    *
//*                                                                           *
//*                                                                           *
//*                                                                           *
//*  CADOConnectionEvents - ConnectionEventsVt                                *
//*                                                                           *
//*****************************************************************************
class CADOConnectionEvents : public ConnectionEventsVt
{
public :
	ULONG m_ulRefCount;
	CADOConnectionEvents():m_ulRefCount(0){}
	
	STDMETHOD(QueryInterface)(REFIID iid, LPVOID* ppvObject)
	{
		if(IsEqualIID(__uuidof(IUnknown), iid) || IsEqualIID(__uuidof(ConnectionEventsVt), iid)) 
		{
			*ppvObject = this;
			AddRef();
			return S_OK;
		}
		else 
			return E_NOINTERFACE;
	}
	
	STDMETHOD_(ULONG, AddRef)()
	{
		return m_ulRefCount++;
	}
	
	STDMETHOD_(ULONG, Release)()
	{
		if (--m_ulRefCount == 0)
		{
			delete this;
			return 0;
		}
		else 
			return m_ulRefCount;
	}

	STDMETHOD(BeginTransComplete)(LONG TransactionLevel, ADOError* pError, EventStatusEnum* adStatus, _ADOConnection* pConnection)
	{
		*adStatus = adStatusUnwantedEvent; 
		return S_OK;
	}
//*	
	STDMETHOD(InfoMessage)(ADOError* pError, EventStatusEnum* adStatus, _ADOConnection* pConnection)
	{
		*adStatus = adStatusUnwantedEvent; 
		return S_OK;
	}
		
	STDMETHOD(CommitTransComplete)(ADOError* pError, EventStatusEnum* adStatus, _ADOConnection* pConnection)
	{
		*adStatus = adStatusUnwantedEvent; 
		return S_OK;
	}
	
    STDMETHOD(RollbackTransComplete)(ADOError* pError, EventStatusEnum* adStatus, _ADOConnection* pConnection)
	{
		*adStatus = adStatusUnwantedEvent; 
		return S_OK;
	}
		
    STDMETHOD(WillExecute)(BSTR* Source, CursorTypeEnum* CursorType, LockTypeEnum* LockType, long* Options, EventStatusEnum* adStatus, _ADOCommand* pCommand, _ADORecordset* pRecordset, _ADOConnection* pConnection)
	{
		*adStatus = adStatusUnwantedEvent; 
		return S_OK;
    }   
	
	STDMETHOD(ExecuteComplete)(LONG RecordsAffected, ADOError* pError, EventStatusEnum* adStatus, _ADOCommand* pCommand, _ADORecordset* pRecordset, _ADOConnection* pConnection)
	{
		*adStatus = adStatusUnwantedEvent; 
		return S_OK;
	}
	
	STDMETHOD(WillConnect)(BSTR* ConnectionString, BSTR* UserID, BSTR* Password, long* Options, EventStatusEnum* adStatus, _ADOConnection* pConnection)
	{
		*adStatus = adStatusUnwantedEvent; 
		return S_OK;
	}
		
	STDMETHOD(ConnectComplete)(ADOError* pError, EventStatusEnum* adStatus, _ADOConnection* pConnection)	
	{
		*adStatus = adStatusUnwantedEvent; 
		return S_OK;
	}
		
    STDMETHOD(Disconnect)(EventStatusEnum* adStatus, _ADOConnection* pConnection)
	{
		*adStatus = adStatusUnwantedEvent; 
		return S_OK;
	}
};
//*/

/*
class CADOConnectionEventsEx : public CADOConnectionEvents
{
public:
//	CADORecordset*		m_pADORecordSet;

public:
	CADOConnectionEventsEx();
	virtual ~CADOConnectionEventsEx();
public:
	STDMETHOD(ExecuteComplete)(LONG RecordsAffected, ADOError* pError, EventStatusEnum* adStatus, _ADOCommand* pCommand, _ADORecordset* pRecordset, _ADOConnection* pConnection);
};
//*/






struct CADOFieldInfo
{
	CHAR			m_strName[30]; 
	SHORT			m_nType;
	LONG			m_lSize; 
	LONG			m_lDefinedSize;
	LONG			m_lAttributes;
	SHORT			m_nOrdinalPosition;
	BOOL			m_bRequired;   
	BOOL			m_bAllowZeroLength; 
	LONG			m_lCollatingOrder;  
};

CString IntToStr(int nVal);
CString LongToStr(long lVal);
CString ULongToStr(unsigned long ulVal);
CString DblToStr(double dblVal, int ndigits = 20);
CString DblToStr(float fltVal);


//*****************************************************************************
//*                                                                           *
//*                             Class CJetEngine                              *
//*                                                                           *
//*                                                                           *
//*                                                                           *
//*  CJetEngine                                                               *
//*                                                                           *
//*****************************************************************************
class CJetEngine
{
public:

	CJetEngine()
	{
	}

	virtual ~CJetEngine()
	{
	}

	static BOOL CCompactDatabase(CString strDatabaseSource, CString strDatabaseDestination);
};



//*****************************************************************************
//*                                                                           *
//*                             Class CADODatabase                            *
//*                                                                           *
//*                                                                           *
//*                                                                           *
//*  CADODatabase                                                             *
//*                                                                           *
//*****************************************************************************
class CADODatabase
{
public:
	enum cadoConnectModeEnum
    {	
		connectModeUnknown			= ADODB::adModeUnknown,
		connectModeRead				= ADODB::adModeRead,
		connectModeWrite			= ADODB::adModeWrite,
		connectModeReadWrite		= ADODB::adModeReadWrite,
		connectModeShareDenyRead	= ADODB::adModeShareDenyRead,
		connectModeShareDenyWrite	= ADODB::adModeShareDenyWrite,
		connectModeShareExclusive	= ADODB::adModeShareExclusive,
		connectModeShareDenyNone	= ADODB::adModeShareDenyNone
    };


	ADODB::_ConnectionPtr			m_pConnection;
	CADOConnectionEvents*			m_pCE;
	DWORD							m_dwCnEvents;

protected:
	CString							m_strConnection;
	CString 						m_strLastError;
	CString 						m_strErrorDescription;
	DWORD 							m_dwLastError;
	INT 							m_nRecordsAffected;
	LONG 							m_nConnectionTimeout;

public:
	CADODatabase();
	virtual ~CADODatabase();
	
			BOOL					Open(LPCTSTR lpstrConnection = _T(""), LPCTSTR lpstrUserID = _T(""), LPCTSTR lpstrPassword = _T(""));
			BOOL					Execute(LPCTSTR lpstrExec);
			DWORD					GetRecordCount(ADODB::_RecordsetPtr m_pRs);

			BOOL					IsOpen();
			VOID					Close();

			CString					GetComError(const _com_error& e);
			CString 				GetProviderError();
			HRESULT 				SetConnectionEvents();
			HRESULT 				ClearConnectionEvents();

	virtual CADOConnectionEvents*	AllocConnectionEvents();

	inline	ADODB::_ConnectionPtr	GetActiveConnection()									{	return m_pConnection; }
	inline	INT						GetRecordsAffected()									{	return m_nRecordsAffected; }
	inline	LONG					BeginTransaction()										{	return m_pConnection->BeginTrans(); }
	inline	LONG					CommitTransaction()										{	return m_pConnection->CommitTrans(); }
	inline	LONG					RollbackTransaction()									{	return m_pConnection->RollbackTrans(); }

	inline	VOID					SetConnectionMode(cadoConnectModeEnum nMode)			{	m_pConnection->PutMode((enum ADODB::ConnectModeEnum)nMode); }
	inline	VOID 					SetConnectionString(LPCTSTR lpstrConnection)			{	m_strConnection = lpstrConnection; }
	inline	CString 				GetConnectionString()									{	return m_strConnection; }
	inline	CString 				GetLastErrorString()									{	return m_strLastError; }
	inline	DWORD 					GetLastError()											{	return m_dwLastError; }
	inline	CString 				GetErrorDescription()									{	return m_strErrorDescription; }
	inline	VOID 					SetConnectionTimeout(long nConnectionTimeout = 30)		{	m_nConnectionTimeout = nConnectionTimeout; }

protected:
			void					dump_com_error(_com_error &e);
};


//*****************************************************************************
//*                                                                           *
//*                             Class CADORecordset                           *
//*                                                                           *
//*                                                                           *
//*                                                                           *
//*  CADORecordset                                                            *
//*                                                                           *
//*****************************************************************************
class CADORecordset
{
public:
	enum cadoOpenEnum
	{
		openUnknown					= 0,
		openQuery					= 1,
		openTable 					= 2,
		openStoredProc 				= 3,
		openAsync 					= 4
	};

	enum cadoEditEnum
	{
		dbEditNone 					= 0,
		dbEditNew 					= 1,
		dbEdit 						= 2
	};
	
	enum cadoPositionEnum
	{
	
		positionUnknown 			= -1,
		positionBOF 				= -2,
		positionEOF 				= -3
	};
	
	enum cadoSearchEnum
	{	
		searchForward				= 1,
		searchBackward				= -1
	};

	enum cadoDataType
	{
		typeEmpty 					= ADODB::adEmpty,
		typeTinyInt 				= ADODB::adTinyInt,
		typeSmallInt 				= ADODB::adSmallInt,
		typeInteger 				= ADODB::adInteger,
		typeBigInt 					= ADODB::adBigInt,
		typeUnsignedTinyInt 		= ADODB::adUnsignedTinyInt,
		typeUnsignedSmallInt 		= ADODB::adUnsignedSmallInt,
		typeUnsignedInt 			= ADODB::adUnsignedInt,
		typeUnsignedBigInt 			= ADODB::adUnsignedBigInt,
		typeSingle 					= ADODB::adSingle,
		typeDouble 					= ADODB::adDouble,
		typeCurrency 				= ADODB::adCurrency,
		typeDecimal 				= ADODB::adDecimal,
		typeNumeric 				= ADODB::adNumeric,
		typeBoolean 				= ADODB::adBoolean,
		typeError 					= ADODB::adError,
		typeUserDefined 			= ADODB::adUserDefined,
		typeVariant 				= ADODB::adVariant,
		typeIDispatch 				= ADODB::adIDispatch,
		typeIUnknown 				= ADODB::adIUnknown,
		typeGUID 					= ADODB::adGUID,
		typeDate 					= ADODB::adDate,
		typeDBDate 					= ADODB::adDBDate,
		typeDBTime 					= ADODB::adDBTime,
		typeDBTimeStamp 			= ADODB::adDBTimeStamp,
		typeBSTR 					= ADODB::adBSTR,
		typeChar 					= ADODB::adChar,
		typeVarChar 				= ADODB::adVarChar,
		typeLongVarChar 			= ADODB::adLongVarChar,
		typeWChar 					= ADODB::adWChar,
		typeVarWChar 				= ADODB::adVarWChar,
		typeLongVarWChar 			= ADODB::adLongVarWChar,
		typeBinary 					= ADODB::adBinary,
		typeVarBinary 				= ADODB::adVarBinary,
		typeLongVarBinary 			= ADODB::adLongVarBinary,
		typeChapter 				= ADODB::adChapter,
		typeFileTime 				= ADODB::adFileTime,
		typePropVariant 			= ADODB::adPropVariant,
		typeVarNumeric 				= ADODB::adVarNumeric,
		typeArray 					= ADODB::adVariant
	};
	
	enum cadoSchemaType 
	{
		schemaSpecific				= ADODB::adSchemaProviderSpecific,	
		schemaAsserts				= ADODB::adSchemaAsserts,
		schemaCatalog				= ADODB::adSchemaCatalogs,
		schemaCharacterSet			= ADODB::adSchemaCharacterSets,
		schemaCollections			= ADODB::adSchemaCollations,
		schemaColumns				= ADODB::adSchemaColumns,
		schemaConstraints			= ADODB::adSchemaCheckConstraints,
		schemaConstraintColumnUsage = ADODB::adSchemaConstraintColumnUsage,
		schemaConstraintTableUsage  = ADODB::adSchemaConstraintTableUsage,
		shemaKeyColumnUsage			= ADODB::adSchemaKeyColumnUsage,
		schemaTableConstraints		= ADODB::adSchemaTableConstraints,
		schemaColumnsDomainUsage	= ADODB::adSchemaColumnsDomainUsage,
		schemaIndexes				= ADODB::adSchemaIndexes,
		schemaColumnPrivileges		= ADODB::adSchemaColumnPrivileges,
		schemaTablePrivileges		= ADODB::adSchemaTablePrivileges,
		schemaUsagePrivileges		= ADODB::adSchemaUsagePrivileges,
		schemaProcedures			= ADODB::adSchemaProcedures,
		schemaTables				= ADODB::adSchemaTables,
		schemaProviderTypes			= ADODB::adSchemaProviderTypes,
		schemaViews					= ADODB::adSchemaViews,
		schemaProcedureParameters	= ADODB::adSchemaProcedureParameters,
		schemaForeignKeys			= ADODB::adSchemaForeignKeys,
		schemaPrimaryKeys			= ADODB::adSchemaPrimaryKeys,
		schemaProcedureColumns		= ADODB::adSchemaProcedureColumns,
		schemaDBInfoKeywords		= ADODB::adSchemaDBInfoKeywords,
		schemaDBInfoLiterals		= ADODB::adSchemaDBInfoLiterals,
		schemaCubes					= ADODB::adSchemaCubes,
		schemaDimensions			= ADODB::adSchemaDimensions,
		schemaHierarchies			= ADODB::adSchemaHierarchies, 
		schemaLevels				= ADODB::adSchemaLevels,
		schemaMeasures				= ADODB::adSchemaMeasures,
		schemaProperties			= ADODB::adSchemaProperties,
		schemaMembers				= ADODB::adSchemaMembers,
	}; 


	ADODB::_RecordsetPtr			m_pRecordset;
	ADODB::_CommandPtr				m_pCmd;
	
protected:
	ADODB::_ConnectionPtr			m_pConnection;
	int								m_nSearchDirection;
	CString							m_strFind;
	_variant_t						m_varBookFind;
	_variant_t						m_varBookmark;
	int								m_nEditStatus;
	CString							m_strLastError;
	DWORD							m_dwLastError;
	IADORecordBinding*				m_pRecBinding;
	CString							m_strQuery;


public:
	//	constructor & destructor
	CADORecordset();
	CADORecordset(CADODatabase* pAdoDatabase);
	virtual ~CADORecordset();
	

			BOOL						Clone(CADORecordset& pRs);

			BOOL 						SetFieldValue(int nIndex, int nValue);
			BOOL 						SetFieldValue(int nIndex, long lValue);
			BOOL 						SetFieldValue(int nIndex, unsigned long lValue);
			BOOL 						SetFieldValue(int nIndex, double dblValue);
			BOOL 						SetFieldValue(int nIndex, CString strValue);
			BOOL 						SetFieldValue(int nIndex, COleDateTime time);
			BOOL 						SetFieldValue(int nIndex, bool bValue);
			BOOL 						SetFieldValue(int nIndex, COleCurrency cyValue);
			BOOL 						SetFieldValue(int nIndex, _variant_t vtValue);

			BOOL 						SetFieldValue(LPCTSTR lpFieldName, int nValue);
			BOOL 						SetFieldValue(LPCTSTR lpFieldName, long lValue);
			BOOL 						SetFieldValue(LPCTSTR lpFieldName, unsigned long lValue);
			BOOL 						SetFieldValue(LPCTSTR lpFieldName, double dblValue);
			BOOL 						SetFieldValue(LPCTSTR lpFieldName, CString strValue);
			BOOL 						SetFieldValue(LPCTSTR lpFieldName, LPSTR strValue);
			BOOL 						SetFieldValue(LPCTSTR lpFieldName, COleDateTime time);
			BOOL 						SetFieldValue(LPCTSTR lpFieldName, bool bValue);
			BOOL 						SetFieldValue(LPCTSTR lpFieldName, COleCurrency cyValue);
			BOOL 						SetFieldValue(LPCTSTR lpFieldName, _variant_t vtValue);

			BOOL 						SetFieldEmpty(int nIndex);
			BOOL 						SetFieldEmpty(LPCTSTR lpFieldName);

			void 						CancelUpdate();
			BOOL 						Update();
			void 						Edit();
			BOOL 						AddNew();
			BOOL 						AddNew(CADORecordBinding &pAdoRecordBinding);

			BOOL 						Find(LPCTSTR lpFind, int nSearchDirection = CADORecordset::searchForward);
			BOOL 						FindFirst(LPCTSTR lpFind);
			BOOL						FindNext();

	
	inline	CString						GetQuery()											{	return m_strQuery; };
	inline	void 						SetQuery(LPCSTR strQuery) 							{	m_strQuery = strQuery; };

			BOOL 						RecordBinding(CADORecordBinding &pAdoRecordBinding);
			DWORD 						GetRecordCount();
			BOOL 						IsOpen();
			void 						Close();
			BOOL 						Open(ADODB::_ConnectionPtr mpdb, LPCTSTR lpstrExec = _T(""), int nOption = CADORecordset::openUnknown);
			BOOL 						Open(LPCTSTR lpstrExec = _T(""), int nOption = CADORecordset::openUnknown);
			BOOL 						OpenSchema(int nSchema, LPCTSTR SchemaID = _T(""));

	inline	long 						GetFieldCount()										{	return m_pRecordset->Fields->GetCount();};

			BOOL 						GetFieldValue(int nIndex, int& nValue);
			BOOL 						GetFieldValue(int nIndex, long& lValue);
			BOOL 						GetFieldValue(int nIndex, unsigned long& ulValue);
			BOOL 						GetFieldValue(int nIndex, double& dbValue);
			BOOL 						GetFieldValue(int nIndex, CString& strValue, CString strDateFormat = _T(""));
			BOOL 						GetFieldValue(int nIndex, COleDateTime& time);
			BOOL 						GetFieldValue(int nIndex, bool& bValue);
			BOOL 						GetFieldValue(int nIndex, COleCurrency& cyValue);
			BOOL 						GetFieldValue(int nIndex, _variant_t& vtValue);

			BOOL 						GetFieldValue(LPCTSTR lpFieldName, int& nValue);
			BOOL 						GetFieldValue(LPCTSTR lpFieldName, long& lValue);
			BOOL 						GetFieldValue(LPCTSTR lpFieldName, unsigned long& ulValue);
			BOOL 						GetFieldValue(LPCTSTR lpFieldName, double& dbValue);
			BOOL 						GetFieldValue(LPCTSTR lpFieldName, CString& strValue, CString strDateFormat = _T(""));
			BOOL 						GetFieldValue(LPCTSTR lpFieldName, LPSTR strValue, CString strDateFormat = _T(""));
			BOOL 						GetFieldValue(LPCTSTR lpFieldName, COleDateTime& time);
			BOOL 						GetFieldValue(LPCTSTR lpFieldName, bool& bValue);
			BOOL 						GetFieldValue(LPCTSTR lpFieldName, COleCurrency& cyValue);
			BOOL 						GetFieldValue(LPCTSTR lpFieldName, _variant_t& vtValue);
	
			BOOL 						IsFieldNull(LPCTSTR lpFieldName);
			BOOL 						IsFieldNull(int nIndex);
			BOOL 						IsFieldEmpty(LPCTSTR lpFieldName);
			BOOL 						IsFieldEmpty(int nIndex);	

			BOOL 						IsEof()												{	return m_pRecordset->EndOfFile == VARIANT_TRUE;};
			BOOL 						IsEOF()												{	return m_pRecordset->EndOfFile == VARIANT_TRUE;};
			BOOL 						IsBof()												{	return m_pRecordset->BOF == VARIANT_TRUE;};
			BOOL 						IsBOF()												{	return m_pRecordset->BOF == VARIANT_TRUE;};
			VOID 						MoveFirst()											{	m_pRecordset->MoveFirst();};
			VOID 						MoveNext()											{	m_pRecordset->MoveNext();};
			VOID 						MovePrevious()										{	m_pRecordset->MovePrevious();};
			VOID 						MoveLast()											{	m_pRecordset->MoveLast();};
			LONG 						GetAbsolutePage()									{	return m_pRecordset->GetAbsolutePage();};
			VOID 						SetAbsolutePage(int nPage)							{	m_pRecordset->PutAbsolutePage((enum ADODB::PositionEnum)nPage);};
			LONG 						GetPageCount()										{	return m_pRecordset->GetPageCount();};
			LONG 						GetPageSize()										{	return m_pRecordset->GetPageSize();};
			VOID 						SetPageSize(int nSize)								{	m_pRecordset->PutPageSize(nSize);};
			LONG 						GetAbsolutePosition()								{	return m_pRecordset->GetAbsolutePosition();};
			VOID 						SetAbsolutePosition(int nPosition)					{	m_pRecordset->PutAbsolutePosition((enum ADODB::PositionEnum)nPosition);};

			BOOL  						GetFieldInfo(LPCTSTR lpFieldName, CADOFieldInfo* fldInfo);
			BOOL  						GetFieldInfo(int nIndex, CADOFieldInfo* fldInfo);
			BOOL  						AppendChunk(LPCTSTR lpFieldName, LPVOID lpData, UINT nBytes);
			BOOL  						AppendChunk(int nIndex, LPVOID lpData, UINT nBytes);

			BOOL  						GetChunk(LPCTSTR lpFieldName, CString& strValue);
			BOOL  						GetChunk(int nIndex, CString& strValue);
			
			BOOL  						GetChunk(LPCTSTR lpFieldName, LPVOID pData);
			BOOL  						GetChunk(int nIndex, LPVOID pData);

			CString  					GetString(LPCTSTR lpCols, LPCTSTR lpRows, LPCTSTR lpNull, long numRows = 0);

	inline	CString  					GetLastErrorString()								{	return m_strLastError;};
	inline	DWORD  						GetLastError()										{	return m_dwLastError;};
	inline	void  						GetBookmark()										{	m_varBookmark = m_pRecordset->Bookmark;};

			BOOL  						SetBookmark();
			BOOL  						Delete();

	inline	BOOL  						IsConnectionOpen()									{	return m_pConnection != NULL && m_pConnection->GetState() != ADODB::adStateClosed;};
	inline	ADODB::_RecordsetPtr		GetRecordset()										{	return m_pRecordset;};
	inline	ADODB::_ConnectionPtr		GetActiveConnection()								{	return m_pConnection;};

			BOOL  						SetFilter(LPCTSTR strFilter);
			BOOL  						SetSort(LPCTSTR lpstrCriteria);
			BOOL  						SaveAsXML(LPCTSTR lpstrXMLFile);
			BOOL  						OpenXML(LPCTSTR lpstrXMLFile);
			BOOL  						Execute(CADOCommand* pCommand);
			BOOL  						Requery();



protected:
			void  						dump_com_error(_com_error &e);
			BOOL  						PutFieldValue(LPCTSTR lpFieldName, _variant_t vtFld);
			BOOL  						PutFieldValue(_variant_t vtIndex, _variant_t vtFld);
			BOOL  						GetFieldInfo(ADODB::FieldPtr pField, CADOFieldInfo* fldInfo);
			BOOL  						GetChunk(ADODB::FieldPtr pField, CString& strValue);
			BOOL  						GetChunk(ADODB::FieldPtr pField, LPVOID lpData);
			BOOL  						AppendChunk(ADODB::FieldPtr pField, LPVOID lpData, UINT nBytes);
		
};


//*****************************************************************************
//*                                                                           *
//*                             Class CADOParameter                           *
//*                                                                           *
//*                                                                           *
//*                                                                           *
//*  CADOParameter                                                            *
//*                                                                           *
//*****************************************************************************
class CADOParameter
{
public:

	enum cadoParameterDirection
	{
		paramUnknown			= ADODB::adParamUnknown,
		paramInput				= ADODB::adParamInput,
		paramOutput				= ADODB::adParamOutput,
		paramInputOutput		= ADODB::adParamInputOutput,
		paramReturnValue		= ADODB::adParamReturnValue 
	};

	CADOParameter(int nType, long lSize = 0, int nDirection = paramInput, CString strName = _T(""));
	
	virtual ~CADOParameter()
	{
		m_pParameter.Release();

		m_pParameter			= NULL;
		m_strName				= _T("");
	}

	inline	void 						SetPrecision(int nPrecision)						{	m_pParameter->PutPrecision(nPrecision);};
	inline	void 						SetScale(int nScale)								{	m_pParameter->PutNumericScale(nScale);};

			BOOL						SetValue(int nValue);
			BOOL 						SetValue(long lValue);
			BOOL 						SetValue(double dbValue);
			BOOL 						SetValue(CString strValue);
			BOOL 						SetValue(COleDateTime time);
			BOOL 						SetValue(_variant_t vtValue);
			BOOL 						GetValue(int& nValue);
			BOOL 						GetValue(long& lValue);
			BOOL 						GetValue(double& dbValue);
			BOOL 						GetValue(CString& strValue, CString strDateFormat = _T(""));
			BOOL 						GetValue(COleDateTime& time);
			BOOL 						GetValue(_variant_t& vtValue);

	inline	void 						SetName(CString strName)							{	m_strName = strName;};
	inline	CString 					GetName()											{	return m_strName;};
	inline	int 						GetType()											{	return m_nType;};
	inline	ADODB::_ParameterPtr		GetParameter()										{	return m_pParameter;};

protected:
			void 						dump_com_error(_com_error &e);
	
protected:
	ADODB::_ParameterPtr			m_pParameter;
	CString							m_strName;
	int								m_nType;
	CString							m_strLastError;
	DWORD							m_dwLastError;
};



//*****************************************************************************
//*                                                                           *
//*                             Class CADOCommand                             *
//*                                                                           *
//*                                                                           *
//*                                                                           *
//*  CADOCommand                                                              *
//*                                                                           *
//*****************************************************************************
class CADOCommand
{
public:
	enum cadoCommandType
	{
		typeCmdText				= ADODB::adCmdText,
		typeCmdTable			= ADODB::adCmdTable,
		typeCmdTableDirect		= ADODB::adCmdTableDirect,
		typeCmdStoredProc		= ADODB::adCmdStoredProc,
		typeCmdUnknown			= ADODB::adCmdUnknown,
		typeCmdFile				= ADODB::adCmdFile
	};
	
	CADOCommand(CADODatabase* pAdoDatabase, CString strCommandText = _T(""), int nCommandType = typeCmdStoredProc);
		
	virtual ~CADOCommand()
	{
		m_pCommand.Release();
		m_pCommand = NULL;
		m_strCommandText = _T("");
	}

	inline	void						SetTimeout(long nTimeOut)								{	m_pCommand->PutCommandTimeout(nTimeOut);};

			void						SetText(CString strCommandText);
			void						SetType(int nCommandType);

	inline	int  						GetType()												{	return m_nCommandType;};
	
			BOOL  						AddParameter(CADOParameter* pAdoParameter);
			BOOL  						AddParameter(CString strName, int nType, int nDirection, long lSize, int nValue);
			BOOL  						AddParameter(CString strName, int nType, int nDirection, long lSize, long lValue);
			BOOL  						AddParameter(CString strName, int nType, int nDirection, long lSize, double dblValue, int nPrecision = 0, int nScale = 0);
			BOOL  						AddParameter(CString strName, int nType, int nDirection, long lSize, CString strValue);
			BOOL  						AddParameter(CString strName, int nType, int nDirection, long lSize, COleDateTime time);
			BOOL  						AddParameter(CString strName, int nType, int nDirection, long lSize, _variant_t vtValue, int nPrecision = 0, int nScale = 0);

	inline	CString  					GetText()												{	return m_strCommandText;};
			BOOL  						Execute();

	inline	int  						GetRecordsAffected()									{	return m_nRecordsAffected;};
	inline	ADODB::_CommandPtr			GetCommand()											{	return m_pCommand;};

protected:
			void		 				dump_com_error(_com_error &e);

protected:
	ADODB::_CommandPtr		m_pCommand;
	int						m_nCommandType;
	int						m_nRecordsAffected;
	CString					m_strCommandText;
	CString					m_strLastError;
	DWORD					m_dwLastError;
};


//*****************************************************************************
//*                                                                           *
//*                             Class CADOException                           *
//*                                                                           *
//*                                                                           *
//*                                                                           *
//*  CADOException                                                            *
//*                                                                           *
//*****************************************************************************
class CADOException : public CException
{
public:

	enum
	{
		noError,	// no error
		Unknown,	// unknown error
	};

	DECLARE_DYNAMIC(CADOException);
	
	CADOException(int nCause = 0, CString strErrorString = _T(""));
	virtual ~CADOException();

	static int GetError(int nADOError);

public:
	int						m_nCause;
	CString					m_strErrorString;
	
protected:
	
};

void AfxThrowADOException(int nADOError = 1000, CString strErrorString = _T(""));

}	//	namespace sai79

#endif //AFX_ADO2_H_INCLUDED_
