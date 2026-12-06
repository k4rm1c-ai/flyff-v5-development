#ifndef _QUERY_H_
#define _QUERY_H_

#include <sql.h>
#include <sqlext.h>

struct QUERY_BINDINFO
{
	SQLSMALLINT targetType;
	SQLPOINTER	targetValue;
	SQLLEN	bufferLength;
	SQLLEN*	strLen_or_Ind;
};

struct QUERY_TEXT_PARAM
{
    const char* value;
    size_t capacity;
    SQLUINTEGER columnSize;
};

class CQuery
{
public:
//	char *DBName, *DBId, *DBPass;	
	char DBName[256];
	char DBId[256];
	char DBPass[256];

	// 최대 컬럼수, BLOB 입출력 단위, NULL 필드값
	enum { MAXCOL=256, COLUMN_TEXT_CAPACITY=12000, BLOBBATCH=10000, CQUERYNULL=-100, CQUERYEOF=-101, 
		CQUERYNOCOL=-102, CQUERYERROR=-103 };
private:
	SQLHENV hEnv;							// 환경 핸들
	int m_nConnectionType;
	BOOL m_bInTransaction;
	BOOL m_bTransactionFailed;
	BOOL m_bUsesDefaultColumnBuffers;
	BOOL m_bFetchReachedEnd;
	BOOL m_bSensitiveDiagnostics;
	SQLHDBC hDbc;							// 연결 핸들
	char*	Col[MAXCOL];					// 바인딩될 컬럼 정보

	BOOL FailOperation();
	int FindCol(char *name);				// 컬럼의 이름으로부터 번호를 찾아준다.

public:
	SQLHSTMT hStmt;							// 명령 핸들. 직접 사용할 수도 있으므로 public으로 정의
	SQLSMALLINT nCol;						// 컬럼 개수
	SQLCHAR ColName[MAXCOL][50];			// 컬럼의 이름들
	SQLLEN lCol[MAXCOL];				// 컬럼의 길이/상태 정보

	CQuery();								// 생성자
	~CQuery();								// 파괴자:연결 핸들을 해제한다.

	void PrintDiag( LPCTSTR szSQL, SQLSMALLINT type = SQL_HANDLE_DBC );						// 진단 정보 출력
	BOOL Connect(int Type, char *ConStr, char *UID=NULL, char *PWD=NULL);	// 데이터 소스에 연결한다.
	BOOL EnsureConnected();
	BOOL GetSensitiveDiagnostics() const { return m_bSensitiveDiagnostics; }
	void SetSensitiveDiagnostics(BOOL value) { m_bSensitiveDiagnostics=value; }
	BOOL BeginTransaction();
    BOOL TransactionUsable() const { return m_bInTransaction && !m_bTransactionFailed; }
	BOOL CommitTransaction();
	void RollbackTransaction();
	void DisConnect();						// 데이터 소스 연결을 끊는다
	BOOL Exec(LPCTSTR szSQL);				// SQL문을 실행한다.
	BOOL Exec(LPCTSTR szSQL, int nCount, QUERY_BINDINFO info[]);
    // Synchronous input-only binding. The caller's text need not outlive this call.
    BOOL ExecTextParams(LPCTSTR szSQL, int count, const QUERY_TEXT_PARAM* params);

	int ExecGetInt(LPCTSTR szSQL);			// SQL문을 실행하고 첫번째 컬럼의 정수 읽음
	void ExecGetStr(LPCTSTR szSQL, char *buf);		// SQL문을 실행하고 첫번째 컬럼의 문자열 읽음
	BOOL DrainResults();
	BOOL Fetch();						// 한 행 가져오기
	void Clear();							// 커서 해제 및 언 바인딩
	int GetInt(int nCol);					// 정수형 컬럼 읽기
	int GetInt(char *sCol);					// 정수형 컬럼 읽기

	__int64		GetInt64( int nCol );
	__int64		GetInt64( char* sCol );

	EXPINTEGER	GetExpInteger( int nCol )
		{
#ifdef __EXPEXPAND1104
			return GetInt64( nCol );
#else	// __EXPEXPAND1104
			return GetInt( nCol );
#endif	// __EXPEXPAND1104
		}
	EXPINTEGER	GetExpInteger(	char* sCol )
		{
#ifdef __EXPEXPAND1104
			return GetInt64( sCol );
#else	// __EXPEXPAND1104
			return GetInt( sCol );
#endif	// __EXPEXPAND1104
		}

	float GetFloat(int nCol);					// 실수형 컬럼 읽기
	float GetFloat(char *sCol);				// 실수형 컬럼 읽기
	char GetChar(int nCol);					// 실수형 컬럼 읽기
	char GetChar(char *sCol);				// 실수형 컬럼 읽기
	BOOL GetBoundedStr(char *sCol, char *buf, size_t capacity);
	BOOL GetBoundedStrOrNull(char *sCol,char *buf,size_t capacity);
	BOOL FetchReachedEnd() const { return m_bFetchReachedEnd; }
	void GetStr(int nCol, char *buf);		// 문자열형 컬럼 읽기
	void GetStr(char *sCol, char *buf);		// 문자열형 컬럼 읽기
	int ReadBlob(LPCTSTR szSQL, void *buf);
	void WriteBlob(LPCTSTR szSQL, void *buf, int size);
	BOOL BindParameter(SQLUSMALLINT parameterNumber,
                           SQLSMALLINT inputOutputType,
                           SQLSMALLINT valueType,
                           SQLSMALLINT parameterType,
                           SQLUINTEGER columnSize,
                           SQLSMALLINT decimalDigits,
                           SQLPOINTER  parameterValuePtr,
                           SQLLEN bufferLength,
                           SQLLEN *strLen_or_IndPtr);
	

	void WriteLogFile(char *strLog,...);
	static BOOL EnableConnectionPooling();
};

// Credential-bearing SQL must never emit raw parameter or driver text.
class CQuerySensitiveDiagnostics
{
    CQuery& m_query;
    BOOL m_previous;
    CQuerySensitiveDiagnostics(const CQuerySensitiveDiagnostics&);
    CQuerySensitiveDiagnostics& operator=(const CQuerySensitiveDiagnostics&);
public:
    explicit CQuerySensitiveDiagnostics(CQuery& query)
        : m_query(query), m_previous(query.GetSensitiveDiagnostics())
    { m_query.SetSensitiveDiagnostics(TRUE); }
    ~CQuerySensitiveDiagnostics() { m_query.SetSensitiveDiagnostics(m_previous); }
};

// A failed save cannot accidentally commit a partially applied batch.
class CQueryTransaction
{
    CQuery& m_query;
    BOOL m_active;
public:
    explicit CQueryTransaction(CQuery& query) : m_query(query), m_active(query.BeginTransaction()) {}
    ~CQueryTransaction() { if (m_active) m_query.RollbackTransaction(); }
    BOOL IsActive() const { return m_active; }
    BOOL Commit()
    {
        if (!m_active || !m_query.CommitTransaction()) return FALSE;
        m_active = FALSE;
        return TRUE;
    }
private:
    CQueryTransaction(const CQueryTransaction&);
    CQueryTransaction& operator=(const CQueryTransaction&);
};
#endif
