#include "StdAfx.h"

#ifdef __CHINA
 #ifdef __CERTIFIER
  #include "..\certifierC\dbmanager.h"
 #endif	// __CERTIFIER
 #ifdef __ACCOUNT
  #include "..\AccountServerC\dbmanager.h"
 #endif // __ACCOUNT
#else
 #ifdef __CERTIFIER
  #include "..\certifier\dbmanager.h"
 #endif	// __CERTIFIER
 #ifdef __ACCOUNT
  #include "..\AccountServer\dbmanager.h"
 #endif // __ACCOUNT
#endif

#ifdef __MONITORSRVR
#include "..\monitor\dbmanager.h"
#endif	// __MONITORSRVR
#ifdef __AEONCRM
#include "..\AeonCRM\dbmanager.h"
#endif // __DB_TOOL

// 생성자:각종 초기화를 담당한다.
CQuery::CQuery()
{
	m_nConnectionType = 3;
	m_bFetchReachedEnd = FALSE;
	m_bSensitiveDiagnostics = FALSE;
	m_bInTransaction = m_bTransactionFailed = FALSE;
    m_bUsesDefaultColumnBuffers = FALSE;
	DBName[0] = DBId[0] = DBPass[0] = 0;
	nCol = 0;
	hStmt	= NULL;
	hDbc	= NULL;
	hDbc	= NULL;
	hEnv	= NULL;

	int i = 0;
for( i = 0; i < MAXCOL; i++ )
		Col[i]	= new char[COLUMN_TEXT_CAPACITY];
}

// 파괴자:연결 핸들을 해제한다.
CQuery::~CQuery()
{
    DisConnect();
    for (int i = 0; i < MAXCOL; ++i) SAFE_DELETE_ARRAY(Col[i]);
}

void CQuery::DisConnect()
{
    if (m_bInTransaction && hDbc) SQLEndTran(SQL_HANDLE_DBC, hDbc, SQL_ROLLBACK);
    m_bInTransaction = m_bTransactionFailed = FALSE;
    if (hStmt) SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
    hStmt = NULL;
    if (hDbc) { SQLDisconnect(hDbc); SQLFreeHandle(SQL_HANDLE_DBC, hDbc); }
    hDbc = NULL;
    if (hEnv) SQLFreeHandle(SQL_HANDLE_ENV, hEnv);
    hEnv = NULL;
    nCol = 0;
}

BOOL CQuery::EnsureConnected()
{
    return hStmt != NULL || (DBName[0] && Connect(m_nConnectionType, DBName, DBId, DBPass));
}

BOOL CQuery::FailOperation()
{
    PrintDiag(NULL, SQL_HANDLE_STMT);
    if (m_bInTransaction) m_bTransactionFailed = TRUE;
    else DisConnect();
    return FALSE;
}

BOOL CQuery::DrainResults()
{
    if (!hStmt || m_bTransactionFailed) return FALSE;
    SQLRETURN result;
    do { result = SQLMoreResults(hStmt); } while (SQL_SUCCEEDED(result));
    return result == SQL_NO_DATA ? TRUE : FailOperation();
}

BOOL CQuery::BeginTransaction()
{
    if (m_bInTransaction || !EnsureConnected()) return FALSE;
    Clear();
    if (!SQL_SUCCEEDED(SQLSetConnectAttr(hDbc, SQL_ATTR_AUTOCOMMIT,
        (SQLPOINTER)SQL_AUTOCOMMIT_OFF, SQL_IS_UINTEGER))) { DisConnect(); return FALSE; }
    m_bInTransaction = TRUE;
    m_bTransactionFailed = FALSE;
    // ODBC manual-commit mode starts the transaction on the first statement.
    // Do not nest BEGIN TRANSACTION: SQLEndTran commits the driver transaction.
    return TRUE;
}

BOOL CQuery::CommitTransaction()
{
    if (!m_bInTransaction || m_bTransactionFailed || !DrainResults()) return FALSE;
    Clear();
    // A lost commit response is ambiguous. Never replay an individual statement here.
    if (!SQL_SUCCEEDED(SQLEndTran(SQL_HANDLE_DBC, hDbc, SQL_COMMIT)))
    {
        m_bTransactionFailed = TRUE;
        return FALSE;
    }
    m_bInTransaction = FALSE;
    m_bTransactionFailed = FALSE;
    if (!SQL_SUCCEEDED(SQLSetConnectAttr(hDbc, SQL_ATTR_AUTOCOMMIT,
        (SQLPOINTER)SQL_AUTOCOMMIT_ON, SQL_IS_UINTEGER))) DisConnect();
    // Commit was acknowledged even if resetting the now-idle connection failed.
    return TRUE;
}

void CQuery::RollbackTransaction()
{
    if (!m_bInTransaction) return;
    Clear();
    if (hDbc) SQLEndTran(SQL_HANDLE_DBC, hDbc, SQL_ROLLBACK);
    m_bInTransaction = FALSE;
    m_bTransactionFailed = FALSE;
    // Reconnect on the next logical operation, never midway through this transaction.
    DisConnect();
}



BOOL CQuery::EnableConnectionPooling()
{
	SQLRETURN result = SQLSetEnvAttr( NULL,  // make process level cursor pooling
					   			     SQL_ATTR_CONNECTION_POOLING,
						             (SQLPOINTER)SQL_CP_ONE_PER_DRIVER,
						             SQL_IS_INTEGER );

	return SQL_SUCCEEDED( result ); 
}

// 연결 핸들을 할당하고 연결한 후 명령핸들까지 같이 할당한다.
// Type=1:ConStr은 MDB 파일의 경로를 가진다. 경로 생략시 현재 디렉토리에서 MDB를 찾는다.
// Type=2:ConStr은 SQL 서버의 연결 정보를 가지는 DSN 파일의 경로를 가진다. 
//        경로는 반드시 완전 경로로 지정해야 한다.
// Type=3:SQLConnect 함수로 DSN에 직접 연결한다.
// 연결 또는 명령 핸들 할당에 실패하면 FALSE를 리턴한다.
BOOL CQuery::Connect(int Type, char *ConStr, char *UID, char *PWD)
{
    // Arguments can refer to our credential members during a reconnect.
    char name[256], user[256], password[256];
    if (!ConStr || strlen(ConStr) >= sizeof(name)
        || (UID && strlen(UID) >= sizeof(user)) || (PWD && strlen(PWD) >= sizeof(password))) return FALSE;
    strcpy_s(name, sizeof(name), ConStr);
    strcpy_s(user, sizeof(user), UID ? UID : "");
    strcpy_s(password, sizeof(password), PWD ? PWD : "");
    DisConnect();
    strcpy_s(DBName, sizeof(DBName), name);
    strcpy_s(DBId, sizeof(DBId), user);
    strcpy_s(DBPass, sizeof(DBPass), password);
    m_nConnectionType = Type;
    SQLCHAR in[512] = {0}, out[512] = {0};
    SQLSMALLINT outSize = 0;
    SQLRETURN result = SQL_ERROR;
    if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &hEnv))) goto failed;
    if (!SQL_SUCCEEDED(SQLSetEnvAttr(hEnv, SQL_ATTR_ODBC_VERSION, (SQLPOINTER)SQL_OV_ODBC3, SQL_IS_INTEGER))) goto failed;
    if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_DBC, hEnv, &hDbc))) goto failed;
    switch (Type)
    {
    case 1:
        sprintf_s((char*)in, sizeof(in), "DRIVER={Microsoft Access Driver (*.mdb)};DBQ=%s;", name);
        result = SQLDriverConnect(hDbc, NULL, in, SQL_NTS, out, sizeof(out), &outSize, SQL_DRIVER_NOPROMPT);
        break;
    case 2:
        sprintf_s((char*)in, sizeof(in), "FileDsn=%s", name);
        result = SQLDriverConnect(hDbc, NULL, in, SQL_NTS, out, sizeof(out), &outSize, SQL_DRIVER_NOPROMPT);
        break;
    case 3:
        result = SQLConnect(hDbc, (SQLCHAR*)name, SQL_NTS, (SQLCHAR*)user, SQL_NTS, (SQLCHAR*)password, SQL_NTS);
        break;
    default: goto failed;
    }
    if (!SQL_SUCCEEDED(result)) { PrintDiag(NULL); goto failed; }
    if (!SQL_SUCCEEDED(SQLAllocHandle(SQL_HANDLE_STMT, hDbc, &hStmt))) goto failed;
    return TRUE;
failed:
    DisConnect();
    return FALSE;
}


BOOL CQuery::BindParameter(SQLUSMALLINT parameterNumber,
                           SQLSMALLINT inputOutputType,
                           SQLSMALLINT valueType,
                           SQLSMALLINT parameterType,
                           SQLUINTEGER columnSize,
                           SQLSMALLINT decimalDigits,
                           SQLPOINTER  parameterValuePtr,
                           SQLLEN bufferLength,
                           SQLLEN *strLen_or_IndPtr)
{
	SQLRETURN result = ::SQLBindParameter( hStmt, parameterNumber, inputOutputType, valueType, parameterType, columnSize,
		                                decimalDigits, parameterValuePtr, bufferLength, strLen_or_IndPtr );
	if( result != SQL_SUCCESS )
	{
		TRACE("CQuery::BindParameter\n");
		return FALSE;
	}
	else
		return TRUE;
}

// SQL문을 실행한다. 실패시 진단 정보를 출력하고 FALSE를 리턴한다.
BOOL CQuery::ExecTextParams(LPCTSTR szSQL, int count, const QUERY_TEXT_PARAM* params)
{
    SQLLEN lengths[8]={0};
    if(!szSQL || !*szSQL || !params || count<1 || count>8)
    {
        if(m_bInTransaction)m_bTransactionFailed=TRUE;
        return FALSE;
    }
    for(int i=0;i<count;++i)
    {
        const QUERY_TEXT_PARAM& p=params[i];
        if(!p.value || !p.capacity || p.capacity>COLUMN_TEXT_CAPACITY ||
           !p.columnSize || p.columnSize>COLUMN_TEXT_CAPACITY)
        {
            if(m_bInTransaction)m_bTransactionFailed=TRUE;
            return FALSE;
        }
        const char* end=(const char*)memchr(p.value,0,p.capacity);
        if(!end || (size_t)(end-p.value)>p.columnSize)
        {
            if(m_bInTransaction)m_bTransactionFailed=TRUE;
            return FALSE;
        }
        lengths[i]=(SQLLEN)(end-p.value);
    }
    if(m_bTransactionFailed || !EnsureConnected())return FALSE;
    Clear();
    if(!SQL_SUCCEEDED(SQLFreeStmt(hStmt,SQL_RESET_PARAMS)))
    {
        DisConnect();
        return FALSE;
    }
    BOOL bound=TRUE;
    for(int i=0;i<count;++i)
    {
        const QUERY_TEXT_PARAM& p=params[i];
        if(!BindParameter((SQLUSMALLINT)(i+1),SQL_PARAM_INPUT,SQL_C_CHAR,SQL_VARCHAR,
                          p.columnSize,0,(SQLPOINTER)p.value,(SQLLEN)p.capacity,&lengths[i]))
        {
            bound=FALSE;
            break;
        }
    }
    const BOOL ok=bound && Exec(szSQL);
    // Reset even after a partially successful binding or failed execution.
    // Do not close a successful result cursor: callers may Fetch() afterwards.
    if(hStmt && !SQL_SUCCEEDED(SQLFreeStmt(hStmt,SQL_RESET_PARAMS)))
    {
        DisConnect();
        return FALSE;
    }
    if(!ok && m_bInTransaction)m_bTransactionFailed=TRUE;
    return ok;
}

BOOL CQuery::Exec(LPCTSTR szSQL)
{
    if( !szSQL || !*szSQL )
    {
        if( m_bInTransaction ) m_bTransactionFailed = TRUE;
        return FALSE;
    }
    if (!EnsureConnected() || m_bTransactionFailed) return FALSE;
	Clear();	// 실험적으로 항상 클리어 된 상태로 실행되게 한다.

	SQLRETURN ret = SQLExecDirect( hStmt, (SQLCHAR*)szSQL, lstrlen( szSQL ) );
	switch( ret )
	{
	case SQL_SUCCESS_WITH_INFO:
#ifdef _DEBUG
		PrintDiag( szSQL, SQL_HANDLE_STMT );	
#endif
		// 아래 계속 실행 
	case SQL_SUCCESS:
	case SQL_NO_DATA_FOUND:
		break;
	default:
		{
            PrintDiag(NULL, SQL_HANDLE_STMT);
            if (m_bInTransaction) m_bTransactionFailed = TRUE;
            else DisConnect();
            return FALSE;
		}
	}

    if (!SQL_SUCCEEDED(SQLNumResultCols(hStmt, &nCol)) || nCol < 0 || nCol > MAXCOL)
        return FailOperation();
    // Skip row-count-only results, but surface a later stored-procedure error.
    while (nCol == 0)
    {
        SQLRETURN next = SQLMoreResults(hStmt);
        if (next == SQL_NO_DATA) { Clear(); return TRUE; }
        if (!SQL_SUCCEEDED(next) || !SQL_SUCCEEDED(SQLNumResultCols(hStmt, &nCol))
            || nCol < 0 || nCol > MAXCOL) return FailOperation();
    }

	// nCol이 0인 경우는 Select문 이외의 다른 명령을 실행한 경우이므로 
	// 바인딩을 할 필요가 없다.
	if (nCol == 0) 
	{
		Clear();
		return TRUE;
	}

	// 모든 컬럼을 문자열로 바인딩해 놓는다. Col배열은 zero base, 
	// 컬럼 번호는 one base임에 유의할 것
	for (int c=0;c<nCol;c++) 
	{
        if (!SQL_SUCCEEDED(SQLBindCol(hStmt,c+1,SQL_C_CHAR,Col[c],COLUMN_TEXT_CAPACITY,&lCol[c]))
            || !SQL_SUCCEEDED(SQLDescribeCol(hStmt,c+1,ColName[c],sizeof(ColName[c]),NULL,NULL,NULL,NULL,NULL)))
            return FailOperation();
	}
    m_bUsesDefaultColumnBuffers = TRUE;
	return TRUE;
}

// SQL문을 실행한다. 실패시 진단 정보를 출력하고 FALSE를 리턴한다.
BOOL CQuery::Exec(LPCTSTR szSQL, int nCount, QUERY_BINDINFO infos[])
{
    if( !szSQL || !*szSQL )
    {
        if( m_bInTransaction ) m_bTransactionFailed = TRUE;
        return FALSE;
    }
    if (!EnsureConnected() || m_bTransactionFailed) return FALSE;
	Clear();	// 실험적으로 항상 클리어 된 상태로 실행되게 한다.

	SQLRETURN ret = SQLExecDirect( hStmt, (SQLCHAR*)szSQL, lstrlen( szSQL ) );
	switch( ret )
	{
	case SQL_SUCCESS_WITH_INFO:
#ifdef _DEBUG
		PrintDiag( szSQL, SQL_HANDLE_STMT );	
#endif
		// 아래 계속 실행 
	case SQL_SUCCESS:
	case SQL_NO_DATA_FOUND:
		break;
	default:
		{
            PrintDiag(NULL, SQL_HANDLE_STMT);
            if (m_bInTransaction) m_bTransactionFailed = TRUE;
            else DisConnect();
            return FALSE;
		}
	}

    if (!SQL_SUCCEEDED(SQLNumResultCols(hStmt, &nCol)) || nCol < 0 || nCol > MAXCOL)
        return FailOperation();
    // Skip row-count-only results, but surface a later stored-procedure error.
    while (nCol == 0)
    {
        SQLRETURN next = SQLMoreResults(hStmt);
        if (next == SQL_NO_DATA) { Clear(); return TRUE; }
        if (!SQL_SUCCEEDED(next) || !SQL_SUCCEEDED(SQLNumResultCols(hStmt, &nCol))
            || nCol < 0 || nCol > MAXCOL) return FailOperation();
    }

	// nCol이 0인 경우는 Select문 이외의 다른 명령을 실행한 경우이므로 
	// 바인딩을 할 필요가 없다.
	if (nCol == 0) 
	{
		Clear();
		return TRUE;
	}

	if (nCount < 0 || nCount > nCol || (nCount && !infos)) return FailOperation();
	for( int i=0; i<nCount; ++i )
	{
		QUERY_BINDINFO* p = &infos[i];
		if (!SQL_SUCCEEDED(::SQLBindCol(hStmt, i+1, p->targetType, p->targetValue, p->bufferLength, p->strLen_or_Ind))) return FailOperation();
	}

	return TRUE;
}


// 결과셋에서 한 행을 가져온다.
BOOL CQuery::Fetch()
{
	m_bFetchReachedEnd = FALSE;
    if (!hStmt || m_bTransactionFailed) return FALSE;
	SQLRETURN result = SQLFetch( hStmt );

	switch( result )
	{
    case SQL_SUCCESS_WITH_INFO:
        // A truncated SQL_C_CHAR field must never become a valid partial save.
        for( SQLSMALLINT record = 1; ; ++record )
        {
            SQLCHAR state[6] = {0};
            SQLINTEGER nativeError = 0;
            SQLCHAR message[256] = {0};
            SQLSMALLINT messageLength = 0;
            SQLRETURN diagnostic = SQLGetDiagRec(SQL_HANDLE_STMT, hStmt, record,
                state, &nativeError, message, sizeof(message), &messageLength);
            if( !SQL_SUCCEEDED(diagnostic) ) break;
            if( strcmp((const char*)state, "01004") == 0 ) return FailOperation();
        }
    case SQL_SUCCESS:
        if( m_bUsesDefaultColumnBuffers )
            for( int column = 0; column < nCol; ++column )
                if( lCol[column] != SQL_NULL_DATA
                    && (lCol[column] < 0 || lCol[column] >= COLUMN_TEXT_CAPACITY) )
                    return FailOperation();
        return TRUE;

	case SQL_NO_DATA_FOUND:		// == SQL_NO_DATA
		m_bFetchReachedEnd = TRUE;
		return FALSE;
	}

#ifdef __INTERNALSERVER
	PrintDiag( NULL, SQL_HANDLE_STMT );
#endif

    if (m_bInTransaction) m_bTransactionFailed = TRUE;
	return FALSE;
}

// 커서를 닫고 바인딩 정보를 해제한다.
void CQuery::Clear()
{
    m_bUsesDefaultColumnBuffers = FALSE;
    if (!hStmt) return;
	SQLCloseCursor(hStmt);
	SQLFreeStmt(hStmt, SQL_UNBIND);
}

// 컬럼 이름으로부터 컬럼 인덱스를 찾는다. 없을 경우 -1을 리턴한다.
int CQuery::FindCol(char *name)
{
    if(!name || nCol<0 || nCol>MAXCOL)return -1;
	int i;
	for (i=0;i<nCol;i++) 
	{
		if (stricmp(name,(LPCTSTR)ColName[i])==0)
			return i+1;
	}
	return -1;
}

// nCol의 컬럼값을 정수로 읽어준다. NULL일 경우 CQUERYNULL을 리턴한다.
int CQuery::GetInt(int nCol)
{
	if (nCol < 1 || nCol > this->nCol || nCol > MAXCOL)
		return CQUERYNOCOL;

	if (lCol[nCol-1]==SQL_NULL_DATA) 
	{
		return CQUERYNULL;
	} else 
	{
		return atoi(Col[nCol-1]);
	}
}

// sCol의 컬럼값을 정수로 읽어준다.
int CQuery::GetInt(char *sCol)
{
	int n;
	n=FindCol(sCol);
	if (n==-1) 
	{
		return CQUERYNOCOL;
	} else 
	{
		return GetInt(n);
	}
}

// nCol의 컬럼값을 정수로 읽어준다. NULL일 경우 CQUERYNULL을 리턴한다.
__int64 CQuery::GetInt64(int nCol)
{
	if (nCol < 1 || nCol > this->nCol || nCol > MAXCOL)
		return CQUERYNOCOL;

	if (lCol[nCol-1]==SQL_NULL_DATA) 
	{
		return CQUERYNULL;
	} else 
	{
		return _atoi64(Col[nCol-1]);
	}
}

// sCol의 컬럼값을 정수로 읽어준다.
__int64 CQuery::GetInt64(char *sCol )
{
	int n;
	n=FindCol(sCol);
	if (n==-1) 
	{
		return CQUERYNOCOL;
	} else 
	{
		return GetInt64( n );
	}
}

// nCol의 컬럼값을 실수로 읽어준다. NULL일 경우 CQUERYNULL을 리턴한다.
float CQuery::GetFloat(int nCol)
{
	if (nCol < 1 || nCol > this->nCol || nCol > MAXCOL)
		return CQUERYNOCOL;
	
	if (lCol[nCol-1]==SQL_NULL_DATA) 
	{
		return CQUERYNULL;
	} else 
	{
		return atof(Col[nCol-1]);
	}
}


float CQuery::GetFloat(char *sCol)
{
	float n;
	n = FindCol(sCol);
	if (n==-1)
		return CQUERYNOCOL;
	else
		return GetFloat(n);
}


char CQuery::GetChar(int nCol)					// 실수형 컬럼 읽기
{
	if (nCol < 1 || nCol > this->nCol || nCol > MAXCOL)
		return CQUERYNOCOL;
	
	if (lCol[nCol-1]==SQL_NULL_DATA) 
	{
		return CQUERYNULL;
	} else 
	{
		return Col[nCol-1][0];
	}
}

char CQuery::GetChar(char *sCol)				// 실수형 컬럼 읽기
{
	float n;
	n = FindCol(sCol);
	if (n==-1)
		return CQUERYNOCOL;
	else
		return GetChar(n);
}

// nCol의 컬럼값을 문자열로 읽어준다. NULL일 경우 문자열에 NULL을 채워준다. 
// buf의 길이는 최소한 256이어야 하며 길이 점검은 하지 않는다.
BOOL CQuery::GetBoundedStr(char *sCol, char *buf, size_t capacity)
{
	if( !buf || !capacity ) return FALSE;
	buf[0] = 0;
	if( !sCol || !m_bUsesDefaultColumnBuffers ) return FALSE;
	int n = FindCol(sCol);
	if( n < 1 || n > nCol || n > MAXCOL || !Col[n-1] ) return FALSE;
	const SQLLEN length = lCol[n-1];
	if( length < 0 || length >= COLUMN_TEXT_CAPACITY || (size_t)length >= capacity ) return FALSE;
	if( Col[n-1][length] != 0 || memchr(Col[n-1], 0, (size_t)length) ) return FALSE;
	memcpy(buf, Col[n-1], (size_t)length + 1);
	return TRUE;
}

BOOL CQuery::GetBoundedStrOrNull(char *sCol,char *buf,size_t capacity)
{
	if(!buf||!capacity) return FALSE;
	buf[0]=0;
	if(!sCol||!m_bUsesDefaultColumnBuffers) return FALSE;
	int col=FindCol(sCol);
	if(col<1||col>nCol||col>MAXCOL) return FALSE;
	if(lCol[col-1]==SQL_NULL_DATA)
	{
		if(capacity<5) return FALSE;
		memcpy(buf,"NULL",5); return TRUE;
	}
	return GetBoundedStr(sCol,buf,capacity);
}

void CQuery::GetStr(int nCol, char *buf)
{
	if (nCol > this->nCol) 
	{
		strcpy(buf, "CQUERYNOCOL");
		return;
	}

	if (lCol[nCol-1]==SQL_NULL_DATA) 
	{
		lstrcpy(buf,"NULL");
	} else {
		 strcpy(buf,Col[nCol-1]);
	}
}

// sCol의 컬럼값을 문자열로 읽어준다.
void CQuery::GetStr(char *sCol, char *buf)
{
	int n;
	n=FindCol(sCol);
	if (n==-1) 
	{
		lstrcpy(buf,"ERROR:Colume not found");
	} else 
	{
		GetStr(n, buf);
	}
}

// 에러 발생시 진단 정보를 출력해 준다.
void CQuery::PrintDiag( LPCTSTR szSQL, SQLSMALLINT type )
{

/*
	SQLINTEGER NativeError;
	SQLCHAR SqlState[6], Msg[1024];
	SQLSMALLINT MsgLen;

	int ii=1;
	SQLRETURN Ret = SQLGetDiagRec(SQL_HANDLE_STMT, hStmt, ii, SqlState, &NativeError, Msg, sizeof(Msg), &MsgLen);
	if( Ret != SQL_NO_DATA )
	{
		if( szSQL )
			WriteLogFile("query:%s\nSQLSTATE:%s error:%s", szSQL, (LPCTSTR)SqlState,(LPCTSTR)Msg );
		else
			WriteLogFile("SQLSTATE:%s error:%s", (LPCTSTR)SqlState,(LPCTSTR)Msg );
	}
*/
	UCHAR szMsg[SQL_MAX_MESSAGE_LENGTH];
	UCHAR szState[SQL_SQLSTATE_SIZE + 1];	// +1: SQLGetDiagRec writes 5 chars plus a null terminator
	SQLSMALLINT nLen;
	SQLINTEGER nError;
	SQLRETURN ret;

	SQLHANDLE handle = hDbc;
	if( type == SQL_HANDLE_STMT )
		handle = hStmt;

	int nIndex=1;
	while( TRUE )
	{
		ret = SQLGetDiagRec( type, handle, nIndex, szState, &nError, szMsg, SQL_MAX_MESSAGE_LENGTH-1, &nLen );
		if( (ret == SQL_SUCCESS || ret == SQL_SUCCESS_WITH_INFO) &&	lstrcmp((LPCTSTR)szState, "00000") != 0 )
		{
            // Never print the SQL statement: it can contain credentials.
            if(m_bSensitiveDiagnostics)
                WriteLogFile("SQLSTATE:%s native=%ld [credential query; driver text omitted]",
                    (LPCTSTR)szState,(long)nError);
            else
                WriteLogFile("SQLSTATE:%s native=%ld error:%s",
                    (LPCTSTR)szState,(long)nError,(LPCTSTR)szMsg);
			nIndex++;
		}
		else
			break;	
	}
}

// BLOB 데이터를 buf에 채워준다. 이때 buf는 충분한 크기의 메모리를 미리 할당해 
// 놓아야 한다. NULL일 경우 0을 리턴하고 에러 발생시 -1을 리턴한다. 성공시 읽은 
// 총 바이트 수를 리턴한다. szSQL은 하나의 BLOB 필드를 읽는 Select SQL문이어야 한다.
int CQuery::ReadBlob(LPCTSTR szSQL, void *buf)
{
	SQLCHAR BinaryPtr[BLOBBATCH];
	SQLINTEGER LenBin;
	char *p;
	int nGet;
	int TotalGet=0;

	SQLRETURN ret=SQLExecDirect(hStmt,(SQLCHAR *)szSQL,SQL_NTS);
	if (ret!=SQL_SUCCESS) {
		PrintDiag( szSQL );
		return -1;
	}

	while ((ret=SQLFetch(hStmt)) != SQL_NO_DATA) 
	{
		p=(char *)buf;
		while ((ret=SQLGetData(hStmt,1,SQL_C_BINARY,BinaryPtr,sizeof(BinaryPtr),
			&LenBin))!=SQL_NO_DATA) {
			if (LenBin==SQL_NULL_DATA) 
			{
				Clear();
				return 0;
			}
			if (ret==SQL_SUCCESS)
				nGet=LenBin;
			else
				nGet=BLOBBATCH;
			TotalGet+=nGet;
			memcpy(p,BinaryPtr,nGet);
			p+=nGet;
		}
	}
	Clear();
	return TotalGet;
}

// buf의 BLOB 데이터를 저장한다. szSQL은 하나의 BLOB 데이터를 저장하는 Update, Insert
// SQL문이어야 한다.
void CQuery::WriteBlob(LPCTSTR szSQL, void *buf, int size)
{
	SQLINTEGER cbBlob;
	char tmp[BLOBBATCH],*p;
	SQLPOINTER pToken;
	int nPut;

	cbBlob=SQL_LEN_DATA_AT_EXEC(size);
	SQLBindParameter(hStmt,1,SQL_PARAM_INPUT,SQL_C_BINARY,SQL_LONGVARBINARY,
		size,0,(SQLPOINTER)1,0,&cbBlob);
	SQLExecDirect(hStmt,(SQLCHAR *)szSQL,SQL_NTS);
	SQLRETURN ret=SQLParamData(hStmt, &pToken);
	while (ret==SQL_NEED_DATA) 
	{
		if (ret==SQL_NEED_DATA) 
		{
			if ((int)pToken==1) 
			{
				for (p=(char *)buf;p<(char *)buf+size;p+=BLOBBATCH) 
				{
					nPut=min(BLOBBATCH,(char *)buf+size-p);
					memcpy(tmp,p,nPut);
					SQLPutData(hStmt,(PTR)tmp,nPut);
				}
			}
		}
		ret=SQLParamData(hStmt, &pToken);
	}
	Clear();
}

void CQuery::WriteLogFile(char* lpszFormat,...)
{	
	TCHAR szBuffer[1024* 64];

	va_list args;
	va_start( args, lpszFormat );
	int n = _vsntprintf( szBuffer, sizeof(szBuffer)-1, lpszFormat, args );
	va_end( args );

	if( n == -1 ) // if the number of bytes to write exceeds buffer, then count bytes are written and -1 is returned
		return;

	OutputDebugString( szBuffer );

	FILE* fp = fopen( "..\\CQuery-LogFile.txt", "a" );
	if( fp == NULL )
		return;

	// time
	SYSTEMTIME	time;
	GetLocalTime( &time );
	fprintf( fp, "%d/%02d/%02d\t%02d:%02d:%02d\n%s\n", 
		     time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute, time.wSecond,
		     szBuffer );
	fclose( fp );
}